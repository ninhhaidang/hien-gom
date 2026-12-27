#include "audio.hpp"
#include "handheld.hpp"
#include <iostream>

namespace hg {
using std::to_string;
const string title[] = {"Nắng & Mưa", "Vườn Đèn"};
const string chapters[] = {"Sương Mai", "Nắng Sớm", "Chính Ngọ", "Chiều Thu", "Đêm Trăng"};
const string settings[] = {
    "Báo vi phạm luật",    "So với đáp án",    "Tự loại ô ở Vườn Đèn", "Tô hàng và cột",
    "Hoàn tác và làm lại", "Gợi ý từng bước",  "Hiện đồng hồ",         "Thử thách 10 phút",
    "Rung tay cầm",        "Giảm chuyển động", "Đi xuyên mép bàn",     "Hiện phím điều khiển",
    "Tiết kiệm pin",       "Nhạc nền",         "Tiếng quân gốm",       "Nước và chuông gió"};
const string reasons[] = {"Nước này dẫn đến ngõ cụt. Hãy xóa để thử lại.",
                          "Hàng này đã đủ một loại quân.",
                          "Cột này đã đủ một loại quân.",
                          "Khối 2×2 đã có ba quân giống nhau.",
                          "Nét liền nối hai quân cùng loại.",
                          "Nét đứt nối hai quân khác loại.",
                          "Hàng này chỉ còn một chỗ hợp lệ.",
                          "Cột này chỉ còn một chỗ hợp lệ.",
                          "Vùng này chỉ còn một chỗ hợp lệ.",
                          "Cầu này chỉ còn một đầu có thể đặt đèn."};
string digits(int i) {
    return (i < 10 ? "0" : "") + to_string(i);
}
string clockText(double t) {
    int s = int(std::max(0., t));
    return digits(s / 60) + ":" + digits(s % 60);
}
enum Screen { Home, Library, Play, Pause, Guide, Settings, Win, Stats, Timeout, Restart };
enum Key {
    Left,
    Right,
    Up,
    Down,
    Accept,
    Second,
    Clear,
    Help,
    Undo,
    Redo,
    Prev,
    Next,
    Start,
    Select,
    Back,
    Nothing
};
struct Hit {
    Box b;
    int index;
};
struct App {
    Paint &g;
    Audio audio;
    vector<Level> levels;
    fs::path file;
    Profile data;
    SDL_GameController *pad = nullptr;
    Screen screen = Home, returnTo = Home;
    int pick = 0, id = 0, hintStage = 0, reason = 0, animated = -1, swept = -1;
    double now = 0, changed = -1, moved = -2, noticeEnd = -1;
    string message;
    bool quit = false, testing = false, saveError = false, handheld = false;
    vector<Hit> hits;
    App(Paint &p, fs::path path, bool test, bool portable = false)
        : g(p), levels(loadLevels(p.root / "levels.txt")), file(path), testing(test),
          handheld(portable) {
        if (!test)
            data.load(file, levels);
        audio.init(g.root / "audio");
        audio.volume(data);
        if (data.last >= 0)
            pick = 2;
    }
    ~App() {
        if (pad)
            SDL_GameControllerClose(pad);
    }
    Run &run() { return data.runs[id]; }
    const Level &lvl() { return levels[id]; }
    int opt(int i) { return data.opt[i]; }
    void save() { saveError = !data.save(file); }
    void note(string t) {
        message = t;
        noticeEnd = now + 1.9;
    }
    void go(Screen s, int sel = 0) {
        screen = s;
        pick = sel;
        changed = now;
        hintStage = 0;
        noticeEnd = -1;
        hits.clear();
    }
    void openLevel(int i, bool fresh = false) {
        id = i;
        if (fresh || !run().active)
            run().reset(lvl());
        data.setLast(id);
        animated = swept = -1;
        go(Play);
        save();
    }
    void afterMove() {
        auto &r = run();
        auto &l = lvl();
        auto &b = r.board();
        animated = r.cursor;
        moved = now;
        swept = -1;
        hintStage = 0;
        noticeEnd = -1;
        auto bad = l.mistakes(b, opt(Rules), opt(Answer));
        if (l.solved(b)) {
            r.finish();
            data.setLast(-1);
            go(Win);
            audio.play(1.65);
        } else if (l.filled(b))
            note("Chưa hoàn thành. Hãy kiểm tra lại bàn.");
        else if (bad[r.cursor]) {
            audio.play(.61);
            if (pad && opt(Rumble))
                SDL_GameControllerRumble(pad, 14000, 18000, 115);
        } else {
            audio.play(b[r.cursor] == '1' ? 1.15 : .89);
            int row = r.cursor / l.n, count = 0;
            for (int j = row * l.n; j < (row + 1) * l.n; j++)
                count += l.garden ? b[j] == '1' : b[j] != '0';
            if (count == (l.garden ? 1 : l.n))
                swept = row;
        }
        save();
    }
    void play(Key key) {
        auto &r = run();
        auto &l = lvl();
        int &cur = r.cursor;
        int n = l.n;
        if (key == Start || key == Back) {
            save();
            go(Pause);
            return;
        }
        if (key == Select) {
            go(Guide);
            return;
        }
        if (key == Help) {
            if (!opt(Hints)) {
                note("Gợi ý đang tắt trong Cài đặt.");
                return;
            }
            if (hintStage == 0) {
                auto h = l.hint(r.board());
                if (h.tile < 0)
                    return;
                cur = h.tile;
                reason = h.reason;
                noticeEnd = -1;
            }
            if (++hintStage >= 3) {
                if (r.put(l, reason ? l.goal[cur] : '0'))
                    afterMove();
                hintStage = 0;
            }
            return;
        }
        hintStage = 0;
        if (key <= Down) {
            int dx = (key == Right) - (key == Left), dy = (key == Down) - (key == Up);
            auto pos = [&](int x) { return opt(Wrap) ? (x + n) % n : std::clamp(x, 0, n - 1); };
            cur = pos(cur / n + dy) * n + pos(cur % n + dx);
        } else if (key == Next || key == Prev) {
            int j = cur;
            for (int i = 0; i < l.size(); ++i) {
                j = (j + (key == Next ? 1 : -1) + l.size()) % l.size();
                if (r.board()[j] == '0' && !(opt(AutoMark) && l.excluded(r.board(), j))) {
                    cur = j;
                    break;
                }
            }
        } else if (key == Undo || key == Redo) {
            if (!opt(History))
                note("Hoàn tác đang tắt.");
            else if (r.moveHistory(key == Undo ? -1 : 1))
                afterMove();
            else
                note(key == Undo ? "Không còn nước để hoàn tác." : "Không còn nước để làm lại.");
        } else if (key == Accept || key == Second || key == Clear) {
            if (l.fixed(cur)) {
                note("Quân cố định của màn.");
                return;
            }
            if (r.put(l, key == Accept ? '1' : key == Second ? '2' : '0'))
                afterMove();
        }
    }
    void input(Key k) {
        if (k == Nothing)
            return;
        if (screen == Win && !opt(Motion) && now - changed < 1) {
            changed = now - 1;
            return;
        }
        if (screen == Play) {
            play(k);
            return;
        }
        int d = (k == Down || k == Right) - (k == Up || k == Left);
        bool ok = k == Accept || k == Start;
        bool back = k == Back || k == Second;
        if (ok)
            audio.play(1.32);
        switch (screen) {
        case Home:
            if (k == Down && pick < 2) {
                pick = data.last >= 0 ? 2 : 3;
            } else if (k == Up && pick >= 2) {
                pick = pick >= 4 ? 1 : 0;
            } else if (d) {
                do {
                    pick = (pick + 6 + d) % 6;
                } while (pick == 2 && data.last < 0);
                audio.play(.96);
            }
            if (back)
                pick = 5;
            if (ok) {
                if (pick < 2) {
                    id = pick * 10;
                    go(Library);
                } else if (pick == 2 && data.last >= 0)
                    openLevel(data.last);
                else if (pick == 3)
                    go(Stats);
                else if (pick == 4) {
                    returnTo = Home;
                    go(Settings);
                } else if (pick == 5)
                    quit = true;
            }
            break;
        case Library:
            if (back) {
                go(Home, id / 10);
                break;
            }
            if (k == Up || k == Down)
                pick = (pick + 10 + d * 2) % 10;
            else if (d)
                pick = (pick + 10 + d) % 10;
            if (ok)
                openLevel(id / 10 * 10 + pick);
            break;
        case Pause:
            if (d)
                pick = (pick + d + 6) % 6;
            if (back || k == Start) {
                go(Play);
                break;
            }
            if (ok) {
                if (pick == 0)
                    go(Play);
                else if (pick == 1)
                    go(Guide);
                else if (pick == 2) {
                    returnTo = Pause;
                    go(Settings);
                } else if (pick == 3)
                    go(Restart);
                else if (pick == 4)
                    go(Library, id % 10);
                else
                    go(Home, id / 10);
            }
            break;
        case Settings:
            if (back || k == Start) {
                save();
                go(returnTo, returnTo == Pause ? 2 : 4);
                break;
            }
            if (k == Up || k == Down)
                pick = (pick + d + Options) % Options;
            if (k == Prev || k == Next)
                pick = (pick + 8) % Options;
            if (k == Left || k == Right || k == Accept) {
                int &value = data.opt[pick];
                if (pick < Music)
                    value = !value;
                else
                    value = k == Accept ? (value + 1) % 11 : std::clamp(value + d, 0, 10);
                audio.volume(data);
                audio.play();
                save();
            }
            break;
        case Guide:
            if (back || ok || k == Select)
                go(Play);
            break;
        case Stats:
            if (ok || back)
                go(Home, 3);
            break;
        case Restart:
            if (d)
                pick = 1 - pick;
            if (back || (ok && !pick))
                go(Pause, 3);
            else if (ok)
                openLevel(id, true);
            break;
        case Timeout:
            if (d)
                pick = 1 - pick;
            if (back)
                go(Home, id / 10);
            else if (ok && pick)
                openLevel(id, true);
            else if (ok) {
                data.opt[Limit] = 0;
                save();
                go(Play);
            }
            break;
        case Win:
            if (d)
                pick = (pick + d + 3) % 3;
            if (back)
                go(Library, id % 10);
            else if (ok) {
                if (pick == 1)
                    openLevel(id, true);
                else if (pick == 2)
                    go(Home, id / 10);
                else if (id % 10 == 9)
                    go(Library, id % 10);
                else
                    openLevel(id + 1);
            }
            break;
        default:
            break;
        }
    }
    void update(double dt) {
        now += dt;
        if (screen == Play) {
            auto &r = run();
            r.elapsed += dt;
            if (opt(Limit) && r.elapsed >= 600) {
                save();
                go(Timeout);
            }
        }
    }
    void button(Box b, string s, int i, int px = 16, Color face = tea) {
        bool on = pick == i;
        hits.push_back({b, i});
        g.box(b.shift(0, 3), b.h * .42f, 0x431e13, 175);
        g.box(b, b.h * .42f, on ? 0xffde86 : 0xab7042);
        g.box(b.inset(on ? 2 : 1), b.h * .38f, on ? face : 0xffedc9);
        g.label(s, b.x + b.w / 2, b.y + b.h / 2 - .5f, px, on ? cream : ink, b.w - 15);
    }
    void dust() {
        if (opt(Motion))
            return;
        for (int i = 0; i < 42; i++) {
            float x = std::fmod(i * 97.1 + 16 * std::sin(now * .4 + i) + 640, 640);
            float y = std::fmod(940 + i * 73.7 - std::fmod(now * (3 + i % 4), 460.), 460.);
            int a = 90 + 80 * std::sin(i + now * 1.4);
            g.glow(x, y, 10, 10, 0xffcf51, a);
            g.oval(x, y, 1.2, 1.2, cream, a);
        }
    }
    void home() {
        g.glow(320, 93, 540, 220, 0x231c1c, 186);
        for (int j = 3; j >= 0; j--)
            g.label("Hiên Gốm", 320, 92 + j, 60, j ? 0x552c1b : 0xfff4cb, 440, true);
        g.line(250, 139, 305, 139, 1.3, gold);
        g.line(335, 139, 390, 139, 1.3, gold);
        flower(320, 139, 9, gold);
        for (int i = 0; i < 2; i++) {
            bool on = pick == i;
            float x = 201 + 238 * i;
            float bob = on ? (opt(Motion) ? 9 : 10 + 2.4 * std::sin(now * 2.4)) : 0;
            g.glow(x, 344, 294, 60, 0x331008, 195);
            g.oval(x, 345, 78, 9, 0x481706, 95);
            if (on)
                g.glow(x, 281, 320, 290, 0xffe17b, 167);
            float s = on ? 216 : 204;
            SDL_Rect src{g.boxSize * i, 0, g.boxSize, g.boxSize};
            g.blit(g.boxes, {x - s / 2, 357 - s - bob, s, s}, 0xffffff, 255, &src);
            hits.push_back({{x - 100, 157, 200, 198}, i});
            button({x - 92, 358, 184, 37}, title[i], i, 19, i ? red : tea);
            if (on) {
                float y = 151 - bob;
                g.poly({{x - 8, y}, {x + 8, y}, {x, y + 8}}, gold);
            }
        }
        int count = data.last < 0 ? 3 : 4;
        float w = count == 3 ? 126 : 119;
        string labels[] = {"Tiếp tục", "Thành tích", "Cài đặt", "Thoát"};
        for (int i = 0; i < count; ++i) {
            int k = i + 4 - count;
            button({320 + (i - count * .5f) * (w + 10) + 5, 416, w, 29}, labels[k], k + 2, 14);
        }
        footer(handheld || pad ? "D-pad  Chọn      A  Mở      B  Quay lại"
                               : "Phím mũi tên để chọn     ·     Enter để mở     ·     Esc để trở về");
    }
    void flower(float x, float y, float r, Color c) {
        for (int i = 0; i < 5; i++)
            g.oval(x + .63f * r * std::cos(i * 1.257f), y + .63f * r * std::sin(i * 1.257f), r * .44f,
                   r * .44f, c);
        g.oval(x, y, r * .29f, r * .29f, red);
    }
    void footer(string s) {
        g.rect({0, 455, 640, 25}, 0x251912, 193);
        g.label(s, 320, 467, 13, cream, 600);
    }
    void library() {
        g.panel({53, 25, 534, 411});
        g.label(title[id / 10], 320, 62, 30, tea, 480, true);
        g.label("Chọn màn", 320, 94, 15, ink);
        for (int j = 0; j < 5; j++) {
            float y = 137 + 58 * j;
            int offset = id / 10 * 10 + j * 2;
            g.label(chapters[j], 85, y, 18, ink, 150, true, -1);
            for (int a = 0; a < 2; a++) {
                int i = offset + a;
                auto &r = data.runs[i];
                auto n = to_string(levels[i].n);
                button({243 + 155.f * a, y - 20, 143, 40},
                       digits(i % 10 + 1) + "   " + n + "×" + n +
                           (r.active      ? "   Dở"
                            : r.best >= 0 ? "   Xong"
                                          : ""),
                       i % 10, 15);
            }
        }
        footer(handheld || pad
                   ? "D-pad  Chọn màn     ·     A  Chơi     ·     B  Trở về"
                   : "Chọn màn bằng phím hướng     ·     A / Enter  Chơi     ·     B / Esc  Trở về");
    }
    void settingsPage() {
        g.panel({77, 17, 486, 423});
        g.label("Cài đặt", 320, 51, 27, tea, 350, true);
        int page = pick / 8;
        for (int j = 0; j < 8; j++) {
            int k = j + 8 * page;
            Box b{100, 81 + 40.f * j, 440, 37};
            hits.push_back({b, k});
            bool sel = k == pick;
            if (sel)
                g.box(b, 9, tea);
            g.label(settings[k], 114, b.y + 18, 16, sel ? cream : ink, 305, false, -1);
            string text = k >= Music ? to_string(opt(k) * 10) + "%" : opt(k) ? "Bật" : "Tắt";
            g.label("<   " + text + "   >", 524, b.y + 18, 16, sel ? gold : tea, 108, false, 1);
        }
        g.label("Trang " + to_string(page + 1) +
                    (handheld || pad ? " / 2    ·    L2 / R2 chuyển trang"
                                     : " / 2    ·    Q / E chuyển trang"),
                320, 417, 14);
        footer(handheld || pad
                   ? "Lên / xuống chọn mục     ·     Trái / phải thay đổi     ·     B lưu và trở về"
                   : "Lên / xuống chọn mục     ·     Trái / phải thay đổi     ·     Esc lưu và trở về");
    }
    void stats() {
        g.panel({54, 23, 532, 412});
        g.label("Thành tích", 320, 59, 29, tea, 420, true);
        for (int i = 0; i < 2; i++) {
            float x = 198 + i * 242.f;
            g.label(title[i], x, 110, 21, i ? red : tea, 200, true);
            int count = 0;
            for (int j = 0; j < 10; j++) {
                auto &r = data.runs[i * 10 + j];
                if (r.best >= 0)
                    count++;
                float y = 143 + j * 23;
                g.label("Màn " + digits(j + 1), x - 88, y, 15, ink, 100, false, -1);
                g.label(r.best < 0 ? (r.active ? "Đang chơi" : "—") : clockText(r.best), x + 88, y, 15,
                        tea, 90, false, 1);
            }
            g.label(to_string(count) + " / 10 hoàn thành", x, 391, 16, red);
        }
        footer(handheld || pad ? "Thời gian tốt nhất mỗi màn     ·     A  Trở về"
                               : "Thời gian tốt nhất mỗi màn     ·     A / Enter  Trở về");
    }
    void board(float zoom) {
        auto &l = lvl();
        auto &r = run();
        auto &b = r.board();
        auto bad = l.mistakes(b, opt(Rules), opt(Answer));
        Porcelain view{g};
        view.frame(zoom);
        constexpr Box area = Porcelain::surface;
        const int n = l.n;
        const float cell = area.w / n, elapsed = now - moved;
        auto center = [&](int i) {
            return SDL_FPoint{area.x + (i % n + .5f) * cell, area.y + (i / n + .5f) * cell};
        };
        int count = 0;
        for (int i = 0; i < l.size(); ++i) {
            const int x = i % n, y = i / n;
            auto [cx, cy] = center(i);
            bool on = i == r.cursor && screen != Win;
            bool highlight =
                screen != Win && !on && opt(Highlight) && (x == r.cursor % n || y == r.cursor / n);
            int region = l.garden ? l.clues[i] - '0' : -1;
            Box tile = Box{cx - cell / 2, cy - cell / 2, cell, cell}.inset(.525f);
            view.tile(tile, region, highlight, bad[i]);
            if (!opt(Motion)) {
                float t = screen == Win ? (now - changed) * 1.3f - float(x + y) / (2 * n)
                          : swept == y  ? elapsed * 1.7f - float(x) / n
                                        : 9;
                if (t >= 0 && t < .4f)
                    g.glow(cx, cy, cell * 1.25f, cell * 1.25f, 0xfff4b0, 160 * std::sin(t * pi / .4f));
            }
            view.mark(tile, region, l.fixed(i));
            if (on)
                view.focus(tile, b[i] == '0', hintStage, bad[i]);
            float scale = 1;
            if (!opt(Motion) && animated == i && elapsed < .26f) {
                scale += .16f * std::sin(elapsed * 24) * (1 - elapsed / .26f);
                if (bad[i])
                    cx += 3 * std::sin(elapsed * 78);
            }
            if (b[i] == '1' || (!l.garden && b[i] == '2')) {
                ++count;
                g.token(l.garden ? 3 : b[i] - '0', cx, cy - 1, cell * (l.garden ? .72f : .645f) * scale);
            } else if (l.garden && (b[i] == '2' || (opt(AutoMark) && l.excluded(b, i)))) {
                float h = cell * .14f;
                for (int sign : {-1, 1})
                    g.line(cx - h, cy + sign * h, cx + h, cy - sign * h, 2.2f, Porcelain::ink,
                           b[i] == '2' ? 220 : 90);
            }
            if (bad[i])
                g.oval(tile.x + tile.w - 8, tile.y + 8, 3.2, 3.2, 0xb31e32);
        }
        if (l.garden)
            for (int i = 0; i < l.size(); i++) {
                float x = area.x + i % n * cell, y = area.y + i / n * cell;
                if (i % n && l.clues[i] != l.clues[i - 1])
                    g.line(x, y, x, y + cell, 2, 0x464636, 194);
                if (i >= n && l.clues[i] != l.clues[i - n])
                    g.line(x, y, x + cell, y, 2, 0x464636, 194);
            }
        for (auto e : l.edges) {
            auto a = center(e.a), c = center(e.b);
            view.joint((a.x + c.x) / 2, (a.y + c.y) / 2, a.y == c.y, l.garden, e.equal);
        }
        string timer =
            opt(Timer) || opt(Limit) ? clockText(opt(Limit) ? 600 - r.elapsed : r.elapsed) : "";
        view.heading(l.garden, id % 10 + 1, n, timer, count, l.garden ? n : l.size());
        if (hintStage) {
            g.text(Face::Heading, "Gợi ý", 542, 275, 24, Porcelain::ink);
            g.text(Face::Board,
                   "Hàng " + to_string(r.cursor / n + 1) + "  ·  Cột " + to_string(r.cursor % n + 1),
                   542, 310, 14, Porcelain::ink, 134);
            g.text(Face::Board,
                   hintStage == 1 ? "Y   Giải thích"
                   : reason       ? "Y   Điền giúp"
                                  : "Y   Xóa giúp",
                   542, 374, 15, Porcelain::rust, 140);
        } else if (opt(ShowKeys))
            view.controls(l.garden);
        view.utilities(r.step > 0, r.step + 1 < int(r.history.size()));
        if (hintStage || noticeEnd > now) {
            string text = hintStage == 1 ? "Quan sát ô viền tím. Nhấn Y để xem lý do."
                          : hintStage    ? reasons[reason]
                                         : message;
            toast(text, r.cursor / n == n - 1);
        }
    }
    void toast(const string &text, bool top = false) {
        float y = top ? 19 : 462;
        g.box({35, y - 16, 570, 32}, 9, Porcelain::ink, 245);
        g.text(Face::Board, text, 320, y, 15, Porcelain::paper, 545);
    }
    void overlay() {
        if (screen == Win && !opt(Motion)) {
            float t = now - changed;
            for (int i = 0; i < 66; i++) {
                float x = std::fmod(i * 79.f + 31 * std::sin(t * 1.8f + i) + 640, 640.f);
                float y = std::fmod(i * 175 + t * (38 + i % 22), 530.f) - 25;
                if (i % 3)
                    g.oval(x, y, 3 + 2 * std::sin(t * 3 + i), 3, 0xffcdc3);
                else
                    g.glow(x, y, 19, 19, gold, 235);
            }
            if (t < 1)
                return;
        }
        g.rect({0, 0, 640, 480}, Porcelain::ink, 128);
        auto dialog = [&](Box b, const string &heading) {
            g.box(b.shift(1, 4), 15, 0x241709, 45);
            g.box(b, 15, Porcelain::paper);
            g.text(Face::Heading, heading, 320, b.y + 44, 31, Porcelain::ink, b.w - 36);
            g.line(304, b.y + 71, 336, b.y + 71, 2, Porcelain::rust);
        };
        auto choice = [&](Box b, const string &caption, int index) {
            hits.push_back({b, index});
            bool on = pick == index;
            if (on)
                g.box(b, 8, Porcelain::ink);
            g.text(Face::Board, caption, b.x + b.w / 2, b.y + b.h / 2, 16,
                   on ? Porcelain::paper : Porcelain::ink, b.w - 12);
        };
        if (screen == Guide) {
            dialog({51, 55, 538, 370}, "Luật chơi   ·   " + title[id / 10]);
            vector<string> rows;
            if (lvl().garden)
                rows = {"Mỗi hàng, cột và vùng có đúng một đèn.",
                        "Hai đèn không được chạm cạnh hoặc chạm góc.",
                        "Các ô cùng màu và hoa văn tạo thành một vùng.",
                        "Mỗi cầu nâu cần đúng một đèn ở một trong hai đầu.",
                        "A đặt đèn. B đánh dấu loại trừ. X xóa ô."};
            else
                rows = {"Mỗi hàng và cột có số mặt trời bằng số giọt nước.",
                        "Mọi khối 2×2 đều phải có cả hai loại quân.",
                        "Chấm đồng ở góc đánh dấu quân cố định.",
                        "Nét liền nối hai quân giống nhau, nét đứt nối hai quân khác nhau.",
                        "A đặt mặt trời. B đặt giọt nước. X xóa ô."};
            rows.push_back(handheld || pad ? "L1 / R1 hoàn tác và làm lại. L2 / R2 tìm ô trống."
                                           : "Z / R hoàn tác và làm lại. Q / E tìm ô trống.");
            for (int j = 0; j < int(rows.size()); j++)
                g.text(Face::Board, rows[j], 320, 154 + 33 * j, 15, Porcelain::ink, 486);
            choice({230, 353, 180, 41}, "Đã hiểu", 0);
            return;
        }
        if (screen == Pause) {
            dialog({146, 34, 348, 410}, "Tạm dừng");
            string labels[] = {"Tiếp tục",        "Luật chơi",     "Cài đặt",
                               "Chơi lại từ đầu", "Chọn màn khác", "Về hiên"};
            for (int j = 0; j < 6; j++)
                choice({188, 121 + 49.f * j, 264, 36}, labels[j], j);
        } else if (screen == Win) {
            dialog({130, 78, 380, 322}, "Hoàn thành!");
            g.text(Face::Board, title[id / 10] + "   ·   Màn " + digits(id % 10 + 1), 320, 174, 17,
                   Porcelain::ink);
            g.text(Face::Board, "Thời gian   " + clockText(run().elapsed), 320, 204, 16,
                   Porcelain::rust);
            choice({194, 237, 252, 37}, id % 10 == 9 ? "Chọn màn" : "Màn tiếp theo", 0);
            choice({194, 284, 252, 37}, "Chơi lại", 1);
            choice({194, 331, 252, 37}, "Về hiên", 2);
        } else {
            bool time = screen == Timeout;
            dialog({125, 119, 390, 241}, time ? "Hết giờ" : "Chơi lại từ đầu?");
            g.text(Face::Board,
                   time ? "Bạn có thể tắt giới hạn để chơi tiếp."
                        : "Các nước đi trong ván này sẽ bị xóa.",
                   320, 211, 15, Porcelain::ink);
            choice({190, 236, 260, 37}, time ? "Tắt giới hạn và tiếp tục" : "Hủy", 0);
            choice({190, 283, 260, 37}, "Chơi lại", 1);
        }
    }
    void draw() {
        if (g.glyphs.size() > 480)
            g.clearText();
        hits.clear();
        float zoom = opt(Motion) ? 0 : std::max(0., .28 - (now - changed)) * 25;
        const bool menu = screen == Home || screen == Settings || screen == Stats || screen == Library;
        if (menu) {
            g.blit(g.back, {-zoom, -zoom * .75f, 640 + zoom * 2, 480 + zoom * 1.5f});
            dust();
            if (screen != Home)
                g.rect({0, 0, 640, 480}, 0x2f1d0e, 94);
        }
        if (!opt(Motion) && screen == Home) {
            float phase = std::sin(now * .42f);
            g.glow(190 + phase * 65, 353, 600, 290, 0xffcd6c, 39);
            g.glow(490 - phase * 53, 372, 400, 230, 0xffe597, 33);
        }
        if (screen == Home)
            home();
        else if (screen == Settings)
            settingsPage();
        else if (screen == Stats)
            stats();
        else if (screen == Library)
            library();
        else {
            board(zoom);
            if (screen != Play)
                overlay();
        }
        if (saveError)
            toast("Không thể lưu ván. Kiểm tra quyền ghi và dung lượng.");
    }
    void mouse(float x, float y, int btn) {
        if (screen == Play) {
            if (btn) {
                constexpr Key actions[] = {Accept, Second, Clear, Help};
                for (int i = 0; i < 4; i++) {
                    if ((hintStage ? i == 3 : opt(ShowKeys)) && Porcelain::action(i).has(x, y)) {
                        input(actions[i]);
                        return;
                    }
                }
                const Key utilities[] = {btn == SDL_BUTTON_RIGHT ? Redo : Undo, Select, Start};
                for (int i = 0; i < 3; i++)
                    if (Porcelain::utility(i).has(x, y)) {
                        input(utilities[i]);
                        return;
                    }
            }
            int tile = Porcelain::cellAt(x, y, lvl().n);
            if (tile < 0 || (hintStage && !btn))
                return;
            if (tile != run().cursor)
                hintStage = 0;
            run().cursor = tile;
            if (btn)
                input(btn == SDL_BUTTON_RIGHT ? Second : btn == SDL_BUTTON_MIDDLE ? Clear : Accept);
        } else {
            if (btn && screen == Stats) {
                input(Back);
                return;
            }
            for (auto hit : hits)
                if (hit.b.has(x, y)) {
                    pick = hit.index;
                    if (btn)
                        input(Accept);
                    break;
                }
        }
    }
};
Key keyboard(SDL_Keycode k) {
    switch (k) {
    case SDLK_LEFT:
        return Left;
    case SDLK_RIGHT:
        return Right;
    case SDLK_UP:
        return Up;
    case SDLK_DOWN:
        return Down;
    case SDLK_a:
    case SDLK_SPACE:
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
        return Accept;
    case SDLK_b:
        return Second;
    case SDLK_BACKSPACE:
    case SDLK_x:
    case SDLK_DELETE:
        return Clear;
    case SDLK_y:
    case SDLK_h:
        return Help;
    case SDLK_z:
        return Undo;
    case SDLK_r:
        return Redo;
    case SDLK_q:
        return Prev;
    case SDLK_e:
        return Next;
    case SDLK_p:
        return Start;
    case SDLK_TAB:
        return Select;
    case SDLK_ESCAPE:
        return Back;
    default:
        return Nothing;
    }
}
Key controller(int b) {
    switch (b) {
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
        return Left;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
        return Right;
    case SDL_CONTROLLER_BUTTON_DPAD_UP:
        return Up;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
        return Down;
    case SDL_CONTROLLER_BUTTON_A:
        return Accept;
    case SDL_CONTROLLER_BUTTON_B:
        return Second;
    case SDL_CONTROLLER_BUTTON_X:
        return Clear;
    case SDL_CONTROLLER_BUTTON_Y:
        return Help;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
        return Undo;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
        return Redo;
    case SDL_CONTROLLER_BUTTON_START:
        return Start;
    case SDL_CONTROLLER_BUTTON_BACK:
        return Select;
    default:
        return Nothing;
    }
}

void loop(App &app, SDL_Window *window) {
    // Some backends enumerate an already connected pad without a hotplug event.
    for (int i = 0; !app.pad && i < SDL_NumJoysticks(); ++i)
        if (SDL_IsGameController(i))
            app.pad = SDL_GameControllerOpen(i);
    if (app.handheld)
        SDL_Log("Controller: %s", app.pad ? SDL_GameControllerName(app.pad) : "none");
    auto prev = SDL_GetPerformanceCounter();
    Key held = Nothing;
    double repeat = 0;
    bool trigger[2] = {};
    bool focused = true;
    while (!app.quit) {
        Uint64 tick = SDL_GetPerformanceCounter();
        double dt = double(tick - prev) / SDL_GetPerformanceFrequency();
        prev = tick;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_QUIT:
                app.quit = true;
                break;
            case SDL_WINDOWEVENT:
                if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                    focused = false;
                    held = Nothing;
                    if (app.screen == Play)
                        app.input(Start);
                }
                if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
                    focused = true;
                break;
            case SDL_KEYDOWN: {
                Key key = keyboard(e.key.keysym.sym);
                if (e.key.keysym.sym == SDLK_f && !e.key.repeat)
                    SDL_SetWindowFullscreen(window, SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN
                                                        ? 0
                                                        : SDL_WINDOW_FULLSCREEN_DESKTOP);
                if (!e.key.repeat || key <= Down)
                    app.input(key);
                break;
            }
            case SDL_MOUSEWHEEL:
                if (app.screen == Play && e.wheel.y != 0)
                    app.input(e.wheel.y > 0 ? Prev : Next);
                break;
            case SDL_MOUSEBUTTONDOWN:
                app.mouse(e.button.x / 2.f, e.button.y / 2.f, e.button.button);
                break;
            case SDL_MOUSEMOTION:
                app.mouse(e.motion.x / 2.f, e.motion.y / 2.f, 0);
                break;
            case SDL_CONTROLLERDEVICEADDED:
                if (!app.pad && !app.testing && SDL_IsGameController(e.cdevice.which))
                    app.pad = SDL_GameControllerOpen(e.cdevice.which);
                break;
            case SDL_CONTROLLERDEVICEREMOVED:
                if (app.pad && !SDL_GameControllerGetAttached(app.pad)) {
                    SDL_GameControllerClose(app.pad);
                    app.pad = nullptr;
                    held = Nothing;
                    trigger[0] = trigger[1] = false;
                }
                break;
            case SDL_CONTROLLERBUTTONDOWN: {
                Key key = controller(e.cbutton.button);
                app.input(key);
                if (key <= Down) {
                    held = key;
                    repeat = app.now + .32;
                }
                break;
            }
            case SDL_CONTROLLERBUTTONUP:
                if (held == controller(e.cbutton.button))
                    held = Nothing;
                break;
            case SDL_CONTROLLERAXISMOTION:
                for (int i = 0; i < 2; i++)
                    if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT + i) {
                        if (e.caxis.value > 16000 && !trigger[i]) {
                            app.input(i ? Next : Prev);
                            trigger[i] = true;
                        }
                        if (e.caxis.value < 8000)
                            trigger[i] = false;
                    }
                break;
            }
        }
        if (held != Nothing && repeat <= app.now) {
            app.input(held);
            repeat = app.now + .11;
        }
        app.update(std::min(.25, dt));
        SDL_RenderClear(app.g.r);
        app.draw();
        SDL_RenderPresent(app.g.r);
        double spent = double(SDL_GetPerformanceCounter() - tick) / SDL_GetPerformanceFrequency();
        double wait = 1. / (!focused ? 15 : app.opt(Power) ? 30 : 60) - spent;
        if (wait > .001)
            SDL_Delay(Uint32(wait * 1000));
    }
    app.save();
}

void testUI(App &a) {
    if (!a.audio.ready())
        throw std::runtime_error("Missing audio or playback device");
    auto check = [](bool ok) {
        if (!ok)
            throw std::runtime_error("Unexpected game state");
    };
    auto capture = [&](string name) {
        a.update(.4);
        a.draw();
        int width = a.handheld ? 640 : 1280;
        auto *s = SDL_CreateRGBSurfaceWithFormat(0, width, width * 3 / 4, 32, SDL_PIXELFORMAT_ARGB8888);
        check(s != nullptr);
        check(SDL_RenderReadPixels(a.g.r, &s->clip_rect, s->format->format, s->pixels, s->pitch) == 0);
        check(SDL_SaveBMP(s, (name + ".bmp").c_str()) == 0);
        SDL_FreeSurface(s);
        SDL_RenderPresent(a.g.r);
    };
    if (!a.handheld) {
        // Render the menu object into its own transparent application icon.
        png_image icon{};
        icon.version = PNG_IMAGE_VERSION;
        icon.width = icon.height = 887;
        icon.format = PNG_FORMAT_RGBA;
        vector<Uint8> pixels(PNG_IMAGE_SIZE(icon));
        SDL_Rect src{0, 0, 887, 887};
        SDL_SetTextureBlendMode(a.g.boxes, SDL_BLENDMODE_NONE);
        auto *iconTarget =
            SDL_CreateTexture(a.g.r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, 887, 887);
        check(iconTarget && SDL_SetRenderTarget(a.g.r, iconTarget) == 0);
        SDL_RenderCopy(a.g.r, a.g.boxes, &src, nullptr);
        check(SDL_RenderReadPixels(a.g.r, nullptr, SDL_PIXELFORMAT_RGBA32, pixels.data(), 887 * 4) == 0);
        check(png_image_write_to_file(&icon, "icon.png", 0, pixels.data(), 0, nullptr));
        SDL_SetRenderTarget(a.g.r, nullptr);
        SDL_DestroyTexture(iconTarget);
        SDL_SetTextureBlendMode(a.g.boxes, SDL_BLENDMODE_BLEND);
    }
    // The first and last pixels of the visible board and all cell centers
    // should dispatch to their matching tile on every supported grid.
    for (int n = 4; n <= 9; ++n) {
        check(Porcelain::cellAt(30, 35, n) == 0);
        check(Porcelain::cellAt(436.9f, 441.9f, n) == n * n - 1);
        check(Porcelain::cellAt(437, 441, n) == -1 && Porcelain::cellAt(30, 442, n) == -1);
        for (int i = 0; i < n * n; ++i)
            check(Porcelain::cellAt(30 + (i % n + .5f) * 407 / n, 35 + (i / n + .5f) * 407 / n, n) == i);
    }
    capture("home");
    a.input(Accept);
    a.input(Accept);
    a.mouse(480, 308, SDL_BUTTON_LEFT);
    check(a.run().step == 1 && a.run().board()[a.run().cursor] == '2');
    a.mouse(487, 424, SDL_BUTTON_LEFT);
    check(a.run().step == 0);
    a.mouse(487, 424, SDL_BUTTON_RIGHT);
    check(a.run().step == 1);
    a.mouse(542, 424, SDL_BUTTON_LEFT);
    check(a.screen == Guide);
    a.input(Back);
    a.mouse(597, 424, SDL_BUTTON_LEFT);
    check(a.screen == Pause);
    a.input(Up);
    a.input(Accept);
    check(a.screen == Home && a.data.last == 0);
    a.pick = 2;
    a.input(Accept);
    check(a.run().step == 1);
    a.input(Start);
    a.input(Down);
    a.input(Down);
    a.input(Accept);
    for (int j = 0; j < Limit; j++)
        a.input(Down);
    a.input(Right);
    a.input(Back);
    a.input(Back);
    a.update(601);
    check(a.screen == Timeout);
    a.input(Accept);
    check(a.screen == Play && !a.opt(Limit));
    a.input(Start);
    for (int j = 0; j < 3; j++)
        a.input(Down);
    a.input(Accept);
    a.input(Down);
    a.input(Accept);
    check(a.screen == Play && a.run().step == 0);
    a.go(Home);
    a.input(Accept);
    capture("library");
    a.input(Accept);
    check(a.screen == Play);
    capture("sun");
    a.input(Start);
    capture("pause");
    a.input(Down);
    a.input(Down);
    a.input(Accept);
    capture("settings");
    a.input(Back);
    a.input(Back);
    a.input(Select);
    capture("guide");
    a.input(Back);
    check(a.screen == Play);
    for (int i = 0; i < 20; ++i) {
        if (i == 10) {
            a.input(Down);
            a.input(Down);
            a.input(Accept);
            check(a.screen == Home);
            a.input(Right);
            a.input(Accept);
            a.input(Accept);
        } else if (i != 0)
            a.input(Accept);
        check(a.screen == Play && a.id == i);
        if (i == 10) {
            capture("garden");
            a.input(Second);
            check(a.run().board()[a.run().cursor] == '2');
            a.input(Clear);
            a.input(Help);
            a.input(Help);
            a.input(Help);
            capture("lantern");
        }
        if (i == 19)
            capture("bridges");
        if (i == 9)
            capture("links");
        for (int j = 0; j < 100 && a.screen == Play; ++j) {
            a.input(Help);
            a.input(Help);
            if (i == 0 && j == 0)
                capture("hint");
            a.input(Help);
            if (i == 5 && j == 3)
                capture("porcelain");
            if (i == 15 && j == 2) {
                a.update(.9);
                capture("porcelain-garden");
            }
            if (i == 19 && j == 3)
                capture("porcelain-bridges");
        }
        check(a.screen == Win && !a.saveError);
        a.update(1.3);
        if (i == 0)
            capture("win");
    }
    a.go(Stats);
    capture("stats");
    Profile restored;
    check(restored.load(a.file, a.levels));
    for (auto &r : restored.runs)
        check(r.best >= 0);
    std::cout << "Completed both menu paths and all 20 levels.\n";
}
} // namespace hg
int main(int argc, char **argv) {
    using namespace hg;
    const auto hasArg = [&](const string &flag) {
        return std::find(argv + 1, argv + argc, flag) != argv + argc;
    };
    const bool testing = hasArg("--test"), handheld = hasArg("--handheld");
    if (hasArg("--probe")) {
        SDL_version v{};
        SDL_GetVersion(&v);
        std::cout << "SDL " << int(v.major) << "." << int(v.minor) << "." << int(v.patch) << "\n";
        return SDL_VERSIONNUM(v.major, v.minor, v.patch) >= SDL_VERSIONNUM(2, 0, 18) ? 0 : 1;
    }
    try {
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
        SDL_SetHint(SDL_HINT_VIDEO_MAC_FULLSCREEN_SPACES, "1");

        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER) < 0 || TTF_Init() < 0)
            throw std::runtime_error(SDL_GetError());
        SDL_InitSubSystem(SDL_INIT_AUDIO);
        if (handheld)
            SDL_ShowCursor(SDL_DISABLE);
        SDL_Rect bounds{0, 0, 1280, 960};
        SDL_GetDisplayUsableBounds(0, &bounds);
        int w = handheld  ? 640
                : testing ? 1280
                          : std::clamp(std::min(bounds.w - 80, (bounds.h - 100) * 4 / 3), 640, 1280);
        auto *window =
            SDL_CreateWindow("Hiên Gốm", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, w * 3 / 4,
                             testing    ? SDL_WINDOW_HIDDEN
                             : handheld ? SDL_WINDOW_FULLSCREEN_DESKTOP
                                        : SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
        if (!window)
            throw std::runtime_error(SDL_GetError());
        SDL_SetWindowMinimumSize(window, 640, 480);
        auto *renderer =
            SDL_CreateRenderer(window, -1,
                               handheld && std::getenv("HIENGOM_SOFTWARE") ? SDL_RENDERER_SOFTWARE
                                                                           : SDL_RENDERER_ACCELERATED);
        if (!renderer)
            renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
        if (!renderer)
            throw std::runtime_error(SDL_GetError());
        SDL_RendererInfo info{};
        SDL_GetRendererInfo(renderer, &info);
        SDL_Log("Hiên Gốm — %s, %s, %s", SDL_GetCurrentVideoDriver(), info.name,
                SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "silent");
        SDL_RenderSetLogicalSize(renderer, 1280, 960);
        char *base = SDL_GetBasePath();
        fs::path assets = fs::path(base ? base : ".") / "assets";
        SDL_free(base);
        if (handheld && std::getenv("HIENGOM_ASSETS"))
            assets = std::getenv("HIENGOM_ASSETS");
        if (!fs::exists(assets / "levels.txt"))
            assets = "assets";
        fs::path save;
        if (testing) {
            save = "test-ui.sav";
        } else if (handheld && std::getenv("HIENGOM_SAVE_DIR")) {
            save = fs::path(std::getenv("HIENGOM_SAVE_DIR")) / "game.sav";
        } else {
            auto *folder = SDL_GetPrefPath("HienGom", "Demo");
            if (!folder)
                throw std::runtime_error(SDL_GetError());
            save = fs::path(folder) / "game.sav";
            SDL_free(folder);
        }
        {
            Paint paint(renderer, assets);
            App app(paint, save, testing, handheld);
            if (testing)
                testUI(app);
            else if (!handheld || mapHandheld(paint, save.parent_path()))
                loop(app, window);
        }
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
    } catch (const std::exception &ex) {
        std::cerr << ex.what() << "\n";
        if (!testing && !handheld)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Hiên Gốm", ex.what(), nullptr);
        return 1;
    }
    return 0;
}

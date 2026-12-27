#include "game.hpp"
#include <iostream>
using namespace hg;
#define CHECK(condition)                                                                                \
    do {                                                                                                \
        if (!(condition))                                                                               \
            throw std::runtime_error(#condition);                                                       \
    } while (false)
int main(int, char **argv) {
    auto levels = loadLevels(argv[1]);
    for (auto &l : levels) {
        Run r;
        r.reset(l);
        auto b = r.board();
        for (int i = 0; i < l.size(); ++i)
            if (l.fixed(i)) {
                r.cursor = i;
                CHECK(!r.put(l, '0'));
            }
        for (auto h : l.proof) {
            r.cursor = h.tile;
            CHECK(l.hint(r.board()).tile == h.tile);
            CHECK(r.put(l, l.goal[h.tile]));
            auto bad = l.mistakes(r.board(), true, true);
            CHECK(std::count(bad.begin(), bad.end(), true) == 0);
            CHECK(r.moveHistory(-1));
            CHECK(r.moveHistory(1));
        }
        CHECK(l.solved(r.board()));
        for (auto [a, c, e] : l.edges) {
            string wrong = l.start();
            wrong[a] = '1';
            wrong[c] = e ? '2' : '1';
            CHECK(l.mistakes(wrong, true, false)[a]);
        }
        r.reset(l);
        int i = l.proof.front().tile;
        r.cursor = i;
        CHECK(r.put(l, l.goal[i] == '1' ? '2' : '1'));
        CHECK(l.hint(r.board()).reason == 0);
        CHECK(l.mistakes(r.board(), false, true)[i]);
        CHECK(!l.mistakes(r.board(), false, false)[i]);
        CHECK(r.moveHistory(-1));
        CHECK(r.put(l, l.goal[i]));
        CHECK(!r.moveHistory(1));
    }
    CHECK(levels[0].mistakes("1100110000000000", true, false)[5]);
    CHECK(levels[0].mistakes("1110000000000000", true, false)[0]);
    string b(25, '0');
    b[0] = b[6] = '1';
    CHECK(levels[10].mistakes(b, true, false)[6]);
    b[6] = '0';
    CHECK(levels[10].excluded(b, 6));
    Profile p;
    auto &r = p.runs[0];
    r.reset(levels[0]);
    p.setLast(0);
    r.put(levels[0], '1');
    p.opt[Music] = 3;
    fs::path f = "test-save.sav";
    CHECK(p.save(f));
    CHECK(r.moveHistory(-1));
    CHECK(p.save(f));
    Profile q;
    CHECK(q.load(f, levels));
    CHECK(q.opt[Music] == 3);
    CHECK(q.runs[0].step == 0);
    CHECK(q.runs[0].moveHistory(1));
    std::ofstream(f) << "corrupt";
    Profile restored;
    CHECK(restored.load(f, levels));
    CHECK(restored.runs[0].step == 1);
    fs::remove(f);
    fs::remove(f.string() + ".bak");
    std::cout << "Rules, history, hints, settings and recovery passed\n";
}

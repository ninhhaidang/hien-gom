#pragma once
#include "paint.hpp"

namespace hg {
// Coordinates are in the 640 x 480 logical canvas, shared with mouse input.
struct Porcelain {
    Paint &g;
    static constexpr Box surface{30, 35, 407, 407};
    static constexpr Color ink = 0x343931, muted = 0x69665b, rust = 0xac4124, paper = 0xfaf7ee;
    static constexpr float left = 475, right = 609;
    static constexpr Color palette[] = {0xafc9ba, 0xe4b2a0, 0xefd393, 0xaec8d5, 0xd3b5c7,
                                        0xd2d69f, 0xecbe88, 0xbcb9da, 0x91c5c6};

    static Box action(int row) { return {471, 258.5f + 33 * row, 142, 33}; }
    static Box utility(int i) { return {466.f + i * 55, 403, 42, 42}; }

    static int cellAt(float x, float y, int n) {
        if (!surface.has(x, y))
            return -1;
        return int((x - surface.x) * n / surface.w) + n * int((y - surface.y) * n / surface.h);
    }

    void frame(float zoom) {
        g.blit(g.washi, {-zoom, -31.68f - zoom * .75f, 704 + 2 * zoom, 528 + 1.5f * zoom});
        Box slab = surface.inset(-9);
        for (int i = 18; i > 0; --i)
            g.box(slab.inset(-i * .85f).shift(4, 10), 16 + i * .85f, 0x482d11, i > 10 ? 2 : 5);
        g.box(slab.shift(0, 4), 16, 0xbcb4a4);
        g.box(slab, 16, 0xfffdf7);
        g.box(slab.inset(1), 15, 0xf5f2e9);
        g.box(surface.inset(-1), 6, 0xcfc8b9);
        g.box(surface, 5, 0xafa799);
    }
    void tile(Box b, int region, bool highlight, bool error) {
        g.box(b, 3, 0xc6bdae);
        b.h -= .8f;
        g.box(b, 3, region >= 0 ? palette[region] : 0xf5f1e8);
        if (region < 0) {
            g.glow(b.x + b.w * .26f, b.y + b.h * .15f, b.w * 1.06f, b.h * .96f, 0xfffefa, 190);
            g.glow(b.x + b.w * .79f, b.y + b.h * .85f, b.w * .92f, b.h * .72f, 0xab8d61, 22);
        }
        g.line(b.x + 2, b.y + .7f, b.x + b.w - 2, b.y + .7f, .85f, 0xffffff, 148);
        g.line(b.x + .7f, b.y + 2, b.x + .7f, b.y + b.h - 2, .85f, 0xffffff, 112);
        if (highlight)
            g.box(b, 3, region < 0 ? 0xbb8d44 : 0xffffff, region < 0 ? 22 : 42);
        if (error)
            g.box(b, 3, 0xf0393a, 86);
    }
    void mark(Box b, int region, bool fixed) {
        float x = b.x + 7, y = b.y + 7;
        if (fixed) {
            g.oval(x + 1, y + 1, 2, 2, 0xa08353);
            g.oval(x + .5f, y + .5f, .75f, .75f, 0xffefbb);
        } else if (region >= 0) {
            for (int j = 0; j <= region % 3; ++j, x += 3.9f) {
                if (region < 3)
                    g.oval(x, y, 1.2, 1.2, ink, 162);
                else if (region < 6)
                    g.line(x - 1, y + 1.6f, x + 1, y - 1.6f, 1.25f, ink, 162);
                else
                    g.rect({x - 1.3f, y - 1.3f, 2.6f, 2.6f}, ink, 162);
            }
        }
    }
    void ring(float x, float y, float radius, Color c, float thickness = 1.5f) {
        constexpr int segments = 24;
        float px = x + radius, py = y;
        for (int i = 1; i <= segments; i++) {
            float u = x + radius * std::cos(i * pi * 2 / segments),
                  v = y + radius * std::sin(i * pi * 2 / segments);
            g.line(px, py, u, v, thickness, c);
            px = u;
            py = v;
        }
    }
    void focus(Box b, bool empty, bool hint, bool error) {
        Color c = error ? 0xb31e32 : hint ? 0x674987 : rust;
        g.box(b, 3, c, 19);
        float length = std::min(12.f, b.w * .18f);
        for (int dx : {-1, 1})
            for (int dy : {-1, 1}) {
                float x = dx > 0 ? b.x + 2.8f : b.x + b.w - 2.8f,
                      y = dy > 0 ? b.y + 2.8f : b.y + b.h - 2.8f;
                g.line(x - dx, y, x + dx * length, y, 2.25f, c);
                g.line(x, y, x, y + dy * length, 2.25f, c);
            }
        if (empty)
            ring(b.x + b.w / 2, b.y + b.h / 2, 3.5f, c);
    }
    void joint(float x, float y, bool horizontal, bool bridge, bool same) {
        g.oval(x, y, 8, 8, 0xb7ad97);
        g.oval(x, y, 7, 7, 0xfffcf1);
        auto bar = [&](float u, float v, float a, float b) {
            g.line(x + (horizontal ? u : v), y + (horizontal ? v : u), x + (horizontal ? a : b),
                   y + (horizontal ? b : a), bridge ? 1.5f : 2.f, bridge ? 0x9a492b : ink);
        };
        if (bridge) {
            for (int t : {-1, 1}) {
                bar(-5, 2.4f * t, 5, 2.4f * t);
                bar(t * 2, -3, t * 2, 3);
            }
        } else if (same)
            bar(-5, 0, 5, 0);
        else {
            bar(-5, 0, -1.65f, 0);
            bar(1.65f, 0, 5, 0);
        }
    }
    void heading(bool garden, int stage, int n, const string &clock, int count, int total) {
        g.box({left, 40, 21, 21}, 4, rust);
        g.oval(left + 10.5f, 48, 4, 4, paper);
        for (float y : {53.f, 56.f}) {
            for (int i = 0; i < 14; i++)
                g.line(left + 3 + i, y - std::sin(i * pi / 7), left + 4 + i,
                       y - std::sin((i + 1) * pi / 7), 1.1f, paper);
        }
        g.text(Face::Board, "H I Ê N   G Ố M", 505, 51, 11, ink, 103, -1);
        g.text(Face::Heading, garden ? "Vườn" : "Nắng", left - 1, 101, 43, ink, 144, -1);
        g.text(Face::Heading, garden ? "Đèn" : "& Mưa", left - 1, 144, 42, ink, 144, -1);
        g.text(Face::Board, string("Màn ") + (stage < 10 ? "0" : "") + std::to_string(stage), left, 182,
               13, ink, 74, -1);
        string size = std::to_string(n);
        g.text(Face::Board, size + " × " + size, right, 182, 13, muted, 60, 1);
        g.line(left, 201, right, 201, 1, 0x5c5538, 80);
        if (!clock.empty()) {
            ring(left + 8, 225, 6.6f, muted, 1.3);
            g.line(left + 8, 221, left + 8, 225, 1.25, muted);
            g.line(left + 8, 225, left + 11, 227, 1.25, muted);
            g.text(Face::Board, clock, left + 47, 225, 15, ink, 57);
        }
        g.text(Face::Board, std::to_string(count) + " / " + std::to_string(total), right, 225, 13, ink,
               55, 1);
        g.line(left, 245, right, 245, 2, 0x5c5538, 80);
        if (count > 0)
            g.line(left, 245, left + (right - left) * std::min(count, total) / total, 245, 2, rust);
    }
    void controls(bool garden) {
        const char *labels[] = {garden ? "Đặt đèn" : "Mặt trời", garden ? "Loại ô" : "Giọt nước",
                                "Xóa ô", "Gợi ý"};
        for (int i = 0; i < 4; ++i) {
            auto bounds = action(i);
            float x = right - 10, y = bounds.y + bounds.h / 2;
            g.box({left, y - 9.5f, 19, 19}, 4, 0x696457, 130);
            g.box({left + .8f, y - 8.7f, 17.4f, 17.4f}, 3.3, 0xf7edda);
            g.text(Face::Board, string(1, "ABXY"[i]), left + 9.5f, y, 12, ink);
            g.text(Face::Board, labels[i], left + 30, y, 13, ink, 80, -1);
            if (i == 0 || (!garden && i == 1))
                g.token(garden ? 3 : i + 1, x, y, 18);
            else if (i == 1) {
                g.line(x - 4, y - 4, x + 4, y + 4, 1.6f, ink);
                g.line(x - 4, y + 4, x + 4, y - 4, 1.6f, ink);
            } else if (i == 2) {
                g.line(x - 7, y + 1, x + 2, y - 8, 1.5, ink);
                g.line(x + 2, y - 8, x + 8, y - 2, 1.5, ink);
                g.line(x + 8, y - 2, x - 1, y + 7, 1.5, ink);
                g.line(x - 7, y + 1, x - 1, y + 7, 1.5, ink);
                g.line(x - 1, y + 7, x + 8, y + 7, 1.5, ink);
                g.line(x - 3, y - 3, x + 3, y + 3, 1.5, ink);
            } else {
                ring(x, y - 3, 6, ink, 1.5);
                for (float dy : {5.f, 8.f})
                    g.line(x - 2.5f, y + dy, x + 2.5f, y + dy, 1.6, ink);
            }
        }
    }
    void utilities(bool canUndo, bool canRedo) {
        g.line(left, 396, right, 396, 1, 0x5c5538, 80);
        float x = utility(0).x + 21, y = utility(0).y + 21;
        int alpha = canUndo || canRedo ? 255 : 130;
        g.line(x - 8, y - 2, x + 4, y - 2, 1.6, ink, alpha);
        g.line(x + 4, y - 2, x + 7, y + 1, 1.6, ink, alpha);
        g.line(x + 7, y + 1, x + 7, y + 6, 1.6, ink, alpha);
        for (int sign : {-1, 1})
            g.line(x - 8, y - 2, x - 3, y - 2 + sign * 5, 1.6, ink, alpha);
        x = utility(1).x + 21;
        for (int sign : {-1, 1}) {
            for (float t : {-5.f, 6.f}) {
                g.line(x, y + t, x + sign * 4, y + t - 1.5f, 1.5, ink);
                g.line(x + sign * 4, y + t - 1.5f, x + sign * 9, y + t - 1, 1.5, ink);
            }
            g.line(x + sign * 9, y - 6.7f, x + sign * 9, y + 5.6f, 1.5, ink);
            g.box({utility(2).x + 21 + sign * 3.3f - 1.5f, y - 7, 3, 14}, 1.5, ink);
        }
        g.line(x, y - 5, x, y + 6, 1.4, ink);
    }
};
} // namespace hg

#pragma once
#include "game.hpp"
#include <SDL.h>
#include <SDL_ttf.h>
#include <map>
#include <png.h>
#include <unordered_map>
namespace hg {
using Color = unsigned;
constexpr Color cream = 0xfff3cc, ink = 0x492c23, gold = 0xffcd6a, tea = 0x1b514b, red = 0xac3d28;
constexpr float pi = 3.14159265f;
struct Box {
    float x, y, w, h;
    bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; }
    Box inset(float d) const { return {x + d, y + d, w - d * 2, h - d * 2}; }
    Box shift(float dx, float dy) const { return {x + dx, y + dy, w, h}; }
};
inline SDL_Color color(Color c, int a = 255) {
    return {Uint8(c >> 16), Uint8(c >> 8), Uint8(c), Uint8(a)};
}
struct Paint {
    SDL_Renderer *r;
    fs::path root;
    SDL_Texture *back, *boxes, *halo;
    std::map<int, TTF_Font *> fonts;
    std::unordered_map<string, SDL_Texture *> glyphs;
    SDL_Texture *image(const char *name) {
        png_image png{};
        png.version = PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&png, (root / name).c_str()))
            throw std::runtime_error(name);
        png.format = PNG_FORMAT_RGBA;
        vector<Uint8> buf(PNG_IMAGE_SIZE(png));
        if (!png_image_finish_read(&png, nullptr, buf.data(), 0, nullptr))
            throw std::runtime_error(name);
        auto *tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, png.width,
                                      png.height);
        SDL_UpdateTexture(tex, nullptr, buf.data(), png.width * 4);
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        png_image_free(&png);
        return tex;
    }
    Paint(SDL_Renderer *renderer, fs::path assets) : r(renderer), root(assets) {
        back = image("art/veranda.png");
        boxes = image("art/boxes.png");
        halo = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 128, 128);
        vector<SDL_Color> pixels;
        for (int j = -64; j < 64; j++)
            for (int i = -64; i < 64; i++)
                pixels.push_back(
                    color(0xffffff, 255 * std::pow(std::max(0., 1. - (i * i + j * j) / 4096.), 3)));
        SDL_UpdateTexture(halo, nullptr, pixels.data(), 512);
        SDL_SetTextureBlendMode(halo, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    }
    void clearText() {
        for (auto &e : glyphs)
            SDL_DestroyTexture(e.second);
        glyphs.clear();
    }
    ~Paint() {
        clearText();
        for (auto &e : fonts)
            TTF_CloseFont(e.second);
        for (auto *t : {back, boxes, halo})
            SDL_DestroyTexture(t);
    }
    void blit(SDL_Texture *t, Box b, Color c = 0xffffff, int a = 255, SDL_Rect *src = nullptr) {
        auto col = color(c, a);
        SDL_SetTextureColorMod(t, col.r, col.g, col.b);
        SDL_SetTextureAlphaMod(t, a);
        SDL_FRect target{2 * b.x, 2 * b.y, 2 * b.w, 2 * b.h};
        SDL_RenderCopyF(r, t, src, &target);
    }
    void glow(float x, float y, float w, float h, Color c, int a) {
        blit(halo, {x - w / 2, y - h / 2, w, h}, c, a);
    }
    void rect(Box b, Color c, int a = 255) {
        auto k = color(c, a);
        SDL_SetRenderDrawColor(r, k.r, k.g, k.b, k.a);
        SDL_FRect f{b.x * 2, b.y * 2, b.w * 2, b.h * 2};
        SDL_RenderFillRectF(r, &f);
    }
    void poly(const vector<SDL_FPoint> &pts, Color c, int a = 255) {
        SDL_Vertex vs[64];
        int idx[192], n = int(pts.size());
        for (int i = 0; i < n; ++i) {
            vs[i] = {{2 * pts[i].x, 2 * pts[i].y}, color(c, a), {0, 0}};
            if (i > 1) {
                idx[3 * i - 6] = 0;
                idx[3 * i - 5] = i - 1;
                idx[3 * i - 4] = i;
            }
        }
        SDL_RenderGeometry(r, nullptr, vs, n, idx, 3 * n - 6);
    }
    void oval(float x, float y, float w, float h, Color c, int a = 255) {
        vector<SDL_FPoint> pts;
        pts.reserve(32);
        for (int i = 0; i < 32; ++i)
            pts.push_back({x + w * std::cos(pi * i / 16), y + h * std::sin(pi * i / 16)});
        poly(pts, c, a);
    }
    void box(Box b, float rad, Color c, int a = 255) {
        rad = std::min({rad, b.w * .5f, b.h * .5f});
        vector<SDL_FPoint> pts;
        pts.reserve(28);
        for (int j = 0; j < 4; ++j)
            for (int i = 0; i <= 6; ++i) {
                float t = pi * (j * .5f + i / 12.f);
                pts.push_back({b.x + (j == 0 || j == 3 ? b.w - rad : rad) + rad * std::cos(t),
                               b.y + (j <= 1 ? b.h - rad : rad) + rad * std::sin(t)});
            }
        poly(pts, c, a);
    }
    void line(float x, float y, float u, float v, float width, Color c, int a = 255) {
        float k = width / (2 * std::max(.01f, std::hypot(x - u, y - v))), dx = (y - v) * k,
              dy = (u - x) * k;
        poly({{x + dx, y + dy}, {u + dx, v + dy}, {u - dx, v - dy}, {x - dx, y - dy}}, c, a);
    }
    void label(string s, float x, float y, int px, Color c = ink, float max = 630, bool serif = false,
               int align = 0, int a = 255) {
        if (s.empty())
            return;
        int id = serif ? -px : px;
        auto &font = fonts[id];
        if (!font)
            font = TTF_OpenFont((root / (serif ? "fonts/display.ttf" : "fonts/ui.ttf")).c_str(), px * 2);
        if (!font)
            throw std::runtime_error(TTF_GetError());
        auto &tex = glyphs[std::to_string(id) + ":" + s];
        if (!tex) {
            auto *surf = TTF_RenderUTF8_Blended(font, s.c_str(), color(0xffffff));
            if (!surf)
                throw std::runtime_error(TTF_GetError());
            tex = SDL_CreateTextureFromSurface(r, surf);
            SDL_FreeSurface(surf);
        }
        int w, h;
        SDL_QueryTexture(tex, nullptr, nullptr, &w, &h);
        float k = std::min(.5f, max / w);
        blit(tex, {x - (align + 1) * w * k * .5f, y - h * k * .5f, w * k, h * k}, c, a);
    }
    void panel(Box b, Color face = 0xffebbe) {
        box(b.shift(0, 6), 16, 0x251310, 150);
        box(b, 16, 0x66371f);
        box(b.inset(2), 14, 0xeab365);
        box(b.inset(4), 12, face);
    }
    void token(int type, float x, float y, float s) {
        glow(x, y + s * .34f, s * 1.26f, s * .51f, 0x351609, 120);
        if (type == 1) {
            for (int i = 0; i < 8; i++) {
                float a = i * pi / 4, u = std::cos(a) * s, v = std::sin(a) * s;
                line(x + .33f * u, y + .33f * v, x + .47f * u, y + .47f * v, .072f * s, 0xb95417);
                line(x + .33f * u, y + .33f * v - 1, x + .47f * u, y + .47f * v - 1, .05f * s, 0xffbb30);
            }
            oval(x, y + .03f * s, .298f * s, .298f * s, 0x9e4316);
            oval(x, y, .28f * s, .28f * s, 0xf48919);
            oval(x, y - .038f * s, .255f * s, .226f * s, 0xffbd22);
            glow(x - .06f * s, y - .11f * s, .57f * s, .52f * s, 0xffef71, 245);
            oval(x - .108f * s, y - .15f * s, .075f * s, .04f * s, 0xfff4bc);
        } else if (type == 2) {
            auto drop = [&](float d, float h, Color c) {
                vector<SDL_FPoint> pts{{x, y + h - .48f * d}};
                for (int i = 0; i <= 24; i++) {
                    float t = (-.21f + i * 1.42f / 24) * pi;
                    pts.push_back({x + .33f * d * std::cos(t), y + h + (.1f + .33f * std::sin(t)) * d});
                }
                poly(pts, c);
            };
            drop(s, 1, 0x174567);
            drop(.92f * s, 0, 0x167395);
            drop(.8f * s, -.02f * s, 0x3eb5ca);
            glow(x - .06f * s, y + .18f * s, .57f * s, .38f * s, 0xa6faff, 210);
            oval(x - .144f * s, y + .04f * s, .05f * s, .10f * s, 0xe0fcff);
        } else {
            glow(x, y, 1.65f * s, 1.65f * s, 0xffdf65, 200);
            box({x - .07f * s, y + .27f * s, .14f * s, .24f * s}, 2, 0xa92f1c);
            for (float t : {-.41f, .31f})
                box({x - .21f * s, y + t * s, .42f * s, .115f * s}, 2, 0x4f241b);
            oval(x, y, .418f * s, .38f * s, 0x70291b);
            oval(x, y, .377f * s, .34f * s, 0xd13518);
            oval(x, y, .25f * s, .337f * s, 0xff7520);
            oval(x, y, .139f * s, .32f * s, 0xffbe39);
            glow(x, y, .66f * s, .7f * s, 0xffed8e, 245);
            for (float t : {-.2f, 0.f, .2f})
                line(x - .31f * s, y + t * s, x + .31f * s, y + t * s, 1, 0x9a3417, 103);
            oval(x - .15f * s, y - .166f * s, .086f * s, .052f * s, 0xfff1ad);
        }
    }
};
} // namespace hg

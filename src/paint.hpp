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
enum class Face { Menu, Display, Board, Heading };
struct Paint {
    SDL_Renderer *r;
    fs::path root;
    SDL_Texture *back, *boxes, *halo, *washi, *ceramics;
    int boxSize = 0, tokenSize = 0;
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
        if (!tex || SDL_UpdateTexture(tex, nullptr, buf.data(), png.width * 4) < 0)
            throw std::runtime_error(string(name) + ": " + SDL_GetError());
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        png_image_free(&png);
        return tex;
    }
    Paint(SDL_Renderer *renderer, fs::path assets) : r(renderer), root(assets) {
        back = image("art/veranda.png");
        boxes = image("art/boxes.png");
        washi = image("art/washi.png");
        ceramics = image("art/ceramics.png");
        SDL_QueryTexture(boxes, nullptr, nullptr, nullptr, &boxSize);
        SDL_QueryTexture(ceramics, nullptr, nullptr, nullptr, &tokenSize);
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
        for (auto *t : {back, boxes, halo, washi, ceramics})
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
        text(serif ? Face::Display : Face::Menu, s, x, y, px, c, max, align, a);
    }
    void text(Face face, const string &s, float x, float y, int px, Color c, float max = 630,
              int align = 0, int a = 255) {
        if (s.empty())
            return;
        constexpr const char *files[] = {"fonts/ui.ttf", "fonts/display.ttf",
                                         "fonts/BeVietnamPro-Medium.ttf", "fonts/Newsreader-430.ttf"};
        int id = px * 4 + int(face);
        auto &font = fonts[id];
        if (!font)
            font = TTF_OpenFont((root / files[int(face)]).c_str(), px * 2);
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
    void token(int type, float x, float y, float size) {
        // The atlas has three equal square cells, with different margins around each shape.
        constexpr float scales[] = {1.22f, 1.11f, 1.19f};
        float side = size * scales[type - 1];
        SDL_Rect source{tokenSize * (type - 1), 0, tokenSize, tokenSize};
        Box tile{x - side / 2, y - side / 2, side, side};
        glow(x + 1, y + size * .29f, size * 1.47f, size * .86f, 0x4c3118, 76);
        blit(ceramics, tile.shift(.6f, 2.1f), 0x3b2517, 67, &source);
        blit(ceramics, tile, 0xffffff, 255, &source);
    }
};
} // namespace hg

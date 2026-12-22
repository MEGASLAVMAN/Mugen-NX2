#pragma once
#include "game.hpp"
#include <map>
namespace mgn {
struct SoftGfx : Gfx {
    int W, H; std::vector<uint32_t> fb; // RGBA bytes r,g,b,a
    struct Tex { int w = 0, h = 0; std::vector<uint32_t> px; bool ok = false; };
    std::map<std::pair<Sff*, int>, Tex> cache;
    SoftGfx(int w, int h) : W(w), H(h), fb(w * h, 0xFF000000u) {}
    int width() override { return W; } int height() override { return H; }
    void clear(float r, float g, float b) { uint32_t c = 0xFF000000u | ((int)(b * 255) << 16) | ((int)(g * 255) << 8) | (int)(r * 255); std::fill(fb.begin(), fb.end(), c); }
    Tex& tex(Sff& s, int k) { auto key = std::make_pair(&s, k); auto it = cache.find(key); if (it != cache.end()) return it->second; Tex t; t.ok = s.decode(k, t.px, t.w, t.h); return cache[key] = std::move(t); }
    void rect(double x, double y, double w, double h, float r, float g, float b, float a) override {
        int x0 = std::max(0, (int)x), y0 = std::max(0, (int)y), x1 = std::min(W, (int)(x + w)), y1 = std::min(H, (int)(y + h));
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) { uint32_t& d = fb[j * W + i]; int dr = d & 255, dg = (d >> 8) & 255, db = (d >> 16) & 255; dr = dr + (r * 255 - dr) * a; dg = dg + (g * 255 - dg) * a; db = db + (b * 255 - db) * a; d = 0xFF000000u | (db << 16) | (dg << 8) | dr; }
    }
    void sprite(Sff& s, int k, double x, double y, double sx, double sy, bool flipH, int trans, double alpha) override {
        if (trans >= 1000) { sprite(s, k, x, y, sx, sy, flipH, 3, 1.0 - (trans - 1000) / 256.0); sprite(s, k, x, y, sx, sy, flipH, 1, alpha); return; }
        Tex& t = tex(s, k); k &= 0xFFFFF; if (!t.ok) return; const SprNode& sn = s.spr[k]; int ax = sn.x, ay = sn.y; // eixo do proprio sprite
        double w = t.w * sx, h = t.h * sy; double left = flipH ? x - (t.w - ax) * sx : x - ax * sx, top = y - ay * sy;
        double ca = cos(rot), sa = sin(rot); bool rt = rot != 0; double R = rt ? sqrt(w * w + h * h) + std::fabs(left - x) + std::fabs(top - y) : 0;
        double ylo = std::min(top, top + h), yhi = std::max(top, top + h); /* sy negativo = espelhado (sombra) */ int x0 = rt ? std::max(0, (int)(x - R)) : std::max(0, (int)floor(left)), x1 = rt ? std::min(W, (int)(x + R)) : std::min(W, (int)ceil(left + w)), y0 = rt ? std::max(0, (int)(y - R)) : std::max(0, (int)floor(ylo)), y1 = rt ? std::min(H, (int)(y + R)) : std::min(H, (int)ceil(yhi));
        if (clipL > 0) x0 = std::max(x0, (int)std::min((double)W, floor(clipL + 0.5))); if (clipR < W) x1 = std::min(x1, (int)std::max(0.0, floor(clipR + 0.5)));
        if (clipT > 0) y0 = std::max(y0, (int)std::min((double)H, floor(clipT + 0.5))); if (clipB < H) y1 = std::min(y1, (int)std::max(0.0, floor(clipB + 0.5)));
        for (int j = y0; j < y1; j++) {
            for (int i = x0; i < x1; i++) {
                double px = i + 0.5, py = j + 0.5; if (rt) { double dx = px - x, dy = py - y; px = x + dx * ca - dy * sa; py = y + dx * sa + dy * ca; }
                int v = (int)floor((py - top) / sy); if (v < 0 || v >= t.h) continue; int u = (int)floor((px - left) / sx); if (u < 0 || u >= t.w) continue; if (flipH) u = t.w - 1 - u;
                uint32_t p = t.px[(size_t)v * t.w + u]; int pa = p >> 24; if (!pa) continue; uint32_t& d = fb[j * W + i];
                int sr = p & 255, sg = (p >> 8) & 255, sb = (p >> 16) & 255; sr = std::max(0, std::min(255, (int)(sr * fxMul[0] + fxAdd[0] * 255))); sg = std::max(0, std::min(255, (int)(sg * fxMul[1] + fxAdd[1] * 255))); sb = std::max(0, std::min(255, (int)(sb * fxMul[2] + fxAdd[2] * 255)));
                int dr = d & 255, dg = (d >> 8) & 255, db = (d >> 16) & 255;
                if (trans == 3) { double f = 1.0 - alpha * pa / 255; dr = (int)(dr * f); dg = (int)(dg * f); db = (int)(db * f); }
                else if (trans == 1) { dr = std::min(255, dr + (int)(sr * alpha * pa / 255)); dg = std::min(255, dg + (int)(sg * alpha * pa / 255)); db = std::min(255, db + (int)(sb * alpha * pa / 255)); }
                else if (trans == 2) { dr = std::max(0, dr - (int)(sr * pa / 255)); dg = std::max(0, dg - (int)(sg * pa / 255)); db = std::max(0, db - (int)(sb * pa / 255)); }
                else { double a2 = alpha * pa / 255.0; dr += (sr - dr) * a2; dg += (sg - dg) * a2; db += (sb - db) * a2; }
                d = 0xFF000000u | (db << 16) | (dg << 8) | dr; } }
    }
    void flush() override { cache.clear(); }
    void image(int id, const uint32_t* px, int w, int h, double x, double y, double dw, double dh, float r, float g, float b, float a, double u0, double v0, double u1, double v1) override {
        (void)id; int x0 = std::max(0, (int)floor(x)), x1 = std::min(W, (int)ceil(x + dw)), y0 = std::max(0, (int)floor(y)), y1 = std::min(H, (int)ceil(y + dh));
        for (int j = y0; j < y1; j++) { double v = v0 + (v1 - v0) * ((j + 0.5 - y) / dh); int iv = (int)(v * h); if (iv < 0 || iv >= h) continue;
            for (int i = x0; i < x1; i++) { double u = u0 + (u1 - u0) * ((i + 0.5 - x) / dw); int iu = (int)(u * w); if (iu < 0 || iu >= w) continue;
                uint32_t p = px[(size_t)iv * w + iu]; int pa = p >> 24; if (!pa) continue; uint32_t& d = fb[j * W + i]; double a2 = a * pa / 255.0;
                int sr = (int)((p & 255) * r), sg = (int)(((p >> 8) & 255) * g), sb = (int)(((p >> 16) & 255) * b); int dr = d & 255, dg = (d >> 8) & 255, db = (d >> 16) & 255;
                dr += (sr - dr) * a2; dg += (sg - dg) * a2; db += (sb - db) * a2; d = 0xFF000000u | (db << 16) | (dg << 8) | dr; } }
    }
    void savePPM(const char* path) { FILE* f = fopen(path, "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H); for (auto p : fb) { uint8_t c[3] = {(uint8_t)(p & 255), (uint8_t)((p >> 8) & 255), (uint8_t)((p >> 16) & 255)}; fwrite(c, 1, 3, f); } fclose(f); }
};
}

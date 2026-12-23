// Interface grafica + texto (independente de plataforma)
#pragma once
#include "sff.hpp"
#include "font_data.hpp"
#include <string>
#include <vector>
#include <cmath>

namespace mgn {

struct Gfx {
    virtual ~Gfx() {}
    // desenha o sprite k de 'sff' com o eixo em (x,y) da tela (pixels fisicos); sx,sy = escala; trans: 0 normal, 1 add, 2 sub; alpha 0..1
    virtual void sprite(Sff& sff, int k, double x, double y, double sx, double sy, bool flipH, int trans, double alpha) = 0;
    virtual void rect(double x, double y, double w, double h, float r, float g, float b, float a) = 0;
    // imagem RGBA propria (retratos, fonte). 'id' identifica a textura no cache; px so e lido na primeira vez. uv em 0..1
    virtual void image(int id, const uint32_t* px, int w, int h, double x, double y, double dw, double dh, float r, float g, float b, float a, double u0, double v0, double u1, double v1) = 0;
    virtual void flush() {} // descarta texturas em cache (ao trocar de personagens)
    virtual int width() = 0; virtual int height() = 0;
    // efeitos para o proximo sprite: rotacao (rad, anti-horario) em torno do eixo; multiplicador/soma de cor (palfx)
    double clipL = -1e9, clipR = 1e9, clipT = -1e9, clipB = 1e9; // recorte do sprite (barras de vida/poder, janela do retrato)
    virtual bool ready(Sff&, int) { return true; } // ja decodificado?
    virtual void prewarm(Sff&, int) {} // decodifica antes (animacoes grandes de round/KO)
    double rot = 0; float fxMul[3] = {1, 1, 1}, fxAdd[3] = {0, 0, 0};
    void fxReset() { rot = 0; for (int i = 0; i < 3; i++) { fxMul[i] = 1; fxAdd[i] = 0; } }
};

// camera com zoom (controller Zoom): repassa o desenho ampliado em torno de (fx,fy)
struct ZoomGfx : Gfx {
    Gfx& b; double z, fx, fy;
    ZoomGfx(Gfx& base, double zz, double x, double y) : b(base), z(zz), fx(x), fy(y) {}
    double X(double x) const { return fx + (x - fx) * z; } double Y(double y) const { return fy + (y - fy) * z; }
    void sync() { b.rot = rot; for (int i = 0; i < 3; i++) { b.fxMul[i] = fxMul[i]; b.fxAdd[i] = fxAdd[i]; }
        b.clipL = clipL > -1e8 ? X(clipL) : clipL; b.clipR = clipR < 1e8 ? X(clipR) : clipR; b.clipT = clipT > -1e8 ? Y(clipT) : clipT; b.clipB = clipB < 1e8 ? Y(clipB) : clipB; }
    void sprite(Sff& s, int k, double x, double y, double sx, double sy, bool flipH, int trans, double alpha) override { sync(); b.sprite(s, k, X(x), Y(y), sx * z, sy * z, flipH, trans, alpha); }
    void rect(double x, double y, double w, double h, float r, float g, float bl, float a) override { b.rect(X(x), Y(y), w * z, h * z, r, g, bl, a); }
    void image(int id, const uint32_t* px, int w, int h, double x, double y, double dw, double dh, float r, float g, float bl, float a, double u0, double v0, double u1, double v1) override { b.image(id, px, w, h, X(x), Y(y), dw * z, dh * z, r, g, bl, a, u0, v0, u1, v1); }
    bool ready(Sff& s, int k) override { return b.ready(s, k); }
    void prewarm(Sff& s, int k) override { b.prewarm(s, k); }
    int width() override { return b.width(); } int height() override { return b.height(); }
};

// "trans" de um quadro do .air (A, AS..D.., S)
static inline void airTrans(const std::string& t0, int& tr, double& al) {
    tr = 0; al = 1.0; std::string t; for (char ch : t0) t += (char)tolower((unsigned char)ch); if (t.empty()) return;
    if (t[0] == 's') { tr = 2; return; }
    if (t[0] != 'a') return;
    if (t.size() >= 2 && t[1] == 's') { int sv = 256, dv = 256; sscanf(t.c_str() + 2, "%d", &sv); size_t p = t.find('d'); if (p != std::string::npos) sscanf(t.c_str() + p + 1, "%d", &dv); al = std::min(1.0, sv / 256.0); tr = dv >= 256 ? 1 : (dv > 0 ? 1000 + dv : 0); return; /* ASxDy: soma e escurece o fundo */ }
    tr = 1; if (t.size() >= 2 && t[1] == '1') al = 0.5;
}

namespace Text {
    inline std::vector<uint32_t>& atlas() {
        static std::vector<uint32_t> a;
        if (a.empty()) {
            std::vector<unsigned char> raw((size_t)FONT_W * FONT_H); uLongf n = raw.size(); uncompress(raw.data(), &n, FONT_Z, FONT_ZLEN);
            a.resize(raw.size()); for (size_t i = 0; i < raw.size(); i++) a[i] = ((uint32_t)raw[i] << 24) | 0x00FFFFFFu;
        }
        return a;
    }
    // UTF-8 -> codigos Latin-1 (o resto vira '?')
    inline std::vector<int> decode(const std::string& s) {
        std::vector<int> r; for (size_t i = 0; i < s.size();) { unsigned char c = s[i];
            if (c < 0x80) { r.push_back(c); i++; }
            else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) { int cp = ((c & 0x1F) << 6) | (s[i + 1] & 0x3F); r.push_back(cp < 256 ? cp : '?'); i += 2; }
            else if (c >= 0x80 && c < 0xC0) { r.push_back(c == 0x91 || c == 0x92 ? '\'' : c == 0x93 || c == 0x94 ? '"' : c == 0x96 || c == 0x97 ? '-' : c == 0x85 ? '.' : c >= 0xA0 ? c : '?'); i++; } // texto Windows-1252 dos .def
            else if (c == 0xE2 && i + 2 < s.size() && (unsigned char)s[i + 1] == 0x80) { unsigned char t = s[i + 2]; r.push_back(t == 0x98 || t == 0x99 ? '\'' : t == 0x9C || t == 0x9D ? '"' : t == 0x93 || t == 0x94 ? '-' : t == 0xA6 ? '.' : '?'); i += 3; } // aspas curvas em UTF-8
            else { r.push_back(c >= 160 ? c : '?'); while (i + 1 < s.size() && ((unsigned char)s[i + 1] & 0xC0) == 0x80) i++; i++; } }
        return r;
    }
    inline double width(const std::string& s, double size) { double sc = size / 34.0, w = 0; for (int c : decode(s)) if (c >= FONT_FIRST && c <= FONT_LAST) w += FONT_ADV[c - FONT_FIRST] * sc; return w; }
    // align: 0 esquerda, 1 centro, 2 direita
    inline void draw(Gfx& g, const std::string& s, double x, double y, double size, float r, float gg, float b, float a = 1.0f, int align = 0, bool shadow = true) {
        double sc = size / 34.0; double w = width(s, size); if (align == 1) x -= w / 2; else if (align == 2) x -= w;
        auto& at = atlas();
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { double px = x + (pass == 0 ? size * 0.07 : 0), py = y + (pass == 0 ? size * 0.07 : 0);
            for (int c : decode(s)) { if (c < FONT_FIRST || c > FONT_LAST) continue; int i = c - FONT_FIRST; int cx = (i % FONT_COLS) * FONT_CW, cy = (i / FONT_COLS) * FONT_CH;
                if (c != ' ' && FONT_ADV[i] > 0) g.image(1, at.data(), FONT_W, FONT_H, px - 3 * sc, py - 2 * sc, FONT_CW * sc, FONT_CH * sc, pass == 0 ? 0 : r, pass == 0 ? 0 : gg, pass == 0 ? 0 : b, pass == 0 ? a * 0.7f : a,
                    (double)cx / FONT_W, (double)cy / FONT_H, (double)(cx + FONT_CW) / FONT_W, (double)(cy + FONT_CH) / FONT_H);
                px += FONT_ADV[i] * sc; } }
    }
}

} // namespace mgn

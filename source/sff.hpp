// Leitor SFF v2 (MUGEN/Ikemen) com decodificacao sob demanda
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <zlib.h>

namespace mgn {

struct SprNode { uint16_t g, n, w, h; int16_t x, y; uint16_t link; uint8_t fmt, depth; uint32_t ofs, size; uint16_t pal, flags; };

struct Sff {
    FILE* f = nullptr; std::string path;
    std::vector<SprNode> spr; std::vector<std::pair<int,int>> palKey; std::vector<std::vector<uint32_t>> pals; // RGBA (A=255, indice 0 transparente)
    std::vector<int> byKey; // nao usado
    struct Key { int g, n, k; }; std::vector<Key> keys; // ordenado por (g,n)
    uint32_t lofs = 0, tofs = 0; bool smooth = false;
    bool v1 = false; std::vector<uint32_t> actPal; int actPrimary = -1; int palTag = 0; // paleta externa (.act) que substitui a paleta principal

    ~Sff() { if (f) fclose(f); }
    static uint32_t u32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
    static uint16_t u16(const uint8_t* p) { return p[0] | (p[1] << 8); }

    bool open(const std::string& p) {
        path = p; f = fopen(p.c_str(), "rb"); if (!f) return false;
        uint8_t h[64]; if (fread(h, 1, 64, f) != 64) return false;
        if (memcmp(h, "ElecbyteSpr", 11) != 0) return false;
        v1 = h[15] == 1; if (v1) return openV1(u32(h + 20), u32(h + 24));
        if (h[15] != 2) return false;
        uint32_t sofs = u32(h + 36), nspr = u32(h + 40), pofs = u32(h + 44), npal = u32(h + 48); lofs = u32(h + 52); tofs = u32(h + 60);
        std::vector<uint8_t> ph(16 * npal); fseek(f, pofs, SEEK_SET); if (npal && fread(ph.data(), 1, ph.size(), f) != ph.size()) return false;
        pals.resize(npal); palKey.assign(npal, std::make_pair(-1,-1));
        for (uint32_t k = 0; k < npal; k++) {
            const uint8_t* q = ph.data() + k * 16; palKey[k] = std::make_pair((int)u16(q), (int)u16(q + 2)); int link = u16(q + 6); uint32_t ofs = u32(q + 8), size = u32(q + 12);
            if (size == 0) { if (link < (int)k) pals[k] = pals[link]; continue; }
            std::vector<uint8_t> raw(size); fseek(f, lofs + ofs, SEEK_SET); if (fread(raw.data(), 1, size, f) != size) continue;
            pals[k].assign(256, 0xFFFF00FFu); int nc = std::min<int>(256, size / 4);
            for (int c = 0; c < nc; c++) pals[k][c] = 0xFF000000u | (raw[c * 4 + 2] << 16) | (raw[c * 4 + 1] << 8) | raw[c * 4];
            pals[k][0] &= 0x00FFFFFFu;
        }
        std::vector<uint8_t> sh(28 * (size_t)nspr); fseek(f, sofs, SEEK_SET); if (nspr && fread(sh.data(), 1, sh.size(), f) != sh.size()) return false;
        spr.resize(nspr);
        for (uint32_t k = 0; k < nspr; k++) {
            const uint8_t* b = sh.data() + k * 28; SprNode& s = spr[k];
            s.g = u16(b); s.n = u16(b + 2); s.w = u16(b + 4); s.h = u16(b + 6); s.x = (int16_t)u16(b + 8); s.y = (int16_t)u16(b + 10); s.link = u16(b + 12);
            s.fmt = b[14]; s.depth = b[15]; s.ofs = u32(b + 16); s.size = u32(b + 20); s.pal = u16(b + 24); s.flags = u16(b + 26);
            s.ofs += (s.flags & 1) ? tofs : lofs;
            keys.push_back({s.g, s.n, (int)k});
        }
        std::stable_sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) { return a.g != b.g ? a.g < b.g : a.n < b.n; });
        return true;
    }
    // SFF v1 (WinMUGEN): lista encadeada de sprites PCX; a paleta fica nos ultimos 768 bytes de cada um
    static const uint8_t FMT_PCX = 100;
    bool openV1(uint32_t nimg, uint32_t off) {
        fseek(f, 0, SEEK_END); long flen = ftell(f); if (flen < 0 || nimg > 65535) return false;
        int curPal = -1; std::vector<uint8_t> blob;
        for (uint32_t k = 0; k < nimg; k++) {
            uint8_t b[32]; if (off + 32 > (uint32_t)flen || fseek(f, off, SEEK_SET) != 0 || fread(b, 1, 32, f) != 32) break;
            uint32_t next = u32(b), len = u32(b + 4), data = off + 32;
            SprNode s = SprNode(); s.x = (int16_t)u16(b + 8); s.y = (int16_t)u16(b + 10); s.g = u16(b + 12); s.n = u16(b + 14); s.link = u16(b + 16); s.fmt = FMT_PCX; s.depth = 8;
            bool same = b[18] != 0;
            if (len) {
                if (next > data && next <= (uint32_t)flen) len = next - data; // o campo de tamanho nem sempre e confiavel
                if (len > (uint32_t)flen - data) len = (uint32_t)flen - data;
                blob.resize(len); if (len < 128 || fread(blob.data(), 1, len, f) != len) len = 0;
            }
            if (len) {
                s.ofs = data; s.size = len; s.link = (uint16_t)k;
                int w = u16(&blob[8]) - u16(&blob[4]) + 1, h = u16(&blob[10]) - u16(&blob[6]) + 1;
                if (w > 0 && h > 0 && w <= 8192 && h <= 8192) { s.w = (uint16_t)w; s.h = (uint16_t)h; }
                bool own = len >= 128 + 768 && (!same || curPal < 0);
                if (own) {
                    const uint8_t* q = &blob[len - 768]; std::vector<uint32_t> pal(256);
                    for (int c = 0; c < 256; c++) pal[c] = 0xFF000000u | (q[c * 3 + 2] << 16) | (q[c * 3 + 1] << 8) | q[c * 3];
                    pal[0] &= 0x00FFFFFFu;
                    int found = -1; for (size_t i = 0; i < pals.size(); i++) if (pals[i] == pal) { found = (int)i; break; } // paletas iguais contam como uma (o .act vale para todas)
                    if (found < 0) { found = (int)pals.size(); pals.push_back(pal); palKey.push_back(std::make_pair(-1, -1)); }
                    curPal = found; s.size = len - 768; if (blob[len - 769] == 0x0C) s.size--;
                }
                s.pal = (uint16_t)(curPal < 0 ? 0 : curPal);
            }
            spr.push_back(s); keys.push_back({s.g, s.n, (int)k});
            if (next <= off) break;
            off = next;
        }
        for (size_t k = 0; k < spr.size(); k++) if (spr[k].size == 0) { const SprNode& t = spr[source((int)k)]; spr[k].w = t.w; spr[k].h = t.h; spr[k].pal = t.pal; }
        std::stable_sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) { return a.g != b.g ? a.g < b.g : a.n < b.n; });
        return !spr.empty();
    }
    // PCX de 8 bits com RLE -> indices (w*h)
    bool pcx(const SprNode& s, std::vector<uint8_t>& idx) {
        std::vector<uint8_t> d(s.size); if (s.size < 128 || fseek(f, s.ofs, SEEK_SET) != 0 || fread(d.data(), 1, d.size(), f) != d.size()) return false;
        int bpl = u16(&d[66]); if (d[3] != 8 || d[65] != 1 || bpl < s.w || bpl > 8200) return false;
        std::vector<uint8_t> raw((size_t)bpl * s.h, 0); size_t i = 128, j = 0;
        while (j < raw.size() && i < d.size()) {
            int c = d[i++], run = 1; if (d[2] == 1 && (c & 0xC0) == 0xC0) { run = c & 0x3F; if (i >= d.size()) break; c = d[i++]; }
            while (run-- > 0 && j < raw.size()) raw[j++] = (uint8_t)c;
        }
        idx.resize((size_t)s.w * s.h); for (int y = 0; y < s.h; y++) memcpy(&idx[(size_t)y * s.w], &raw[(size_t)y * bpl], s.w);
        return true;
    }
    int find(int g, int n) const {
        int lo = 0, hi = (int)keys.size() - 1;
        while (lo <= hi) { int m = (lo + hi) / 2; const Key& k = keys[m]; if (k.g == g && k.n == n) return k.k; if (k.g < g || (k.g == g && k.n < n)) lo = m + 1; else hi = m - 1; }
        return -1;
    }

    // carrega um .act (768 bytes, ordem invertida) e passa a usa-lo no lugar da paleta principal (a do sprite 0,0)
    bool loadAct(const std::string& p, int tag) {
        FILE* a = fopen(p.c_str(), "rb"); if (!a) return false; uint8_t b[768]; size_t n = fread(b, 1, 768, a); fclose(a); if (n < 768) return false;
        int k0 = find(0, 0); if (k0 < 0) k0 = find(9000, 0); if (k0 < 0) return false; actPrimary = spr[source(k0)].pal;
        actPal.assign(256, 0xFFFF00FFu); for (int i = 0; i < 256; i++) { const uint8_t* q = b + 3 * (255 - i); actPal[i] = 0xFF000000u | (q[2] << 16) | (q[1] << 8) | q[0]; }
        actPal[0] &= 0x00FFFFFFu; palTag = tag; return palOk(k0);
    }
    // paleta interna: sprite (1,slot) do proprio SFF (Ikemen ignora o .act quando o slot e interno)
    int internalPal(int slot) const { for (size_t k = 0; k < palKey.size(); k++) if (palKey[k].first == 1 && palKey[k].second == slot && !pals[k].empty()) return (int)k; return -1; }
    bool hasInternal(int slot) const { return internalPal(slot) >= 0; }
    // alguns personagens trazem paletas extras vazias (tudo preto): nesse caso volta para as cores originais do sprite
    double darkness(int k) { std::vector<uint32_t> px; int w, h; if (!decode(k, px, w, h)) return 0; size_t n = 0, d = 0; for (uint32_t c : px) if (c >> 24) { n++; if ((c & 255) < 24 && ((c >> 8) & 255) < 24 && ((c >> 16) & 255) < 24) d++; } return n ? (double)d / n : 0; }
    bool palOk(int k) {
        double now = darkness(k); if (now < 0.9) return true;
        int prim = actPrimary; actPrimary = -1; double orig = darkness(k); actPrimary = prim;
        if (orig >= 0.6) return true; // o personagem e escuro mesmo
        actPrimary = -1; actPal.clear(); palTag = 0; return false;
    }
    bool loadInternal(int slot, int tag) {
        int pi = internalPal(slot); if (pi < 0) return false; int k0 = find(0, 0); if (k0 < 0) k0 = find(9000, 0); if (k0 < 0) return false;
        actPrimary = spr[source(k0)].pal; actPal = pals[pi]; palTag = tag; return palOk(k0);
    }
    int source(int k) const { int guard = 0; while (spr[k].size == 0 && spr[k].link != k && spr[k].link < spr.size() && guard++ < 16) k = spr[k].link; return k; }

    // ---- decodificadores
    static void rle8(const uint8_t* d, size_t L, uint8_t* p, size_t n) {
        size_t i = 0, j = 0; while (j < n && i < L) { int c = d[i++]; int r = 1; if ((c & 0xC0) == 0x40) { r = c & 0x3F; c = i < L ? d[i] : 0; i++; } size_t e = std::min(n, j + r); memset(p + j, c, e - j); j = e; } }
    static void rle5(const uint8_t* d, size_t L, uint8_t* p, size_t n) {
        size_t i = 0, j = 0; while (j < n && i < L) {
            int rl = d[i]; i = std::min(i + 1, L - 1); int dl = d[i] & 0x7F; int c = 0; if (d[i] >> 7) { i = std::min(i + 1, L - 1); c = d[i]; } i = std::min(i + 1, L - 1);
            while (true) { if (j < n) p[j++] = c; rl--; if (rl < 0) { dl--; if (dl < 0) break; c = d[i] & 0x1F; rl = d[i] >> 5; i = std::min(i + 1, L - 1); } } } }
    static void lz5(const uint8_t* d, size_t L, uint8_t* p, size_t n) {
        size_t j = 0; int ct = d[0], cts = 0, rb = 0, rbc = 0; size_t i = std::min<size_t>(1, L - 1);
        while (j < n) {
            int c = d[i]; i = std::min(i + 1, L - 1);
            if (ct & (1 << cts)) {
                int r;
                if ((c & 0x3F) == 0) { c = ((c << 2) | d[i]) + 1; i = std::min(i + 1, L - 1); r = d[i] + 2; i = std::min(i + 1, L - 1); }
                else { rb |= (c & 0xC0) >> rbc; rbc += 2; r = c & 0x3F; if (rbc < 8) { c = d[i] + 1; i = std::min(i + 1, L - 1); } else { c = rb + 1; rb = 0; rbc = 0; } }
                for (int q = 0; q < r + 1; q++) if (j < n) { p[j] = (long)j - c >= 0 ? p[j - c] : 0; j++; }
            } else {
                int r; if ((c & 0xE0) == 0) { r = d[i] + 8; i = std::min(i + 1, L - 1); } else { r = c >> 5; c &= 0x1F; }
                size_t e = std::min(n, j + (size_t)r); memset(p + j, c, e - j); j = e;
            }
            if (++cts >= 8) { ct = d[i]; cts = 0; i = std::min(i + 1, L - 1); }
        }
    }
    // PNG: devolve indices (tipo 3) ou RGBA
    static bool png(const uint8_t* d, size_t L, int& w, int& h, int& ctype, std::vector<uint8_t>& out) {
        if (L < 33 || memcmp(d, "\x89PNG", 4) != 0) return false;
        size_t pos = 8; std::vector<uint8_t> idat; int depth = 8; ctype = 3; w = h = 0; std::vector<uint8_t> plte; std::vector<uint8_t> trns;
        while (pos + 8 <= L) {
            uint32_t len = (d[pos] << 24) | (d[pos + 1] << 16) | (d[pos + 2] << 8) | d[pos + 3]; const uint8_t* t = d + pos + 4; const uint8_t* b = d + pos + 8; if (pos + 12 + len > L) break;
            if (!memcmp(t, "IHDR", 4)) { w = (b[0] << 24) | (b[1] << 16) | (b[2] << 8) | b[3]; h = (b[4] << 24) | (b[5] << 16) | (b[6] << 8) | b[7]; depth = b[8]; ctype = b[9]; if (b[12]) return false; }
            else if (!memcmp(t, "PLTE", 4)) plte.assign(b, b + len); else if (!memcmp(t, "tRNS", 4)) trns.assign(b, b + len);
            else if (!memcmp(t, "IDAT", 4)) idat.insert(idat.end(), b, b + len); else if (!memcmp(t, "IEND", 4)) break;
            pos += 12 + len;
        }
        if (!w || !h || depth > 8) return false;
        int ch = ctype == 3 ? 1 : ctype == 0 ? 1 : ctype == 2 ? 3 : ctype == 4 ? 2 : 4; int bpp = std::max(1, ch * depth / 8); size_t stride = ((size_t)w * ch * depth + 7) / 8;
        std::vector<uint8_t> raw((stride + 1) * h); uLongf rl = raw.size(); if (uncompress(raw.data(), &rl, idat.data(), idat.size()) != Z_OK && rl < raw.size()) return false;
        std::vector<uint8_t> img(stride * h);
        for (int y = 0; y < h; y++) {
            int ft = raw[y * (stride + 1)]; const uint8_t* s = &raw[y * (stride + 1) + 1]; uint8_t* o = &img[y * stride]; const uint8_t* up = y ? &img[(y - 1) * stride] : nullptr;
            for (size_t x = 0; x < stride; x++) {
                int a = x >= (size_t)bpp ? o[x - bpp] : 0, b2 = up ? up[x] : 0, c = (up && x >= (size_t)bpp) ? up[x - bpp] : 0, v = s[x];
                switch (ft) { case 1: v += a; break; case 2: v += b2; break; case 3: v += (a + b2) / 2; break;
                    case 4: { int pp = a + b2 - c, pa = abs(pp - a), pb = abs(pp - b2), pc = abs(pp - c); v += (pa <= pb && pa <= pc) ? a : (pb <= pc ? b2 : c); break; } }
                o[x] = (uint8_t)v;
            }
        }
        if (ctype == 3 || ctype == 0) { // indices (ou cinza)
            out.assign((size_t)w * h, 0);
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int v; if (depth == 8) v = img[y * stride + x]; else { int per = 8 / depth; int by = img[y * stride + x / per]; int sh = 8 - depth * (x % per + 1); v = (by >> sh) & ((1 << depth) - 1); } out[(size_t)y * w + x] = v; }
        } else { // RGBA
            out.assign((size_t)w * h * 4, 255);
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const uint8_t* s = &img[y * stride + x * ch]; uint8_t* o = &out[((size_t)y * w + x) * 4];
                if (ctype == 2) { o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; } else if (ctype == 6) { o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = s[3]; } else if (ctype == 4) { o[0] = o[1] = o[2] = s[0]; o[3] = s[1]; } }
        }
        return true;
    }

    // devolve RGBA (w*h) do sprite k, usando a paleta do proprio sprite; false se nao decodificou
    int palByKey(int g, int i) const { for (size_t k = 0; k < palKey.size(); k++) if (palKey[k].first == g && palKey[k].second == i && !pals[k].empty()) return (int)k; return -1; }
    // RemapPal: troca so os sprites que usam a paleta principal (a do sprite 0,0)
    int remapped(int k, int g, int i) const { int pi = g >= 0 ? palByKey(g, i) : -1, k0 = find(0, 0); if (k0 < 0) k0 = find(9000, 0); if (pi < 0 || k0 < 0 || spr[source(k)].pal != spr[source(k0)].pal) return k; return k | ((pi + 1) << 20); }
    // troca a paleta (sg,si) por (dg,di) so nos sprites que usam (sg,si)
    int remappedPal(int k, int sg, int si, int dg, int di) const { if (sg < 0 || k < 0 || k >= (1 << 20)) return k; int a = palByKey(sg, si), b = palByKey(dg, di); if (a < 0 || b < 0 || spr[source(k)].pal != a) return k; return k | ((b + 1) << 20); }
    bool decode(int k, std::vector<uint32_t>& rgba, int& w, int& h, int palOverride = -1) {
        if (k >= (1 << 20)) { palOverride = (k >> 20) - 1; k &= 0xFFFFF; }
        const SprNode& own = spr[k]; int sk = source(k); const SprNode& s = spr[sk]; w = s.w; h = s.h; if (!w || !h || !s.size) return false;
        size_t n = (size_t)w * h; std::vector<uint8_t> idx; bool isIdx = true;
        if (s.fmt == FMT_PCX) { if (!pcx(s, idx)) return false; }
        else if (s.fmt == 0) { idx.resize(n); fseek(f, s.ofs, SEEK_SET); if (s.depth != 8 || fread(idx.data(), 1, n, f) != n) return false; }
        else if (s.fmt >= 2 && s.fmt <= 4) {
            if (s.size < 5) return false; std::vector<uint8_t> d(s.size - 4); fseek(f, s.ofs + 4, SEEK_SET); if (fread(d.data(), 1, d.size(), f) != d.size()) return false;
            idx.assign(n, 0); if (s.fmt == 2) rle8(d.data(), d.size(), idx.data(), n); else if (s.fmt == 3) rle5(d.data(), d.size(), idx.data(), n); else lz5(d.data(), d.size(), idx.data(), n);
        } else if (s.fmt >= 10 && s.fmt <= 12) {
            if (s.size < 5) return false; std::vector<uint8_t> d(s.size - 4); fseek(f, s.ofs + 4, SEEK_SET); if (fread(d.data(), 1, d.size(), f) != d.size()) return false;
            int pw, ph, ct; std::vector<uint8_t> out; if (!png(d.data(), d.size(), pw, ph, ct, out)) return false; w = pw; h = ph;
            if (ct == 3 || ct == 0) idx.swap(out); else { isIdx = false; rgba.resize((size_t)w * h); memcpy(rgba.data(), out.data(), rgba.size() * 4); }
        } else return false;
        if (isIdx) {
            int pi = palOverride >= 0 ? palOverride : own.pal; const std::vector<uint32_t>* pal = (pi >= 0 && pi < (int)pals.size() && !pals[pi].empty()) ? &pals[pi] : nullptr; if (palOverride < 0 && !actPal.empty() && own.pal == actPrimary) pal = &actPal;
            rgba.resize((size_t)w * h); for (size_t i = 0; i < rgba.size(); i++) rgba[i] = idx[i] == 0 ? 0 : (pal ? (*pal)[idx[i]] : 0xFFFF00FFu);
        }
        return true;
    }
};

} // namespace mgn

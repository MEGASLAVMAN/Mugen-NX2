// Barra de luta do MUGEN: le o fight.def / fight.sff / fontes .fnt do proprio pacote (espaco 320x240)
#pragma once
#include "gfxbase.hpp"
#include "data.hpp"
#include <map>
#include <cstdio>

namespace mgn {

// fonte FNT v1 (ElecbyteFnt): um PCX com os glifos + texto com o mapa de caracteres
struct MFont {
    bool ok = false; int w = 0, h = 0, sw = 8, sh = 8, spx = 0, offx = 0, offy = 0, colors = 16; bool fixed = true;
    std::vector<uint8_t> idx; uint8_t pal[768]; Sff sff; bool v2 = false; /* v2 (.def + .sff) do Ikemen */ std::map<int, std::pair<int, int>> ch; std::map<int, std::vector<uint32_t>> banks;
    bool load(const std::string& path) {
        if (path.size() > 4 && lower(path.substr(path.size() - 4)) == ".def") return loadDef(path);
        std::string d; if (!readFile(path, d) || d.size() < 1000 || d.compare(0, 11, "ElecbyteFnt")) return false;
        auto u32 = [&](size_t o) { return (uint32_t)(uint8_t)d[o] | ((uint32_t)(uint8_t)d[o + 1] << 8) | ((uint32_t)(uint8_t)d[o + 2] << 16) | ((uint32_t)(uint8_t)d[o + 3] << 24); };
        size_t po = u32(16), pl = u32(20), to = u32(24), tl = u32(28); if (po + pl > d.size() || to > d.size() || pl < 897) return false;
        const uint8_t* p = (const uint8_t*)d.data() + po; auto u16 = [&](int o) { return p[o] | (p[o + 1] << 8); };
        w = u16(8) - u16(4) + 1; h = u16(10) - u16(6) + 1; int bpl = u16(66); if (w <= 0 || h <= 0 || w > 8192 || h > 512 || bpl < w) return false;
        idx.assign((size_t)w * h, 0); size_t i = 128;
        for (int y = 0; y < h; y++) for (int x = 0; x < bpl && i < pl;) { int c = p[i++], n = 1; if ((c & 0xC0) == 0xC0 && i < pl) { n = c & 0x3F; c = p[i++]; } while (n-- > 0 && x < bpl) { if (x < w) idx[(size_t)y * w + x] = c; x++; } }
        memcpy(pal, p + pl - 768, 768);
        std::string t = d.substr(to, std::min(tl, d.size() - to)); std::istringstream in(t); std::string line; int sec = 0, pos = 0;
        while (std::getline(in, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back(); if (line.empty() || line[0] == ';') continue;
            std::string low = lower(line); if (low == "[def]") { sec = 1; continue; } if (low == "[map]") { sec = 2; continue; }
            if (sec == 1) { size_t e = line.find('='); if (e == std::string::npos) continue; std::string k = lower(line.substr(0, e)), v = line.substr(e + 1); while (!k.empty() && k.back() == ' ') k.pop_back(); int a = atoi(v.c_str()), b = 0; size_t c = v.find(','); if (c != std::string::npos) b = atoi(v.c_str() + c + 1);
                if (k == "size") { sw = a; sh = b; } else if (k == "spacing") spx = a; else if (k == "offset") { offx = a; offy = b; } else if (k == "colors") colors = a; else if (k == "type") fixed = lower(v).find("fix") != std::string::npos; }
            else if (sec == 2) { std::istringstream ls(line); std::string c; ls >> c; if (c.empty()) continue; int code = c.size() > 1 && c.compare(0, 2, "0x") == 0 ? (int)strtol(c.c_str(), nullptr, 16) : (uint8_t)c[0]; int sx, wd; if (ls >> sx >> wd) ch[code] = {sx, wd}; else ch[code] = {pos * sw, sw}; pos++; }
        }
        ok = !ch.empty(); return ok;
    }
    bool loadDef(const std::string& path) {
        std::string t; if (!readFile(path, t)) return false; std::istringstream in(t); std::string line, file;
        while (std::getline(in, line)) { size_t c = line.find(';'); if (c != std::string::npos) line.resize(c); size_t e = line.find('='); if (e == std::string::npos) continue; std::string k = lower(line.substr(0, e)), v = line.substr(e + 1); while (!k.empty() && (k.back() == ' ' || k.back() == '\t')) k.pop_back(); size_t a = k.find_first_not_of(" \t"); if (a != std::string::npos) k = k.substr(a);
            while (!v.empty() && (v.back() == '\r' || v.back() == ' ' || v.back() == '\t')) v.pop_back(); size_t b = v.find_first_not_of(" \t"); v = b == std::string::npos ? "" : v.substr(b); int n = atoi(v.c_str()), m = 0; size_t cm = v.find(','); if (cm != std::string::npos) m = atoi(v.c_str() + cm + 1);
            if (k == "size") { sw = n; sh = m; } else if (k == "spacing") spx = n; else if (k == "offset") { offx = n; offy = m; } else if (k == "file") file = v; }
        size_t sl = path.find_last_of('/'); v2 = !file.empty() && sff.open(path.substr(0, sl + 1) + file); ok = v2; return ok;
    }
    int glyph(int c) const { int k = sff.find(0, c); if (k < 0) k = sff.find(0, toupper(c)); return k; }
    const std::vector<uint32_t>& atlas(int bank) {
        auto& a = banks[bank]; if (!a.empty()) return a; a.resize(idx.size()); int nc = colors > 0 && colors <= 256 ? colors : 256;
        for (size_t i = 0; i < idx.size(); i++) { int c = idx[i]; if (c && c >= 256 - nc && c - bank * nc > 0) c -= bank * nc; a[i] = idx[i] == 0 ? 0 : (0xFF000000u | ((uint32_t)pal[c * 3 + 2] << 16) | ((uint32_t)pal[c * 3 + 1] << 8) | pal[c * 3]); }
        return a;
    }
    double width(const std::string& s) const { double t = 0; for (unsigned char c : s) { if (v2) { int k = c == ' ' ? -1 : glyph(c); t += (k < 0 ? sw : sff.spr[sff.source(k)].w) + spx; continue; } auto it = ch.find(c); if (it == ch.end()) it = ch.find(toupper(c)); t += (it == ch.end() ? sw : it->second.second) + spx; } return t > 0 ? t - spx : 0; }
};

struct LbState { int life[2], lifemax[2], power[2], powermax[2]; std::string name[2]; Sff* face[2]; int lcw[2] = {320, 320}; };

struct Lifebar {
    bool ok = false; std::string dir, base; Sff sff; AirMap air; MFont font[10]; double LW = 320, LH = 240; // localcoord do fight.def
    std::map<std::string, std::map<std::string, std::string>> sec;
    double mid[2] = {1, 1}; int hold[2] = {0, 0}, lastLife[2] = {0, 0};

    // "data/Lifebar/fight.sff" (a partir da raiz do jogo) ou nome relativo a pasta da barra
    std::string path(const std::string& v) const { std::string p = v; for (auto& c : p) if (c == '\\') c = '/'; return lower(p.substr(0, 5)) == "data/" ? base + p : dir + p; }
    bool load(const std::string& dataDir) {
        if (base + "data/" == dataDir) return ok; base = dataDir.substr(0, dataDir.size() >= 5 ? dataDir.size() - 5 : 0); ok = false;
        std::string t; dir.clear(); // a barra que o system.def usa fica em data/Lifebar; sem ela, data/fight.def
        for (const char* sub : {"Lifebar/", "lifebar/", ""}) if (readFile(dataDir + sub + "fight.def", t)) { dir = dataDir + sub; break; }
        if (dir.empty()) return false;
        std::istringstream in(t); std::string line, cur, actions; bool inAct = false;
        while (std::getline(in, line)) {
            size_t c = line.find(';'); if (c != std::string::npos) line.resize(c); while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back(); size_t b = line.find_first_not_of(" \t"); if (b == std::string::npos) continue; line = line.substr(b);
            if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) line = line.substr(3);
            if (line[0] == '[') { std::string n = lower(line); inAct = n.compare(0, 7, "[begin ") == 0; cur = n.substr(1, n.find(']') == std::string::npos ? std::string::npos : n.find(']') - 1); if (inAct) actions += line + "\n"; continue; }
            if (inAct) { actions += line + "\n"; continue; }
            size_t e = line.find('='); if (e == std::string::npos) continue; std::string k = lower(line.substr(0, e)), v = line.substr(e + 1); while (!k.empty() && (k.back() == ' ' || k.back() == '\t')) k.pop_back(); size_t vb = v.find_first_not_of(" \t"); v = vb == std::string::npos ? "" : v.substr(vb); if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2); if (!sec[cur].count(k)) sec[cur][k] = v;
        }
        air = parseAir(actions);
        if (has("info", "localcoord")) { LW = num("info", "localcoord", 0, 320); LH = num("info", "localcoord", 1, 240); }
        if (!sff.open(path(str("files", "sff", "fight.sff")))) return false;
        for (int i = 1; i <= 9; i++) { std::string n = str("files", "font" + std::to_string(i)); if (n.empty()) continue; if (!font[i].load(path(n))) font[i].load(dataDir + "../font/" + n); }
        ok = true; return true;
    }
    // arquivo citado em [Files] (voz do narrador, common.snd, fightfx)
    std::string file(const std::string& key, const std::string& d) const { auto it = sec.find("files"); if (it != sec.end()) { auto j = it->second.find(key); if (j != it->second.end()) return path(j->second); } return dir + d; }
    bool has(const char* s, const std::string& k) const { auto it = sec.find(s); return it != sec.end() && it->second.count(k); }
    std::string str(const char* s, const std::string& k, const std::string& d = "") const { auto it = sec.find(s); if (it == sec.end()) return d; auto j = it->second.find(k); return j == it->second.end() ? d : j->second; }
    double num(const char* s, const std::string& k, int i = 0, double d = 0) const { std::string v = str(s, k); size_t p = 0; for (int q = 0; q < i; q++) { p = v.find(',', p); if (p == std::string::npos) return d; p++; } if (v.empty()) return d; const char* c = v.c_str() + p; char* e; double r = strtod(c, &e); return e == c ? d : r; }

    void reset() { mid[0] = mid[1] = 1; hold[0] = hold[1] = 0; lastLife[0] = lastLife[1] = 1 << 30; }
    // faixa vermelha: segura um instante depois do golpe e depois escorre ate a vida atual
    void tick(const LbState& s, const bool beingHit[2]) {
        for (int i = 0; i < 2; i++) { double f = s.lifemax[i] > 0 ? (double)s.life[i] / s.lifemax[i] : 0; if (s.life[i] < lastLife[i] && lastLife[i] < (1 << 30)) hold[i] = 20; lastLife[i] = s.life[i];
            if (f >= mid[i]) { mid[i] = f; continue; } if (beingHit[i] && s.life[i] > 0) continue; if (hold[i] > 0) { hold[i]--; continue; } mid[i] = std::max(f, mid[i] - std::max(0.004, (mid[i] - f) / 12)); }
    }

    // ---------- desenho: (X,Y) = pixels da tela de um ponto do espaco 320x240
    double S = 1, ox = 0;
    double X(double x) const { return ox + x * S; }
    double Y(double y) const { return y * S; }
    void begin(Gfx& g) { S = g.height() / LH; ox = g.width() / 2.0 - LW / 2 * S; }
    void spr(Gfx& g, Sff& s, int gp, int n, double x, double y, int face = 1, int trans = 0, double alpha = 1, double sc = 1, int vface = 1) {
        int k = s.find(gp, n); if (k < 0) return; g.sprite(s, k, X(x), Y(y), S * sc, S * sc * vface, face < 0, trans, alpha);
    }
    // elemento "<pre>.spr" ou "<pre>.anim" com facing/offset/scale
    bool elem(Gfx& g, const char* s, const std::string& pre, double x, double y, int time = 0, bool once = false) {
        int face = (int)num(s, pre + ".facing", 0, 1); x += num(s, pre + ".offset", 0, 0); y += num(s, pre + ".offset", 1, 0); double sc = num(s, pre + ".scale", 0, 1);
        if (has(s, pre + ".spr")) { spr(g, sff, (int)num(s, pre + ".spr", 0), (int)num(s, pre + ".spr", 1), x, y, face, 0, 1, sc); return true; }
        if (has(s, pre + ".anim")) return anim(g, (int)num(s, pre + ".anim"), x, y, time, once, face, sc);
        return false;
    }
    bool anim(Gfx& g, int no, double x, double y, int time, bool once, int face = 1, double sc = 1) {
        auto it = air.find(no); if (it == air.end() || it->second.f.empty()) return false; const Anim& a = it->second; int total = 0; for (auto& f : a.f) total += f.time > 0 ? f.time : 0;
        if (once && total > 0 && time >= total) return false; int t = total > 0 ? time % total : 0; const AFrame* fr = &a.f.back(); for (auto& f : a.f) { if (f.time < 0 || t < f.time) { fr = &f; break; } t -= f.time; }
        if (fr->g < 0) return true; int tr; double al; airTrans(fr->trans, tr, al); spr(g, sff, fr->g, fr->n, x + fr->x * face, y + fr->y, face * (fr->flipH ? -1 : 1), tr, al, sc); return true;
    }
    // barra recortada: range.x = inicio,fim em relacao ao pos
    void bar(Gfx& g, const char* s, const std::string& pre, const std::string& part, double px, double py, double frac) {
        if (frac <= 0) return; double r0 = num(s, pre + ".range.x", 0), r1 = num(s, pre + ".range.x", 1); double end = r0 + (r1 - r0) * std::min(1.0, frac);
        double a = std::min(r0, end), b = std::max(r0, end) + 1; g.clipL = X(px + a); g.clipR = X(px + b); elem(g, s, pre + "." + part, px, py); g.clipL = -1e9; g.clipR = 1e9;
    }
    // align do MUGEN: 1 = esquerda, 0 = centro, -1 = direita; y = base do texto
    void text(Gfx& g, int fn, int bank, int align, const std::string& s, double x, double y, double sc = 1) {
        if (fn < 1 || fn > 9 || !font[fn].ok) return; MFont& f = font[fn]; double wd = f.width(s) * sc; if (align == 0) x -= wd / 2; else if (align < 0) x -= wd;
        x += f.offx; y += f.offy - (f.sh - 1) * sc;
        if (f.v2) { for (unsigned char c : s) { int k = c == ' ' ? -1 : f.glyph(c); if (k < 0) { x += (f.sw + f.spx) * sc; continue; } const SprNode& n = f.sff.spr[f.sff.source(k)];
                int q = bank > 0 && bank < (int)f.sff.pals.size() && !f.sff.pals[bank].empty() ? (k | ((bank + 1) << 20)) : k; g.sprite(f.sff, q, X(x), Y(y), S * sc, S * sc, false, 0, 1.0); x += (n.w + f.spx) * sc; }
            return; }
        const uint32_t* px = f.atlas(bank).data();
        for (unsigned char c : s) { auto it = f.ch.find(c); if (it == f.ch.end()) it = f.ch.find(toupper(c)); if (it == f.ch.end()) { x += (f.sw + f.spx) * sc; continue; }
            g.image(9000 + fn * 16 + bank, px, f.w, f.h, X(x), Y(y), it->second.second * sc * S, f.h * sc * S, 1, 1, 1, 1, (double)it->second.first / f.w, 0, (double)(it->second.first + it->second.second) / f.w, 1);
            x += (it->second.second + f.spx) * sc; }
    }
    void textDef(Gfx& g, const char* s, const std::string& pre, const std::string& txt, double x, double y) { text(g, (int)num(s, pre + ".font", 0, 1), (int)num(s, pre + ".font", 1), (int)num(s, pre + ".font", 2), txt, x, y); }

    void draw(Gfx& g, const LbState& st) {
        begin(g);
        for (int i = 0; i < 2; i++) { std::string p = i ? "p2" : "p1";
            double lf = st.lifemax[i] > 0 ? std::max(0.0, (double)st.life[i] / st.lifemax[i]) : 0;
            double x = num("lifebar", p + ".pos", 0), y = num("lifebar", p + ".pos", 1);
            elem(g, "lifebar", p + ".bg0", x, y); elem(g, "lifebar", p + ".bg1", x, y); bar(g, "lifebar", p, "mid", x, y, mid[i]); bar(g, "lifebar", p, lf <= 0.25 && has("lifebar", p + ".front25.spr") ? "front25" : "front", x, y, lf); elem(g, "lifebar", p + ".top", x, y);
            double px = num("powerbar", p + ".pos", 0), py = num("powerbar", p + ".pos", 1);
            int lv = st.power[i] / 1000; double pf = st.power[i] >= st.powermax[i] ? 1.0 : (st.power[i] % 1000) / 1000.0;
            elem(g, "powerbar", p + ".bg0", px, py); elem(g, "powerbar", p + ".bg1", px, py); bar(g, "powerbar", p, "front", px, py, pf);
            textDef(g, "powerbar", p + ".counter", std::to_string(lv), px + num("powerbar", p + ".counter.offset", 0), py + num("powerbar", p + ".counter.offset", 1));
            double fx = num("face", p + ".pos", 0), fy = num("face", p + ".pos", 1);
            elem(g, "face", p + ".bg", fx, fy);
            if (st.face[i]) { Sff& fs = *st.face[i]; int fg = (int)num("face", p + ".face.spr", 0, 9000), fn = (int)num("face", p + ".face.spr", 1, 0); if (fs.find(fg, fn) < 0) fn = 0;
                if (has("face", p + ".face.window")) { double a = num("face", p + ".face.window", 0), b = num("face", p + ".face.window", 1), c = num("face", p + ".face.window", 2), d = num("face", p + ".face.window", 3); g.clipL = X(std::min(a, c)); g.clipR = X(std::max(a, c)); g.clipT = Y(std::min(b, d)); g.clipB = Y(std::max(b, d)); }
                spr(g, fs, fg, fn, fx + num("face", p + ".face.offset", 0), fy + num("face", p + ".face.offset", 1), (int)num("face", p + ".face.facing", 0, 1), 0, 1, num("face", p + ".face.scale", 0, 1) * LW / st.lcw[i]); // o retrato e escalado pelo localcoord, como no Ikemen
                g.clipL = g.clipT = -1e9; g.clipR = g.clipB = 1e9; }
            elem(g, "name", p + ".bg", num("name", p + ".pos", 0), num("name", p + ".pos", 1));
            textDef(g, "name", p + ".name", st.name[i], num("name", p + ".pos", 0), num("name", p + ".pos", 1));
        }
    }
    // numero do tempo ("o" = infinito na fonte do MUGEN)
    void drawTime(Gfx& g, int secs) { double x = num("time", "pos", 0, 160), y = num("time", "pos", 1, 23); elem(g, "time", "bg", x, y); textDef(g, "time", "counter", secs < 0 ? std::string("o") : std::to_string(secs), x + num("time", "counter.offset", 0), y + num("time", "counter.offset", 1)); }
    // marcas de round: tipos 0 normal,1 especial,2 hyper,3 arremesso,4 no bloqueio,5 tempo; +16 = perfeito
    void drawWins(Gfx& g, int side, const std::vector<int>& icons) {
        std::string p = side ? "p2" : "p1"; double x = num("winicon", p + ".pos", 0), y = num("winicon", p + ".pos", 1), dx = num("winicon", p + ".iconoffset", 0, side ? 8 : -8), dy = num("winicon", p + ".iconoffset", 1, 0);
        static const char* kind[] = {"n", "s", "h", "throw", "c", "t"};
        for (size_t i = 0; i < icons.size(); i++) { elem(g, "winicon", p + "." + kind[std::min(5, icons[i] & 15)], x + dx * i, y + dy * i); if (icons[i] & 16) elem(g, "winicon", p + ".perfect", x + dx * i, y + dy * i); }
    }
    void drawCombo(Gfx& g, int side, int hits, int age) { // age = ticks desde o ultimo golpe
        std::string p = side ? "team2" : "team1"; int show = (int)num("combo", p + ".displaytime", 0, 90); if (hits < 2 || age > show + 20) return;
        double x = num("combo", p + ".pos", 0), y = num("combo", p + ".pos", 1), from = num("combo", p + ".start.x", 0, x), sp = num("combo", p + ".showspeed", 0, 8);
        if (age > show) { double k = (age - show) / 20.0; x += (from - x) * k; }
        (void)sp; std::string n = std::to_string(hits), t = str("combo", p + ".text.text", "Rush!");
        int fn = (int)num("combo", p + ".counter.font", 0, 2), tf = (int)num("combo", p + ".text.font", 0, 1); if (fn < 1 || fn > 9 || tf < 1 || tf > 9) return;
        double shake = age < num("combo", p + ".counter.time", 0, 7) ? 1.0 + (7 - age) * num("combo", p + ".counter.mult", 0, 0.05) : 1.0;
        double nw = font[fn].width(n), tw = font[tf].width(t), gap = num("combo", p + ".text.offset", 0, 3);
        double left = side ? x - (nw + gap + tw) : x;
        text(g, fn, (int)num("combo", p + ".counter.font", 1), 1, n, left, y + (shake - 1) * 6, shake);
        text(g, tf, (int)num("combo", p + ".text.font", 1), 1, t, left + nw + gap, y);
    }
    // anuncios centrais do [Round]: "round", "fight", "ko", "dko", "to", "win", "draw"
    // anuncios centrais do [Round]: "round", "fight", "ko", "dko", "to", "win", "draw"; para "round", n = numero do round (0 = final)
    void announceRound(Gfx& g, const std::string& what, int time, const std::string& arg = "", int n = 1) {
        begin(g); std::string p = what;
        if (what == "round") { std::string an = n == 0 ? std::string("round.final") : "round" + std::to_string(n); p = has("round", an + ".anim") ? an : "round.default"; }
        double x = num("round", p + ".offset", 0, num("round", "round.default.offset", 0, LW / 2)) + num("round", "pos", 0), y = num("round", p + ".offset", 1, num("round", "round.default.offset", 1, LH * 0.4)) + num("round", "pos", 1);
        if (has("round", p + ".anim")) { anim(g, (int)num("round", p + ".anim"), x, y, time, true); return; }
        std::string t = str("round", p + ".text", what == "draw" ? "Draw Game" : ""); size_t q = t.find("%i"); if (q == std::string::npos) q = t.find("%s"); if (q != std::string::npos) t.replace(q, 2, arg);
        double sc = 1; int fn = (int)num("round", p + ".font", 0, 1);
        if ((what == "win" || what == "draw") && fn >= 1 && fn <= 9 && font[fn].ok) { sc = 0.5; double wd = font[fn].width(t); if (wd * sc > LW * 0.7) sc = LW * 0.7 / wd; } // pedido: aviso de vitoria menor
        text(g, fn, (int)num("round", p + ".font", 1), (int)num("round", p + ".font", 2), t, x, y, sc);
    }
    int animLen(int no) const { auto it = air.find(no); int t = 0; if (it != air.end()) for (auto& f : it->second.f) if (f.time > 0) t += f.time; return t; }
    // decodifica antes os quadros grandes de um anuncio para nao engasgar
    void prewarm(Gfx& g, const std::string& animKey) { if (!has("round", animKey)) return; auto it = air.find((int)num("round", animKey)); if (it == air.end()) return; for (auto& f : it->second.f) { int k = sff.find(f.g, f.n); if (k >= 0) g.prewarm(sff, k); } }
};

} // namespace mgn

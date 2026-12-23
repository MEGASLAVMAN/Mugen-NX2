// Tela de selecao do MUGEN (system.def [Select Info] e [SelectBG*], data/select.def): grade, cursores, retratos, nomes e cenario.
#pragma once
#include "vsscreen.hpp"
#include <map>

namespace mgn {

struct SelScreen {
    struct Cur { int anim = -1, g = -1, n = 0, col = 0, row = 0; };
    VsScreen sp; // fundos, sprites do sistema e posicao dos retratos grandes e nomes
    bool ok = false; int rows = 2, cols = 5; double px = 0, py = 0, cw = 27, ch = 27, gap = 1, ox0 = 0, oy0 = 0, psx = 1, psy = 1, tx = 0, ty = 0, stx = 0, sty = 0;
    int bgG = -1, bgN = 0, rndG = -1, rndN = 0; Cur cur[2], done[2]; int titleAlign = 1; float titleCol[3] = {1, 1, 1}, stageCol[3] = {1, 1, 1}, stageDone[3] = {1, 0.9f, 0.3f}; bool showTitle = false;
    std::vector<int> cells; // >= 0 personagem, -1 aleatorio, -2 vazio
    struct Face { std::unique_ptr<Sff> sff; int lcw = 320; int used = 0; }; std::map<int, Face> faces; int clock = 0;

    static void color(const std::vector<double>& n, float* c) { if (n.size() > 5) for (int i = 0; i < 3; i++) c[i] = (float)(n[3 + i] / 255.0); }
    bool load(const std::string& dataDir) {
        ok = false; std::string txt; if (!sp.load(dataDir, "", "", false, true) || !readFile(findFileCI(dataDir, "system.def"), txt)) return false;
        for (auto& s : parseIni(txt)) if (s.name == "select info") for (auto& kv : s.kv) { const std::string& k = kv.first; std::string v = Story::unquote(kv.second); auto n = Story::nums(v); const size_t c = n.size(); if (!c) continue;
            if (k == "rows") rows = std::max(1, (int)n[0]); else if (k == "columns") cols = std::max(1, (int)n[0]); else if (k == "pos" && c > 1) { px = n[0]; py = n[1]; }
            else if (k == "cell.size" && c > 1) { cw = n[0]; ch = n[1]; } else if (k == "cell.spacing") gap = n[0];
            else if (k == "cell.bg.spr" && c > 1) { bgG = (int)n[0]; bgN = (int)n[1]; } else if (k == "cell.random.spr" && c > 1) { rndG = (int)n[0]; rndN = (int)n[1]; }
            else if (k == "portrait.offset" && c > 1) { ox0 = n[0]; oy0 = n[1]; } else if (k == "portrait.scale" && c > 1) { psx = n[0]; psy = n[1]; }
            else if (k == "title.offset" && c > 1) { tx = n[0]; ty = n[1]; } else if (k == "title.font") { showTitle = n[0] >= 0; titleAlign = VsScreen::fontAlign(n); color(n, titleCol); }
            else if (k == "stage.pos" && c > 1) { stx = n[0]; sty = n[1]; } else if (k == "stage.active.font") color(n, stageCol); else if (k == "stage.done.font") color(n, stageDone);
            else if (k.size() > 10 && (k.rfind("p1.cursor.", 0) == 0 || k.rfind("p2.cursor.", 0) == 0)) { int p = k[1] - '1'; std::string f = k.substr(10);
                if (f == "active.anim") cur[p].anim = (int)n[0]; else if (f == "active.spr" && c > 1) { cur[p].g = (int)n[0]; cur[p].n = (int)n[1]; }
                else if (f == "done.anim") done[p].anim = (int)n[0]; else if (f == "done.spr" && c > 1) { done[p].g = (int)n[0]; done[p].n = (int)n[1]; }
                else if (f == "startcell" && c > 1) { cur[p].row = (int)n[0]; cur[p].col = (int)n[1]; } } }
        return ok = true;
    }
    // ordem do select.def; quem nao estiver listado entra no fim
    void layout(const SelectDef& def, const std::vector<std::string>& keys) {
        cells.clear(); std::vector<bool> used(keys.size(), false);
        for (auto& e : def.chars) { if (e.key == "randomselect") { cells.push_back(-1); continue; } if (e.key == "empty" || e.key.empty()) { cells.push_back(-2); continue; }
            for (size_t i = 0; i < keys.size(); i++) if (!used[i] && keys[i] == e.key) { cells.push_back((int)i); used[i] = true; break; } }
        for (size_t i = 0; i < keys.size(); i++) if (!used[i]) cells.push_back((int)i);
        if (def.chars.empty()) cells.push_back(-1);
    }
    bool selectable(int c) const { return c >= 0 && c < (int)cells.size() && cells[c] != -2; }
    int start(int p) const { int c = cur[p].row * cols + cur[p].col; if (selectable(c)) return c; for (int i = 0; i < (int)cells.size(); i++) if (selectable(i)) return i; return 0; }
    void move(int& c, int dx, int dy) const {
        const int total = ((int)cells.size() + cols - 1) / cols, n = std::max(1, total);
        for (int step = 0; step < cols * n; step++) { int x = c % cols, y = c / cols; x = (x + dx + cols) % cols; y = (y + dy + n) % n; c = y * cols + x; if (selectable(c)) return; if (!dx && !dy) break; }
        for (int i = (int)cells.size() - 1; i >= 0; i--) if (selectable(i)) { c = i; return; } // linha incompleta
    }
    // retrato grande (9000,1); devolve true se descartou um SFF (o cache de texturas precisa ser limpo)
    bool need(int idx, const std::string& def) {
        clock++; auto it = faces.find(idx); if (it != faces.end()) { it->second.used = clock; return false; }
        bool dropped = false; if (faces.size() >= 8) { auto old = faces.begin(); for (auto i = faces.begin(); i != faces.end(); ++i) if (i->second.used < old->second.used) old = i; faces.erase(old); dropped = true; }
        Face& f = faces[idx]; f.used = clock; std::string d, dir = def.substr(0, def.find_last_of('/') + 1), spr;
        if (readFile(def, d)) for (auto& s : parseIni(d)) { if (s.name == "info") for (auto& kv : s.kv) if (kv.first == "localcoord") f.lcw = std::max(1, atoi(kv.second.c_str())); if (s.name == "files") for (auto& kv : s.kv) if (kv.first == "sprite") spr = Story::unquote(kv.second); }
        std::string p = findFileCI(dir, spr); f.sff.reset(new Sff()); if (p.empty() || !f.sff->open(p)) f.sff.reset(); return dropped;
    }
    void sysSprite(Gfx& g, int gr, int nu, double x, double y, int trans = 0, double al = 1.0) { int k = sp.sys->find(gr, nu); if (k >= 0) g.sprite(*sp.sys, k, x, y, g.height() / (double)sp.lh, g.height() / (double)sp.lh, false, trans, al); }
    void cursor(Gfx& g, const Cur& c, int t, double x, double y) {
        int gr = c.g, nu = c.n, tr = 0; double al = 1.0, fx = 0, fy = 0;
        auto it = c.anim >= 0 ? sp.air.find(c.anim) : sp.air.end();
        if (it != sp.air.end() && !it->second.f.empty()) { const auto& fr = it->second.f; int len = 0; for (auto& a : fr) len += std::max(0, a.time); int left = len > 0 ? t % len : 0; size_t i = 0; while (i + 1 < fr.size() && fr[i].time >= 0 && left >= fr[i].time) { left -= fr[i].time; i++; } gr = fr[i].g; nu = fr[i].n; fx = fr[i].x; fy = fr[i].y; if (!fr[i].trans.empty()) airTrans(fr[i].trans, tr, al); }
        const double s = g.height() / (double)sp.lh; if (gr >= 0) sysSprite(g, gr, nu, x + fx * s, y + fy * s, tr, al);
    }
    bool cellPos(const Gfx&, int c, int top, double& x, double& y) const { int r = c / cols - top; if (r < 0 || r >= rows) return false; x = px + (c % cols) * (cw + gap); y = py + r * (ch + gap); return true; }
};

} // namespace mgn

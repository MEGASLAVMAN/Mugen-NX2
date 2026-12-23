// Tela VS do MUGEN (system.def [VS Screen] e [VersusBG*]) e a ordem do select.def. Tudo editavel nos arquivos do pacote, como no PC.
#pragma once
#include "storyboard.hpp"
#include <memory>

namespace mgn {

struct SelectEntry { std::string key, stage, music; };
struct SelectDef { std::vector<SelectEntry> chars; std::vector<std::string> stages; };

// chave de um personagem do select.def: a pasta (ou o nome do .def sem extensao)
inline std::string selectKey(std::string s) {
    for (auto& c : s) if (c == '\\') c = '/'; s = lower(trim(s)); if (s.rfind("chars/", 0) == 0) s = s.substr(6);
    size_t p = s.find('/'); if (p != std::string::npos) s = s.substr(0, p); else if (s.size() > 4 && s.substr(s.size() - 4) == ".def") s = s.substr(0, s.size() - 4); return s;
}
inline SelectDef parseSelectDef(const std::string& txt) {
    SelectDef d; std::istringstream is(txt); std::string line; int sec = 0;
    while (std::getline(is, line)) {
        size_t cut = line.find(';'); if (cut != std::string::npos) line.erase(cut); line = trim(line); if (line.empty()) continue;
        if (line[0] == '[') { std::string n = lower(line); sec = n.rfind("[characters", 0) == 0 ? 1 : n.rfind("[extrastages", 0) == 0 ? 2 : 0; continue; }
        std::vector<std::string> f; std::stringstream ss(line); std::string t; while (std::getline(ss, t, ',')) f.push_back(trim(t)); if (f.empty()) continue;
        if (sec == 2) { std::string p = f[0]; for (auto& c : p) if (c == '\\') c = '/'; d.stages.push_back(lower(p.substr(p.find_last_of('/') + 1))); }
        else if (sec == 1) { SelectEntry e; e.key = selectKey(f[0]); if (e.key.empty() || e.key == "randomselect" || e.key == "empty") continue;
            for (size_t i = 1; i < f.size(); i++) { size_t q = f[i].find('='); std::string v = f[i]; for (auto& c : v) if (c == '\\') c = '/';
                if (q == std::string::npos) { if (i == 1 && lower(v) != "random") e.stage = lower(v.substr(v.find_last_of('/') + 1)); }
                else if (lower(trim(v.substr(0, q))) == "music") e.music = trim(v.substr(q + 1)); }
            d.chars.push_back(e); }
    }
    return d;
}

struct VsScreen {
    struct El { bool anim = false, front = false, mask = true; int g = 0, n = 0, action = 0, tx = 0, ty = 0; double x = 0, y = 0, vx = 0, vy = 0, alpha = 1; int trans = 0; };
    struct Side { std::unique_ptr<Sff> sff; int g = 9000, n = 1, lcw = 320, facing = 1; double ox = 0, oy = 0, sx = 1, sy = 1, wx1 = 0, wy1 = 0, wx2 = 0, wy2 = 0, nx = 0, ny = 0; bool window = false, showName = false; int align = 1; std::string name; } side[2];
    std::unique_ptr<Sff> sys; std::vector<El> bg; AirMap air; int lw = 320, lh = 240, time = 0, fin = 0, fout = 0; double mx = 0, my = 0; bool showMatch = false; int matchAlign = 0; std::string matchText, music; bool musicLoop = false;
    bool victory = false; std::string quote; double qx = 0, qy = 0, qr = 0; bool showQuote = false; float clear[3] = {0, 0, 0};
    // font = numero, banco, alinhamento (MUGEN: 1 esquerda, 0 centro, -1 direita) -> alinhamento do Text
    static int fontAlign(const std::vector<double>& n) { double a = n.size() > 2 ? n[2] : 0; return a > 0 ? 0 : a < 0 ? 2 : 1; }
    bool active() const { return time > 0 && sys; }

    // def1/def2 = .def dos personagens; false se o pacote nao define a tela VS
    bool load(const std::string& dataDir, const std::string& def1, const std::string& def2, bool win = false, bool sel = false) {
        std::string txt; *this = VsScreen(); victory = win; /* zera tudo: os offsets somavam a cada luta e o retrato ia saindo do lugar */ bool on = !win; const std::string screen = sel ? "select info" : win ? "victory screen" : "vs screen", bgp = sel ? "selectbg " : win ? "victorybg " : "versusbg "; if (!readFile(findFileCI(dataDir, "system.def"), txt)) return false;
        auto secs = parseIni(txt); air = parseAir(txt); std::string spr, vsm; int t = 0;
        auto num = [](const std::string& v) { return Story::nums(v); };
        for (auto& s : secs) {
            if (s.name == "info") for (auto& kv : s.kv) { if (kv.first == "localcoord") { auto v = num(kv.second); if (v.size() > 1 && v[0] > 0 && v[1] > 0) { lw = (int)v[0]; lh = (int)v[1]; } } }
            if (s.name == "files") for (auto& kv : s.kv) if (kv.first == "spr") spr = Story::unquote(kv.second);
            if (s.name == "music") for (auto& kv : s.kv) { if (kv.first == "vs.bgm") vsm = Story::unquote(kv.second); else if (kv.first == "vs.bgm.loop") musicLoop = atoi(kv.second.c_str()) != 0; }
            if ((win && s.name == "victorybgdef") || (sel && s.name == "selectbgdef")) for (auto& kv : s.kv) if (kv.first == "bgclearcolor") { auto n = num(kv.second); for (size_t i = 0; i < 3 && i < n.size(); i++) clear[i] = (float)(n[i] / 255.0); }
            if (s.name == screen) for (auto& kv : s.kv) {
                const std::string& k = kv.first; std::string v = Story::unquote(kv.second); auto n = num(v);
                if (k == "enabled") on = atoi(v.c_str()) != 0; else if (k == "time") t = atoi(v.c_str()); else if (k == "winquote.text") { if (quote.empty()) quote = v; }
                else if (k == "winquote.offset" && n.size() > 1) { qx = n[0]; qy = n[1]; } else if (k == "winquote.font") showQuote = !n.empty() && n[0] >= 0; else if (k == "winquote.window" && n.size() > 3) qr = std::max(n[0], n[2]); else if (k == "fadein.time") fin = atoi(v.c_str()); else if (k == "fadeout.time") fout = atoi(v.c_str());
                else if (k == "match.text") matchText = v; else if (k == "match.offset" && n.size() > 1) { mx = n[0]; my = n[1]; } else if (k == "match.font") { showMatch = !n.empty() && n[0] >= 0; matchAlign = fontAlign(n); }
                else if (k.size() > 3 && (k.rfind("p1.", 0) == 0 || k.rfind("p2.", 0) == 0)) { Side& p = side[k[1] - '1']; std::string f = k.substr(3); if (sel && f.rfind("face.", 0) == 0) f = f.substr(5);
                    if (f == "spr" && n.size() > 1) { p.g = (int)n[0]; p.n = (int)n[1]; }
                    else if ((f == "offset" || f == "pos") && n.size() > 1) { if (f == "offset") { p.ox += n[0]; p.oy += n[1]; } else { p.ox += n[0]; p.oy += n[1]; } }
                    else if (f == "facing") p.facing = atoi(v.c_str()) < 0 ? -1 : 1; else if (f == "scale" && n.size() > 1) { p.sx = n[0]; p.sy = n[1]; }
                    else if (f == "window" && n.size() > 3) { p.window = true; p.wx1 = std::min(n[0], n[2]); p.wx2 = std::max(n[0], n[2]); p.wy1 = std::min(n[1], n[3]); p.wy2 = std::max(n[1], n[3]); }
                    else if (f == "name.offset" && n.size() > 1) { p.nx = n[0]; p.ny = n[1]; } else if (f == "name.font") { p.showName = !n.empty() && n[0] >= 0; p.align = fontAlign(n); } }
            }
            if (s.name.rfind(bgp, 0) == 0) { El e; bool has = false;
                for (auto& kv : s.kv) { auto n = num(kv.second); const std::string& k = kv.first;
                    if (k == "type") e.anim = lower(trim(kv.second)) == "anim"; else if (k == "spriteno" && n.size() > 1) { e.g = (int)n[0]; e.n = (int)n[1]; has = true; }
                    else if (k == "actionno") { e.action = atoi(kv.second.c_str()); has = true; } else if (k == "layerno") e.front = atoi(kv.second.c_str()) != 0;
                    else if (k == "start" && n.size() > 1) { e.x = n[0]; e.y = n[1]; } else if (k == "velocity" && n.size() > 1) { e.vx = n[0]; e.vy = n[1]; }
                    else if (k == "trans") { std::string tv = lower(trim(kv.second)); e.trans = tv.rfind("add", 0) == 0 ? 1 : tv == "sub" ? 2 : 0; }
                    else if (k == "alpha" && !n.empty()) e.alpha = std::min(1.0, n[0] / 256.0); else if (k == "tile" && !n.empty()) { e.tx = n[0] != 0; e.ty = n.size() > 1 && n[1] != 0; } }
                if (has) bg.push_back(e); }
        }
        if (sel) t = 1;
        if (!on || t <= 0 || spr.empty()) return false;
        sys.reset(new Sff()); std::string sp = findFileCI(dataDir, spr); if (sp.empty() || !sys->open(sp)) { sys.reset(); return false; }
        for (int i = 0; i < (sel ? 0 : win ? 1 : 2); i++) { const std::string& def = i ? def2 : def1; Side& p = side[i]; std::string d, dir = def.substr(0, def.find_last_of('/') + 1), cspr; if (!readFile(def, d)) continue;
            for (auto& s : parseIni(d)) { if (s.name == "info") for (auto& kv : s.kv) { if (kv.first == "displayname") p.name = Story::unquote(kv.second); else if (kv.first == "localcoord") p.lcw = std::max(1, atoi(kv.second.c_str())); }
                if (s.name == "files") for (auto& kv : s.kv) if (kv.first == "sprite") cspr = Story::unquote(kv.second); }
            std::string cp = findFileCI(dir, cspr); p.sff.reset(new Sff()); if (cp.empty() || !p.sff->open(cp)) p.sff.reset(); }
        if (!win && !sel && !vsm.empty()) { for (auto& c : vsm) if (c == '\\') c = '/'; std::string base = dataDir.substr(0, dataDir.size() - 5); music = findFileCI(base, vsm); }
        if (!win && !sel && music.empty()) music = findFileCI(dataDir, "vs.mp3");
        time = t; return true;
    }

    void drawBg(Gfx& g, int t, bool front) {
        const double W = g.width(), H = g.height(), s = H / (double)lh;
        for (auto& e : bg) { if (e.front != front) continue; int gr = e.g, nu = e.n, tr = e.trans; double fx = 0, fy = 0, xs = 1, ys = 1, al = e.alpha; bool flip = false;
            if (e.anim) { auto it = air.find(e.action); if (it == air.end() || it->second.f.empty()) continue; const Anim& an = it->second; const auto& fr = an.f; size_t i = 0; int left = t;
                while (fr[i].time >= 0 && left >= fr[i].time) { left -= fr[i].time; if (++i < fr.size()) continue;
                    int loop = 0; for (size_t j = (size_t)an.loopstart; j < fr.size(); j++) loop += fr[j].time; if (loop <= 0) { i = fr.size() - 1; break; } i = (size_t)an.loopstart; left %= loop; }
                gr = fr[i].g; nu = fr[i].n; fx = fr[i].x; fy = fr[i].y; xs = fr[i].xs; ys = fr[i].ys; flip = fr[i].flipH != 0; if (!fr[i].trans.empty()) airTrans(fr[i].trans, tr, al); }
            int k = sys->find(gr, nu); if (k < 0) continue; double w = sys->spr[sys->source(k)].w * s * xs, h = sys->spr[sys->source(k)].h * s * ys;
            double x = W / 2 + (e.x + fx + e.vx * t) * s, y = (e.y + fy + e.vy * t) * s; int nx = 1, ny = 1;
            if (e.tx && w > 1) { x = fmod(x, w); while (x > 0) x -= w; nx = (int)(W / w) + 3; } if (e.ty && h > 1) { y = fmod(y, h); while (y > 0) y -= h; ny = (int)(H / h) + 3; }
            for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) g.sprite(*sys, k, x + i * w, y + j * h, s * xs, s * ys, flip, tr, al); } }
    void draw(Gfx& g, int t, int match) {
        const double W = g.width(), H = g.height(), s = H / (double)lh, ox = W / 2 - lw / 2.0 * s;
        g.rect(0, 0, W, H, clear[0], clear[1], clear[2], 1);
        drawBg(g, t, false);
        for (int i = 0; i < 2; i++) { Side& p = side[i]; if (!p.sff) continue; int k = p.sff->find(p.g, p.n); if (k < 0) k = p.sff->find(9000, 0); if (k < 0) continue;
            double unit = lw / (double)p.lcw * s; // retrato segue o localcoord do personagem, como no MUGEN
            if (p.window) { g.clipL = ox + p.wx1 * s; g.clipR = ox + p.wx2 * s; g.clipT = p.wy1 * s; g.clipB = p.wy2 * s; }
            g.sprite(*p.sff, k, ox + p.ox * s, p.oy * s, p.sx * unit, p.sy * unit, p.facing < 0, 0, 1.0);
            g.clipL = g.clipT = -1e9; g.clipR = g.clipB = 1e9; }
        drawBg(g, t, true);
        for (int i = 0; i < 2; i++) { Side& p = side[i]; if (p.showName) Text::draw(g, p.name, ox + p.nx * s, p.ny * s, 32 * H / 720, 1, 1, 1, 1, p.align); }
        if (victory && showQuote && !quote.empty()) { const double px = 34 * H / 720, right = ox + (qr > 0 ? qr : lw) * s; const size_t per = (size_t)std::max(10.0, (right - (ox + qx * s)) / (px * 0.55));
            std::string q = quote; for (int ln = 0; ln < 4 && !q.empty(); ln++) { size_t cut = q.size(); if (cut > per) { cut = q.rfind(' ', per); if (cut == std::string::npos || cut < 8) cut = per; } Text::draw(g, q.substr(0, cut), ox + qx * s, qy * s + ln * px * 1.25, px, 1, 1, 1, 1, 0); q.erase(0, cut + (cut < q.size() && q[cut] == ' ' ? 1 : 0)); } }
        if (match > 0 && showMatch && !matchText.empty()) { std::string m = matchText; size_t q = m.find("%i"); if (q != std::string::npos) m.replace(q, 2, std::to_string(match)); Text::draw(g, m, ox + mx * s, my * s - 32 * H / 720, 32 * H / 720, 1, 1, 1, 1, matchAlign); }
        double a = 0; if (t < fin) a = 1.0 - t / (double)fin; else if (fout > 0 && t > time - fout) a = std::min(1.0, (t - (time - fout)) / (double)fout);
        if (a > 0) g.rect(0, 0, W, H, 0, 0, 0, (float)a);
    }
};

} // namespace mgn

#pragma once
// Storyboards do MUGEN (aberturas, finais, logo e game over): [SceneDef], [Scene N], fundos e camadas de animacao
#include "game.hpp"
#include <sys/stat.h>
#include <dirent.h>

namespace mgn {

// acha "nome" dentro de "dir" sem diferenciar maiusculas; "" se nao existir
inline std::string findFileCI(const std::string& dir, const std::string& name) {
    if (name.empty()) return ""; struct stat sb; std::string p = dir + name; if (stat(p.c_str(), &sb) == 0) return p;
    size_t cut = p.find_last_of('/'); if (cut == std::string::npos) return ""; std::string d = p.substr(0, cut + 1), want = lower(p.substr(cut + 1)), got;
    if (DIR* h = opendir(d.c_str())) { while (dirent* e = readdir(h)) if (lower(e->d_name) == want) { got = d + e->d_name; break; } closedir(h); }
    return got;
}

struct Story {
    struct Bg { bool anim = false; int g = 0, n = 0, action = 0; double x = 0, y = 0, vx = 0, vy = 0; };
    struct Layer { int anim = -1, start = 0; double x = 0, y = 0; };
    struct Scene { int end = 300, in = 0, out = 0; float inCol[3] = {0, 0, 0}, outCol[3] = {0, 0, 0}, clear[3] = {0, 0, 0}; double lx = 0, ly = 0; bool hasBgm = false, bgmLoop = false; std::string bgm; std::vector<Bg> bg; std::vector<Layer> layers; };
    Sff sff; AirMap air; std::vector<Scene> scenes; std::string dir; int lcw = 320, lch = 240, cur = 0, t = 0; bool started = false;

    static std::vector<double> nums(const std::string& v) { std::vector<double> o; std::stringstream ss(v); std::string s; while (std::getline(ss, s, ',')) o.push_back(atof(s.c_str())); return o; }
    static std::string unquote(std::string v) { v = trim(v); if (v.size() > 1 && v[0] == '"') v = v.substr(1, v.size() - 2); return v; }

    bool load(const std::string& path) {
        std::string txt; if (path.empty() || !readFile(path, txt)) return false;
        dir = path.substr(0, path.find_last_of('/') + 1); auto secs = parseIni(txt); air = parseAir(txt);
        std::string spr; int startscene = 0;
        for (auto& s : secs) {
            if (s.name == "info") for (auto& kv : s.kv) { if (kv.first == "localcoord") { auto v = nums(kv.second); if (v.size() > 1 && v[0] > 0 && v[1] > 0) { lcw = (int)v[0]; lch = (int)v[1]; } } }
            if (s.name == "scenedef") for (auto& kv : s.kv) { if (kv.first == "spr") spr = unquote(kv.second); else if (kv.first == "startscene") startscene = atoi(kv.second.c_str()); }
        }
        std::string sp = findFileCI(dir, spr); if (sp.empty() || !sff.open(sp)) return false;
        for (auto& s : secs) {
            if (s.name.rfind("scene ", 0) != 0) continue;
            Scene sc; std::string bgName;
            auto col = [](const std::string& v, float* c) { auto n = nums(v); for (size_t i = 0; i < 3 && i < n.size(); i++) c[i] = (float)(n[i] / 255.0); };
            for (auto& kv : s.kv) {
                const std::string& k = kv.first; std::string v = unquote(kv.second); auto n = nums(v);
                if (k == "end.time") sc.end = std::max(1, atoi(v.c_str()));
                else if (k == "fadein.time") sc.in = atoi(v.c_str()); else if (k == "fadeout.time") sc.out = atoi(v.c_str());
                else if (k == "fadein.col") col(v, sc.inCol); else if (k == "fadeout.col") col(v, sc.outCol); else if (k == "clearcolor") col(v, sc.clear);
                else if (k == "layerall.pos" && n.size() > 1) { sc.lx = n[0]; sc.ly = n[1]; }
                else if (k == "bg.name") bgName = lower(v);
                else if (k == "bgm") { sc.hasBgm = true; sc.bgm = v; }
                else if (k == "bgm.loop") sc.bgmLoop = atoi(v.c_str()) != 0;
                else if (k.rfind("layer", 0) == 0 && k.size() > 6 && isdigit((unsigned char)k[5])) {
                    int i = atoi(k.c_str() + 5); if (i < 0 || i > 9) continue; if ((int)sc.layers.size() <= i) sc.layers.resize(i + 1); std::string f = k.substr(k.find('.') + 1);
                    if (f == "anim") sc.layers[i].anim = atoi(v.c_str()); else if (f == "starttime") sc.layers[i].start = atoi(v.c_str()); else if (f == "offset" && n.size() > 1) { sc.layers[i].x = n[0]; sc.layers[i].y = n[1]; } }
            }
            if (!bgName.empty()) for (auto& e : secs) { // [NomeBG algo]; [NomeBGdef] so configura
                if (e.name != bgName && e.name.rfind(bgName + " ", 0) != 0) continue;
                Bg b; bool has = false;
                for (auto& kv : e.kv) { auto n = nums(kv.second);
                    if (kv.first == "type") { b.anim = lower(trim(kv.second)) == "anim"; has = true; }
                    else if (kv.first == "spriteno" && n.size() > 1) { b.g = (int)n[0]; b.n = (int)n[1]; has = true; }
                    else if (kv.first == "actionno") { b.action = atoi(kv.second.c_str()); has = true; }
                    else if (kv.first == "start" && n.size() > 1) { b.x = n[0]; b.y = n[1]; }
                    else if (kv.first == "velocity" && n.size() > 1) { b.vx = n[0]; b.vy = n[1]; } }
                if (has) sc.bg.push_back(b);
            }
            scenes.push_back(std::move(sc));
        }
        cur = std::max(0, std::min(startscene, (int)scenes.size() - 1)); t = 0; started = false;
        return !scenes.empty();
    }

    void startMusic(Mixer* mx) {
        const Scene& s = scenes[cur]; if (!mx || !s.hasBgm) return;
        std::string p = findFileCI(dir, s.bgm);
        if (s.bgm.size() > 4) { std::string ext = lower(s.bgm.substr(s.bgm.size() - 4)), stem = s.bgm.substr(0, s.bgm.size() - 4); // tocamos MP3 e OGG
            if (ext != ".mp3" && ext != ".ogg") p.clear(); if (p.empty()) p = findFileCI(dir, stem + ".mp3"); if (p.empty()) p = findFileCI(dir, stem + ".ogg"); }
        if (p.empty()) mx->stopMusic(); else mx->playMusic(p, s.bgmLoop);
    }
    // um quadro; false quando terminou
    bool update(Mixer* mx, bool skip) {
        if (skip || scenes.empty()) return false;
        if (!started) { started = true; startMusic(mx); return true; }
        if (++t >= scenes[cur].end) { if (++cur >= (int)scenes.size()) return false; t = 0; startMusic(mx); }
        return true;
    }

    void drawAnim(Gfx& g, int action, int time, double x, double y, double S) {
        auto it = air.find(action); if (it == air.end() || it->second.f.empty() || time < 0) return; const Anim& a = it->second;
        size_t i = 0; int left = time;
        for (int guard = 0; guard < 100000; guard++) { int d = a.f[i].time; if (d < 0 || left < d) break; left -= d; if (++i >= a.f.size()) i = (size_t)std::max(0, std::min(a.loopstart, (int)a.f.size() - 1)); }
        const AFrame& f = a.f[i]; int k = sff.find(f.g, f.n); if (k < 0) return; int tr; double al; airTrans(f.trans, tr, al);
        g.sprite(sff, k, x + f.x * S, y + f.y * S, S, S, f.flipH != 0, tr, al);
    }
    void draw(Gfx& g) {
        double W = g.width(), H = g.height(); if (cur >= (int)scenes.size()) return; const Scene& s = scenes[cur];
        double S = std::min(W / lcw, H / lch), ox = (W - lcw * S) / 2, oy = (H - lch * S) / 2;
        g.rect(0, 0, W, H, s.clear[0], s.clear[1], s.clear[2], 1);
        for (const Bg& b : s.bg) { // fundo: origem no topo, centro
            double x = ox + (lcw / 2.0 + b.x + b.vx * t) * S, y = oy + (b.y + b.vy * t) * S;
            if (b.anim) drawAnim(g, b.action, t, x, y, S);
            else { int k = sff.find(b.g, b.n); if (k >= 0) g.sprite(sff, k, x, y, S, S, false, 0, 1.0); } }
        for (const Layer& l : s.layers) if (l.anim >= 0) drawAnim(g, l.anim, t - l.start, ox + (s.lx + l.x) * S, oy + (s.ly + l.y) * S, S);
        if (s.in > 0 && t < s.in) g.rect(0, 0, W, H, s.inCol[0], s.inCol[1], s.inCol[2], (float)(1.0 - t / (double)s.in));
        if (s.out > 0 && t > s.end - s.out) g.rect(0, 0, W, H, s.outCol[0], s.outCol[1], s.outCol[2], (float)std::min(1.0, (t - (s.end - s.out)) / (double)s.out));
    }
};

} // namespace mgn

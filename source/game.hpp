// Jogo: carrega personagens/cenario, roda o motor e desenha via Gfx (independente de plataforma)
#pragma once
#include "snd.hpp"
#include "fight.hpp"
#include "sff.hpp"
#include "gfxbase.hpp"
#include <memory>

namespace mgn {


struct BGLayer {
    int g = 0, n = 0; double sx = 0, sy = 0, dx = 1, dy = 1, velx = 0, vely = 0, tilex = 0, tiley = 0, spacex = 0, spacey = 0;
    int layer = 0; int trans = 0; double alpha = 1.0; int id = 0; bool anim = false; int action = -1; double offx = 0, offy = 0; int tileCountX = 0; int animFrame = 0, animT = 0;
    std::vector<std::pair<int,int>> winx;
};

struct Stage {
    std::string name, bgm; Sff sff; std::vector<BGLayer> bgs; AirMap air;
    double boundL = -100, boundR = 100, leftBound = -1000, rightBound = 1000, zoffset = 200, p1x = -70, p2x = 70, screenL = 15, screenR = 15, tension = 50;
    double xscale = 1, yscale = 1; double shadowY = 0.2; int shadowR = 32, shadowG = 64, shadowB = 128, shadowI = 160;
};

inline double num(const std::string& s, double d = 0) { const char* c = s.c_str(); char* e; double v = strtod(c, &e); return e == c ? d : v; }
inline std::vector<double> nums(const std::string& s) { std::vector<double> r; std::stringstream ss(s); std::string t; while (std::getline(ss, t, ',')) r.push_back(num(trim(t))); return r; }

inline bool loadStage(const std::string& defPath, Stage& st, std::string* err) {
    std::string txt; if (!readFile(defPath, txt)) { if (err) *err = "stage: nao abriu " + defPath; return false; }
    std::string dir = dirOf(defPath);
    auto secs = parseIni(txt); std::string sprName;
    for (auto& s : secs) {
        auto get = [&](const char* k, const char* d = "") { for (auto& kv : s.kv) if (kv.first == k) return trim(kv.second); return std::string(d); };
        if (s.name == "info") { st.name = get("name"); if (st.name.size() > 1 && st.name[0] == '"') st.name = st.name.substr(1, st.name.size() - 2); }
        else if (s.name == "camera") { st.boundL = num(get("boundleft", "-100")); st.boundR = num(get("boundright", "100")); st.tension = num(get("tension", "50")); }
        else if (s.name == "playerinfo") { st.p1x = num(get("p1startx", "-70")); st.p2x = num(get("p2startx", "70")); st.leftBound = num(get("leftbound", "-1000")); st.rightBound = num(get("rightbound", "1000")); }
        else if (s.name == "music") { st.bgm = get("bgmusic"); }
        else if (s.name == "bound") { st.screenL = num(get("screenleft", "15")); st.screenR = num(get("screenright", "15")); }
        else if (s.name == "stageinfo") { st.zoffset = num(get("zoffset", "200")); auto lc = nums(get("localcoord", "320,240")); if (lc.size() >= 2 && lc[0] > 0) { st.xscale = 320.0 / lc[0]; st.yscale = 240.0 / lc[1]; } }
        else if (s.name == "bgdef") sprName = get("spr");
    }
    if (sprName.empty()) { if (err) *err = "stage sem spr"; return false; }
    if (sprName.size() > 1 && sprName[0] == '"') sprName = sprName.substr(1, sprName.size() - 2);
    if (!st.sff.open(dir + sprName)) { if (err) *err = "stage: sff " + dir + sprName; return false; }
    st.air = parseAir(txt); st.sff.smooth = true;
    for (auto& s : secs) {
        if (s.name.rfind("bg ", 0) != 0 || s.name == "bgdef") continue;
        auto get = [&](const char* k, const char* d = "") { for (auto& kv : s.kv) if (kv.first == k) return trim(kv.second); return std::string(d); };
        BGLayer b; std::string type = lower(get("type", "normal")); if (type == "anim") { b.anim = true; b.action = (int)num(get("actionno", "0")); }
        auto sp = nums(get("spriteno", "0,0")); if (sp.size() >= 2) { b.g = (int)sp[0]; b.n = (int)sp[1]; }
        auto stv = nums(get("start", "0,0")); if (stv.size() >= 1) b.sx = stv[0]; if (stv.size() >= 2) b.sy = stv[1];
        auto dl = nums(get("delta", "1,1")); if (dl.size() >= 1) b.dx = dl[0]; b.dy = dl.size() >= 2 ? dl[1] : (dl.size() ? dl[0] : 1);
        auto vl = nums(get("velocity", "0,0")); if (vl.size() >= 1) b.velx = vl[0]; if (vl.size() >= 2) b.vely = vl[1];
        auto tl = nums(get("tile", "0,0")); if (tl.size() >= 1) b.tilex = tl[0]; if (tl.size() >= 2) b.tiley = tl[1];
        auto ts = nums(get("tilespacing", "0,0")); if (ts.size() >= 1) b.spacex = ts[0]; if (ts.size() >= 2) b.spacey = ts[1];
        b.layer = (int)num(get("layerno", "0")); b.id = (int)num(get("id", "0"));
        std::string tr = lower(get("trans", "none")); auto al = nums(get("alpha", "256,256"));
        if (tr.rfind("add", 0) == 0) { b.trans = 1; b.alpha = al.size() ? al[0] / 256.0 : 1; } else if (tr == "sub") { b.trans = 2; b.alpha = 1; }
        st.bgs.push_back(b);
    }
    std::stable_sort(st.bgs.begin(), st.bgs.end(), [](const BGLayer& a, const BGLayer& b) { return a.layer < b.layer; });
    return true;
}

struct Player {
    CharData cd; Char c; Sff sff; bool ai = false; int aiTimer = 0, aiMode = 0, aiBurst = 0, aiGuard = -1; int mask = 0;
};

static inline void airTrans(const std::string& t0, int& tr, double& al) {
    tr = 0; al = 1.0; std::string t; for (char ch : t0) t += (char)tolower((unsigned char)ch); if (t.empty()) return;
    if (t[0] == 's') { tr = 2; return; }
    if (t[0] != 'a') return;
    if (t.size() >= 2 && t[1] == 's') { int sv = 256, dv = 256; sscanf(t.c_str() + 2, "%d", &sv); size_t p = t.find('d'); if (p != std::string::npos) sscanf(t.c_str() + p + 1, "%d", &dv); al = std::min(1.0, sv / 256.0); tr = (dv >= 256) ? 1 : 0; return; }
    tr = 1; if (t.size() >= 2 && t[1] == '1') al = 0.5;
}
struct Opts { int diff = 4, secs = 99, lifePct = 100, rounds = 2, sfx = 70, music = 55; };
inline Opts& gOpts() { static Opts o; return o; }

struct Game {
    int mode = 0; // 0 normal, 1 treino, 2 watch (CPU x CPU)
    Player pl[2]; World w; Stage st; std::string log; double camX = 0; int koTimer = 0; int roundNo = 1; int wins[2] = {0, 0};
    bool winPose = false, introDone = false; int frame = 0; int timer = 99 * 60, introT = 0; bool timeUp = false, matchOver = false; int winner = -1; int lastRoundWinner = -1; int needWins = 0; int need() const { return needWins > 0 ? needWins : gOpts().rounds; }

    static void initChar(Char& c, CharData& cd, World& w, int slot, double x, int facing) {
        c.W = &w; c.cd = &cd; c.slot = slot; c.id = slot; c.x = x; c.y = 0; c.facing = facing; c.name = cd.name;
        c.life = c.lifemax = std::max(1, (int)c.constD("data.life", 1000) * gOpts().lifePct / 100); c.powermax = (int)c.constD("data.power", 3000);
        for (auto& f : c.hist) { f.mask = 0; f.facing = facing; }
        c.enter(0); c.ctrl = 1; w.ch.push_back(&c);
    }
    bool load(const std::string& p1def, const std::string& p2def, const std::string& stagedef, std::string& err, int pal1 = 0, int pal2 = 0) {
        if (!loadChar(p1def, pl[0].cd, &err)) return false; if (!loadChar(p2def, pl[1].cd, &err)) return false;
        for (int i = 0; i < 2; i++) { const std::string& d = i ? p2def : p1def; if (!pl[i].sff.open(pl[i].cd.dir + pl[i].cd.sffFile)) { err = "sff " + pl[i].cd.dir + pl[i].cd.sffFile; return false; } (void)d; }
        for (int i = 0; i < 2; i++) { int pn = i ? pal2 : pal1; if (pn <= 0) continue; if (pl[i].sff.loadInternal(pn, pn)) continue; for (auto& pf : pl[i].cd.palFiles) if (pf.first == pn) { if (!pl[i].sff.loadAct(pl[i].cd.dir + pf.second, pn)) pl[i].sff.loadAct(pl[i].cd.dir + lower(pf.second), pn); } }
        for (int i = 0; i < 2; i++) { std::string sp = pl[i].cd.dir + pl[i].cd.sndFile; if (!sndb[i].open(sp)) sndb[i].open(pl[i].cd.dir + lower(pl[i].cd.sndFile)); }
        if (!commonSndPath().empty() && common.path != commonSndPath()) common.open(commonSndPath());
        if (!dataDir().empty()) { std::string t; if (readFile(dataDir() + "fightfx.air", t)) fxAir = parseAir(t); fxSff.open(dataDir() + "fightfx.sff"); w.fxAir = &fxAir; }
        if (!loadStage(stagedef, st, &err)) return false;
        pl[1].ai = true; w.stageL = st.leftBound; w.stageR = st.rightBound; startRound(); return true;
    }
    void startRound() {
        for (int i = 0; i < 2; i++) {
            Char& c = pl[i].c; for (auto& cc : w.ch) (void)cc;
        }
        w.ch.clear(); w.pool.clear(); w.explods.clear(); w.sounds.clear();
        for (int i = 0; i < 2; i++) { pl[i].c = Char(); initChar(pl[i].c, pl[i].cd, w, i, i ? st.p2x : st.p1x, i ? -1 : 1); }
        camX = 0; koTimer = 0; timer = (gOpts().secs > 0 ? gOpts().secs : 99) * 60; introT = 0; timeUp = false; winPose = false; introDone = false;
        for (int i = 0; i < 2; i++) if (mode == 0 || mode == 2) if (pl[i].cd.states.count(190)) pl[i].c.enter(190);
    }

    void aiThink(Player& p, Player& o) {
        Char& c = p.c; Char& e = o.c; double dist = fabs(e.x - c.x); int fwd = c.facing > 0 ? K_R : K_L, back = c.facing > 0 ? K_L : K_R;
        int m = 0;
        bool free = c.ctrl && c.movetype == MT_I;
        // defesa: inimigo atacando perto -> segura para tras (guarda) com 60% de chance por golpe
        if (e.movetype == MT_A && dist < 85 && c.stateno < 200) {
            if (p.aiGuard < 0) p.aiGuard = ((int)(w.rand() % 100) < 10 + 11 * gOpts().diff) ? 25 : 0;
            if (p.aiGuard > 0) { p.aiGuard--; p.mask = back; return; }
        } else if (e.movetype != MT_A) p.aiGuard = -1;
        if (--p.aiTimer <= 0) {
            int r = w.rand() % 100;
            if (dist > 75) { p.aiMode = r < 90 ? 1 : 5; p.aiTimer = 20 + w.rand() % 30; }          // aproxima / pula
            else if (p.aiBurst > 0) { p.aiMode = 2; p.aiBurst--; p.aiTimer = 8 + w.rand() % 8; }    // golpes em sequencia
            else { if (r < 70) { p.aiBurst = 2 + w.rand() % 3; p.aiMode = 2; p.aiTimer = 6; } else if (r < 85) { p.aiMode = 0; p.aiTimer = 10 + w.rand() % 10; } else { p.aiMode = 3; p.aiTimer = 10 + w.rand() % 10; } }
        }
        switch (p.aiMode) {
        case 1: m = fwd; break;
        case 3: m = back; break;
        case 5: m = fwd | K_U; p.aiMode = 1; break;
        case 2: if (free && (int)(w.rand() % 10) < 2 + gOpts().diff) { int r = w.rand() % 6; m = (r == 0 ? K_A : r == 1 ? K_B : r == 2 ? K_X : r == 3 ? K_Y : r == 4 ? K_C : K_Z); if (w.rand() % 5 == 0) m |= K_D; else if (w.rand() % 3 == 0) m |= fwd; p.aiMode = 0; p.aiTimer = 3 + w.rand() % 4; } break;
        default: break; }
        if (dist < 40 && p.aiMode == 1) m = 0;
        p.mask = m;
    }
    Sff fxSff; AirMap fxAir; static std::string& dataDir() { static std::string s; return s; }
    SndBank sndb[2], common; Mixer* mixer = nullptr; static std::string& commonSndPath() { static std::string s; return s; }
    static std::string& musicRoot() { static std::string s; return s; }
    void startMusic() { if (!mixer) return; mixer->stopMusic(); if (st.bgm.empty()) return; std::string p = st.bgm; for (auto& ch : p) if (ch == '\\') ch = '/'; mixer->playMusic(musicRoot() + p); }
    void dispatchSounds() {
        for (auto& s : w.sounds) { if (!mixer) break; std::shared_ptr<Clip> c = s.common ? common.get(s.group, s.no) : (s.slot >= 0 && s.slot < 2 ? sndb[s.slot].get(s.group, s.no) : nullptr); if (c) mixer->play(c, s.vol); }
        w.sounds.clear();
    }
    void update(int m1, int m2 = -1) { updateCore(m1, m2); dispatchSounds(); }
    void updateCore(int m1, int m2) {
        frame++; if (matchOver) return;
        if (mode == 2) { pl[0].ai = true; aiThink(pl[0], pl[1]); } else pl[0].mask = m1;
        if (mode == 1) { pl[1].ai = false; pl[1].mask = 0; } else if (m2 >= 0 && mode != 2) { pl[1].ai = false; pl[1].mask = m2; } else { pl[1].ai = true; aiThink(pl[1], pl[0]); }
        bool inIntro = introT < 100 || (introT < 300 && ((pl[0].c.stateno >= 190 && pl[0].c.stateno <= 199) || (pl[1].c.stateno >= 190 && pl[1].c.stateno <= 199)));
        w.roundstate = inIntro ? 1 : 2;
        if (inIntro) { introT++; for (int i = 0; i < 2; i++) pl[i].c.inRaw = 0; w.step(); return; }
        for (int i = 0; i < 2; i++) { Char& c = pl[i].c; if (c.stateno >= 190 && c.stateno <= 199) { c.changeState(0); c.changed = false; } if (!introDone) c.ctrl = 1; }
        introDone = true;
        if (mode == 1) { for (int i = 0; i < 2; i++) { Char& c = pl[i].c; if (c.life < c.lifemax / 5) c.life = c.lifemax; if (c.power < 1000) c.power = c.powermax; } }
        for (int i = 0; i < 2; i++) pl[i].c.inRaw = pl[i].mask;
        bool ko = pl[0].c.life <= 0 || pl[1].c.life <= 0;
        if (!ko && !timeUp && mode != 1 && gOpts().secs > 0 && --timer <= 0) { timer = 0; timeUp = true; }
        if (ko || timeUp) { koTimer++; if (koTimer == 70 && !winPose) { winPose = true; int l0 = pl[0].c.life, l1 = pl[1].c.life; int rw = l0 > l1 ? 0 : (l1 > l0 ? 1 : -1); if (rw >= 0 && pl[rw].cd.states.count(180)) { pl[rw].c.enter(180); pl[rw].c.ctrl = 0; } } if (timeUp && !ko) pl[0].c.inRaw = pl[1].c.inRaw = 0; if (ko) pl[0].c.inRaw = pl[1].c.inRaw = 0;
            if (koTimer > 200) {
                int l0 = pl[0].c.life, l1 = pl[1].c.life; int rw = l0 > l1 ? 0 : (l1 > l0 ? 1 : -1); lastRoundWinner = rw; if (rw >= 0) wins[rw]++;
                if (wins[0] >= need() || wins[1] >= need()) { matchOver = true; winner = wins[0] >= need() ? 0 : 1; return; }
                roundNo++; startRound(); return; } }
        w.step(); if (w.shakeT > 0) w.shakeT--;
        // camera
        double mid = (pl[0].c.x + pl[1].c.x) / 2; double lo = st.boundL, hi = st.boundR; camX = std::max(lo, std::min(hi, mid));
        // jogadores presos a tela
        double l = camX - 160 + st.screenL, r = camX + 160 - st.screenR;
        for (int i = 0; i < 2; i++) { Char& c = pl[i].c; if (c.x < l) c.x = l; if (c.x > r) c.x = r; }
        for (auto& b : st.bgs) { b.offx += b.velx; b.offy += b.vely; if (b.anim) { auto it = st.air.find(b.action); if (it != st.air.end() && !it->second.f.empty()) { const Anim& a = it->second; b.animT++; if (a.f[b.animFrame].time > 0 && b.animT >= a.f[b.animFrame].time) { b.animT = 0; b.animFrame++; if (b.animFrame >= (int)a.f.size()) b.animFrame = std::min(a.loopstart, (int)a.f.size() - 1); } } } }
    }

    // ---------- desenho
    void drawSpr(Gfx& g, Sff& sff, int gp, int n, double wx, double wy, double scale, double px, double py, int face, int fh, int trans, double alpha, double sc2 = 1.0) {
        int k = sff.find(gp, n); if (k < 0) return; (void)wx; (void)wy;
        g.sprite(sff, k, px, py, scale * sc2, scale * sc2, (face < 0) != (fh != 0), trans, alpha);
    }
    void render(Gfx& g) {
        const double S = g.height() / 240.0; // pixels por unidade logica
        double cx = g.width() / 2.0; // tela larga: centro x
        double shY = 0; if (w.shakeT > 0) { double o = w.shakeAmp * S * sin((w.shakeT * w.shakeFreq + w.shakePh) * 3.14159265 / 180.0 * 6.0); if (w.shakeAmp < 0) shY = o; else cx += o; }
        auto sx = [&](double x) { return cx + (x - 0) * S; };
        double groundY = st.zoffset * S + shY;
        // fundo (camada 0..)
        for (int pass = 0; pass < 2; pass++) {
            if (pass == 1) { drawActors(g, S, cx, groundY, camX); }
            for (auto& b : st.bgs) {
                if ((pass == 0) != (b.layer <= 0)) continue;
                int gp = b.g, n = b.n; int k = -1;
                if (b.anim) { auto it = st.air.find(b.action); if (it == st.air.end() || it->second.f.empty()) continue; auto& f = it->second.f[std::min<int>(b.animFrame, it->second.f.size() - 1)]; gp = f.g; n = f.n; }
                k = st.sff.find(gp, n); if (k < 0) continue; const SprNode& sn = st.sff.spr[k]; (void)sn;
                double bx = b.sx - camX * b.dx + b.offx, by = b.sy;   // coordenadas do cenario
                double X = cx + bx * S * st.xscale, Y = groundY + by * S * st.yscale;
                double sc = S * st.xscale; double w = spriteW(st.sff, k) * sc;
                if (b.tilex != 0 && w > 1) { double period = w + b.spacex * sc; double startX = fmod(X, period); if (startX > 0) startX -= period; int cnt = (int)((g.width() - startX) / period) + 2;
                    for (int i = 0; i < cnt; i++) g.sprite(st.sff, k, startX + i * period, Y, sc, sc, false, b.trans, b.alpha);
                } else g.sprite(st.sff, k, X, Y, sc, sc, false, b.trans, b.alpha);
            }
        }
        // HUD: barras de vida, nomes, tempo, vitorias
        { double W = g.width(); double bw = W * 0.40;
          for (int i = 0; i < 2; i++) { Char& c = pl[i].c; double x0 = i == 0 ? W * 0.04 : W * 0.96 - bw; double fr = std::max(0.0, std::min(1.0, c.life / (double)c.lifemax));
            g.rect(x0 - 4, 16, bw + 8, 30, 0, 0, 0, 0.75f); g.rect(x0, 20, bw, 22, 0.35f, 0.04f, 0.04f, 1);
            g.rect(i == 0 ? x0 + bw * (1 - fr) : x0, 20, bw * fr, 22, 0.98f, fr > 0.3 ? 0.82f : 0.35f, 0.1f, 1);
            g.rect(i == 0 ? x0 + bw * (1 - fr) : x0, 20, bw * fr, 7, 1, 1, 0.75f, 0.35f);
            double pf = std::min(1.0, c.power / (double)std::max(1, c.powermax)); g.rect(x0, 50, bw * 0.55 * pf, 8, 0.2f, 0.65f, 1.0f, 1);
            Text::draw(g, pl[i].cd.displayName.empty() ? pl[i].cd.name : pl[i].cd.displayName, i == 0 ? x0 : x0 + bw, 62, 24, 1, 1, 1, 1, i == 0 ? 0 : 2);
            for (int k = 0; k < need(); k++) { bool on = wins[i] > k; double px = i == 0 ? x0 + bw + 14 + k * 22 : x0 - 14 - 16 - k * 22; g.rect(px, 24, 16, 16, on ? 1.0f : 0.2f, on ? 0.85f : 0.2f, on ? 0.1f : 0.2f, 1); } }
          char tb[16]; snprintf(tb, sizeof tb, "%d", (timer + 59) / 60); Text::draw(g, tb, W / 2, 10, 46, 1, 1, 1, 1, 1);
          std::string bn; if (introT < 60) bn = "ROUND " + std::to_string(roundNo); else if (introT < 100) bn = "FIGHT!";
          else if (pl[0].c.life <= 0 || pl[1].c.life <= 0) bn = (pl[0].c.life <= 0 && pl[1].c.life <= 0) ? "DOUBLE K.O." : "K.O."; else if (timeUp) bn = lastRoundWinner == -1 && pl[0].c.life == pl[1].c.life ? "EMPATE" : "TEMPO ESGOTADO";
          if (!bn.empty()) { double H = g.height(); g.rect(0, H * 0.36, W, 90, 0, 0, 0, 0.45f); Text::draw(g, bn, W / 2, H * 0.36 + 8, 70, 1, 0.9f, 0.2f, 1, 1); } }
    }
    double spriteW(Sff& s, int k) { return s.spr[s.source(k)].w; }
    void drawActors(Gfx& g, double S, double cx, double groundY, double cam) {
        auto drawChar = [&](Char& c, Sff& sff) {
            if (c.asp & 1) return; const Anim* an = c.curAnim(); if (!an || an->f.empty()) return; const AFrame& f = an->f[std::min<int>(c.animFrame, an->f.size() - 1)];
            int k = sff.find(f.g, f.n); if (k < 0) return; double sc = S * c.cd->xscale * c.drawScale;
            double px = cx + (c.x - cam + f.x * c.facing) * S, py = groundY + (c.y + f.y) * S; double scx = sc * c.drawSX, scy = sc * c.drawSY;
            int tr; double al; airTrans(f.trans, tr, al);
            if (c.ctrans == 3) tr = 0; else if (c.ctrans) { tr = c.ctrans; al = c.calpha; }
            g.rot = c.drawAng * 3.14159265 / 180.0 * (c.facing < 0 ? -1 : 1);
            if (c.pfxT != 0 && (c.pfxT > 0 || true)) { for (int q = 0; q < 3; q++) { g.fxMul[q] = c.pfxMul[q]; g.fxAdd[q] = c.pfxAdd[q] + (c.pfxPer > 0 ? c.pfxSinA[q] * (float)sin(c.time * 6.2831853 / c.pfxPer) : 0.f); } }
            g.sprite(sff, k, px, py, scx, scy, (c.facing < 0) != (f.flipH != 0), tr, al); g.fxReset();
        };
        // sombras simples
        for (int i = 0; i < 2; i++) { Char& c = pl[i].c; if (c.asp & 3) continue; g.rect(cx + (c.x - cam - 18) * S, groundY - 3 * S, 36 * S, 6 * S, 0, 0, 0, 0.3f); }
        // p2 atras de p1; helpers depois
        drawChar(pl[1].c, pl[1].sff); drawChar(pl[0].c, pl[0].sff);
        for (Char* c : w.ch) if (c->isHelper && !c->dead && fabs(c->x) < 5000) drawChar(*c, pl[c->slot].sff);
        std::vector<Explod*> eord; for (auto& e0 : w.explods) eord.push_back(&e0); std::stable_sort(eord.begin(), eord.end(), [](Explod* a, Explod* b) { return a->ontop != b->ontop ? !a->ontop : a->prio < b->prio; });
        for (Explod* ep : eord) { Explod& e = *ep;
            if (e.dead) continue; Sff& sff = e.fx ? fxSff : pl[e.owner->slot].sff; const AirMap& am = e.fx ? fxAir : e.owner->cd->air; auto it = am.find(e.anim); if (it == am.end() || it->second.f.empty()) continue;
            const AFrame& f = it->second.f[std::min<int>(e.frame, it->second.f.size() - 1)]; int k = sff.find(f.g, f.n); if (k < 0) continue;
            if (e.rpG >= 0 && !e.fx) { int pi = sff.palByKey(e.rpG, e.rpI); if (pi >= 0) k |= (pi + 1) << 20; }
            int tr; double fal; airTrans(f.trans, tr, fal); if (e.trans) { tr = e.trans; fal = 1.0; }
            double px = cx + (e.x - cam + f.x * e.facing) * S, py = groundY + (e.y + f.y) * S;
            g.rot = e.ang * 3.14159265 / 180.0 * (e.facing < 0 ? -1 : 1); g.sprite(sff, k, px, py, S * e.sx, S * e.sy, (e.facing < 0) != (f.flipH != 0), tr, e.alpha * fal); g.fxReset();
        }
    }
};

} // namespace mgn

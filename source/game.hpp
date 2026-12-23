// Jogo: carrega personagens/cenario, roda o motor e desenha via Gfx (independente de plataforma)
#pragma once
#include "lifebar.hpp"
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
    double boundHigh = 0, vFollow = 0, floorTension = 0; double boundL = -100, boundR = 100, leftBound = -1000, rightBound = 1000, zoffset = 200, p1x = -70, p2x = 70, screenL = 15, screenR = 15, tension = 50;
    double xscale = 1, yscale = 1; double bgscl = 1; /* hires = 1: fundo desenhado pela metade */ double shadowY = 0.2; int shadowR = 32, shadowG = 64, shadowB = 128, shadowI = 160;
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
        else if (s.name == "camera") { st.boundL = num(get("boundleft", "-100")); st.boundR = num(get("boundright", "100")); st.tension = num(get("tension", "50")); st.boundHigh = num(get("boundhigh", "0")); st.vFollow = num(get("verticalfollow", "0")); st.floorTension = num(get("floortension", "0")); }
        else if (s.name == "playerinfo") { st.p1x = num(get("p1startx", "-70")); st.p2x = num(get("p2startx", "70")); st.leftBound = num(get("leftbound", "-1000")); st.rightBound = num(get("rightbound", "1000")); }
        else if (s.name == "music") { st.bgm = get("bgmusic"); }
        else if (s.name == "shadow") { st.shadowI = (int)num(get("intensity", "128")); st.shadowY = num(get("yscale", "0.4")); }
        else if (s.name == "bound") { st.screenL = num(get("screenleft", "15")); st.screenR = num(get("screenright", "15")); }
        else if (s.name == "stageinfo") { st.bgscl = num(get("hires", "0")) != 0 ? 0.5 : 1.0; st.zoffset = num(get("zoffset", "200")); auto lc = nums(get("localcoord", "320,240")); if (lc.size() >= 2 && lc[0] > 0) { st.xscale = 320.0 / lc[0]; st.yscale = 240.0 / lc[1]; } }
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


struct Opts { int diff = 4, secs = 99, lifePct = 100, rounds = 2, sfx = 70, music = 55, lang = 0; }; // lang: 0 portugues, 1 ingles
inline Opts& gOpts() { static Opts o; return o; }
inline const char* tr(const char* pt, const char* en) { return gOpts().lang ? en : pt; }

struct Game {
    Lifebar lb; std::vector<int> icons[2]; int cmbHits[2] = {0, 0}, cmbAge[2] = {1000, 1000}, postT = 0, lastLv[2] = {0, 0}; // barra do fight.def
    int warmRound = -1; bool warmed = false;
    int fightAt() const { return lb.ok ? (int)lb.num("round", "callfight.time", 0, 60) : 60; }
    int ctrlAt() const { return fightAt() + (lb.ok ? (int)lb.num("round", "ctrl.time", 0, 30) : 30); } // tempos do fight.def
    int roundKind() const { return need() > 1 && wins[0] == need() - 1 && wins[1] == need() - 1 ? 0 : roundNo; } // 0 = round final
    void roundSound(const std::string& key) { if (!lb.ok) return; std::string v = lb.str("round", key); size_t c = v.find(','); if (c != std::string::npos) announce(atoi(v.c_str()), atoi(v.c_str() + c + 1)); }
    int mode = 0; // 0 normal, 1 treino, 2 watch (CPU x CPU)
    Player pl[2]; World w; Stage st; std::string log; double camX = 0, camY = 0; int koTimer = 0; int roundNo = 1; int wins[2] = {0, 0};
    bool winPose = false, introDone = false; int skipPrev = -1; int frame = 0; int timer = 99 * 60, introT = 0; bool timeUp = false, matchOver = false; int winner = -1; int lastRoundWinner = -1; int needWins = 0; int need() const { return needWins > 0 ? needWins : gOpts().rounds; }

    static void initChar(Char& c, CharData& cd, World& w, int slot, double x, int facing) {
        c.W = &w; c.cd = &cd; c.slot = slot; c.id = 56 + slot; /* PlayerID do MUGEN: P1 = 56, P2 = 57 */ c.x = x; c.y = 0; c.facing = facing; c.name = cd.name;
        c.life = c.lifemax = std::max(1, (int)c.constD("data.life", 1000) * gOpts().lifePct / 100); c.powermax = (int)c.constD("data.power", 3000);
        for (auto& f : c.hist) { f.mask = 0; f.facing = facing; }
        c.enter(0); c.ctrl = 1; w.ch.push_back(&c);
    }
    // equipe no modo Turns do MUGEN: um lutador por vez; quem cai da lugar ao proximo
    std::vector<std::string> team[2]; std::vector<int> teamPal[2]; int at[2] = {0, 0}; bool turns = false, swapped = false;
    bool nextFighter(int i) { // troca o lutador do lado i pelo proximo da equipe
        const std::string def = team[i][at[i]]; const int pn = at[i] < (int)teamPal[i].size() ? teamPal[i][at[i]] : 1; std::string err;
        pl[i].c = Char(); pl[i].cd = CharData(); pl[i].sff.~Sff(); new (&pl[i].sff) Sff(); // o App limpa o cache de texturas (swapped)
        if (!loadChar(def, pl[i].cd, &err) || !pl[i].sff.open(pl[i].cd.dir + pl[i].cd.sffFile)) { log += "turns: " + err + " " + def + "\n"; return false; }
        loadAssets(i, pn); swapped = true; return true;
    }
    void loadAssets(int i, int pn) { // paleta e sons do lutador
        if (pn > 0 && !pl[i].sff.loadInternal(pn, pn) && pl[i].sff.v1) for (auto& pf : pl[i].cd.palFiles) if (pf.first == pn) { if (!pl[i].sff.loadAct(pl[i].cd.dir + pf.second, pn)) pl[i].sff.loadAct(pl[i].cd.dir + lower(pf.second), pn); }
        std::string sp = pl[i].cd.dir + pl[i].cd.sndFile; if (!sndb[i].open(sp)) sndb[i].open(pl[i].cd.dir + lower(pl[i].cd.sndFile));
    }
    bool load(const std::string& p1def, const std::string& p2def, const std::string& stagedef, std::string& err, int pal1 = 0, int pal2 = 0) {
        if (!loadChar(p1def, pl[0].cd, &err)) return false; if (!loadChar(p2def, pl[1].cd, &err)) return false;
        for (int i = 0; i < 2; i++) { const std::string& d = i ? p2def : p1def; if (!pl[i].sff.open(pl[i].cd.dir + pl[i].cd.sffFile)) { err = "sff " + pl[i].cd.dir + pl[i].cd.sffFile; return false; } (void)d; }
        for (int i = 0; i < 2; i++) loadAssets(i, i ? pal2 : pal1); /* SFF v2: o .act nao vale, como no Ikemen */
        if (!commonSndPath().empty() && common.path != commonSndPath()) common.open(commonSndPath());
        if (!(lb.ok) && announcer.path != dataDir() + "fight.snd") announcer.open(dataDir() + "fight.snd"); // voz do narrador (fight.def)
        if (!dataDir().empty()) { std::string t; if (readFile(dataDir() + "fightfx.air", t)) fxAir = parseAir(t); fxSff.open(dataDir() + "fightfx.sff"); w.fxAir = &fxAir; }
        // a barra do pacote traz a propria voz do narrador, common.snd e fightfx
        if (!dataDir().empty() && lb.load(dataDir())) { std::string as = lb.file("snd", "fight.snd"), cs = lb.file("common.snd", "common.snd");
            if (announcer.path != as) announcer.open(as); if (common.path != cs) { SndBank probe; if (probe.open(cs)) common.open(cs); }
            std::string fa = lb.file("fightfx.air", "fightfx.air"), t; if (readFile(fa, t)) { fxAir = parseAir(t); fxSff.open(lb.file("fightfx.sff", "fightfx.sff")); w.fxAir = &fxAir; } }
        if (!loadStage(stagedef, st, &err)) return false;
        pl[1].ai = true; w.stageL = st.leftBound; w.stageR = st.rightBound; startRound(); return true;
    }
    bool fresh[2] = {false, false};
    void startRound() {
        for (int i = 0; i < 2; i++) {
            Char& c = pl[i].c; for (auto& cc : w.ch) (void)cc;
        }
        int keep[2] = {pl[0].c.power, pl[1].c.power}; const int keepLife[2] = {pl[0].c.life, pl[1].c.life}; bool newMatch = roundNo <= 1 && wins[0] + wins[1] == 0; lastLv[0] = lastLv[1] = 0; if (!newMatch) for (int i = 0; i < 2; i++) lastLv[i] = keep[i] / 1000; if (newMatch) { icons[0].clear(); icons[1].clear(); }
        lb.reset(); postT = 0; cmbHits[0] = cmbHits[1] = 0; cmbAge[0] = cmbAge[1] = 1000;
        w.ch.clear(); w.pool.clear(); w.explods.clear(); w.sounds.clear(); w.resetFx();
        for (int i = 0; i < 2; i++) { pl[i].c = Char(); initChar(pl[i].c, pl[i].cd, w, i, i ? st.p2x : st.p1x, i ? -1 : 1); if (!newMatch) pl[i].c.power = std::min(pl[i].c.powermax, keep[i]); /* o poder passa de um round para o outro, como no MUGEN */
            if (turns && !newMatch && !fresh[i]) pl[i].c.life = std::max(1, std::min(pl[i].c.lifemax, keepLife[i])); /* Turns: quem venceu continua com a vida que sobrou */ }
        camX = 0; camY = 0; w.scrL = -160; w.scrR = 160; koTimer = 0; timer = (gOpts().secs > 0 ? gOpts().secs : 99) * 60; introT = 0; timeUp = false; winPose = false; introDone = false; annT = 0; skipPrev = -1; // -1: botao ja segurado ao entrar nao pula
        for (int i = 0; i < 2; i++) if (mode == 0 || mode == 2) if ((!turns || newMatch || fresh[i]) && pl[i].cd.states.count(190)) pl[i].c.enter(190);
        fresh[0] = fresh[1] = false;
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
    SndBank sndb[2], common, announcer; int annT = 0; Mixer* mixer = nullptr; static std::string& commonSndPath() { static std::string s; return s; }
    static std::string& musicRoot() { static std::string s; return s; }
    void startMusic() { if (!mixer) return; mixer->stopMusic(); if (st.bgm.empty()) return; std::string p = st.bgm; for (auto& ch : p) if (ch == '\\') ch = '/'; mixer->playMusic(musicRoot() + p); }
    void announce(int g, int n) { if (!mixer) return; std::shared_ptr<Clip> c = announcer.get(g, n); if (c) mixer->play(c, 1.0f); }
    void dispatchSounds() {
        for (auto& s : w.sounds) { if (!mixer) break; if (s.group == -1) { mixer->stop(s.chan); continue; }
            if (s.group == -2) { std::string v = lb.str("powerbar", "level" + std::to_string(s.no) + ".snd"); size_t cm = v.find(','); if (cm != std::string::npos) announce(atoi(v.c_str()), atoi(v.c_str() + cm + 1)); continue; } /* som de nivel de poder */ std::shared_ptr<Clip> c = s.common ? common.get(s.group, s.no) : (s.slot >= 0 && s.slot < 2 ? sndb[s.slot].get(s.group, s.no) : nullptr); if (c) mixer->play(c, s.vol, s.chan); }
        w.sounds.clear();
    }
    void update(int m1, int m2 = -1) { updateCore(m1, m2); dispatchSounds(); }
    void skipIntro() {
        introT = 100000; w.explods.clear(); w.sounds.clear(); if (mixer) mixer->stopSfx();
        for (auto* h : w.ch) if (h->isHelper) h->dead = true; // clones/efeitos criados so para a intro
        for (int i = 0; i < 2; i++) { Char& c = pl[i].c; c.x = i ? st.p2x : st.p1x; c.y = 0; c.vx = c.vy = 0; c.facing = i ? -1 : 1; c.asp = 0; c.changeState(0); c.changed = false; c.ctrl = 0; c.inRaw = 0; }
    }
    void updateCore(int m1, int m2) {
        frame++; if (matchOver) return;
        if (mode == 2) { pl[0].ai = true; aiThink(pl[0], pl[1]); } else pl[0].mask = m1;
        if (mode == 1) { pl[1].ai = false; pl[1].mask = 0; } else if (m2 >= 0 && mode != 2) { pl[1].ai = false; pl[1].mask = m2; } else { pl[1].ai = true; aiThink(pl[1], pl[0]); }
        // como no MUGEN: qualquer botao pula a introducao
        { int b = (m1 | std::max(m2, 0)) & (K_A | K_B | K_C | K_X | K_Y | K_Z | K_S); if (annT == 0 && introT >= 10 && introT < 100000 && (b & ~skipPrev)) skipIntro(); skipPrev = b; }
        bool inIntro = annT == 0 && (introT < 30 || (introT < 1800 && ((pl[0].c.asp | pl[1].c.asp) & 4)) || (introT < 300 && ((pl[0].c.stateno >= 190 && pl[0].c.stateno <= 199) || (pl[1].c.stateno >= 190 && pl[1].c.stateno <= 199))));
        w.roundstate = inIntro || annT < ctrlAt() ? 1 : 2;
        if (inIntro) { introT++; for (int i = 0; i < 2; i++) { Char& c = pl[i].c; bool menuIntro = c.stateno >= 190 && c.stateno <= 199 && introT > 90 && (introT % 20) < 3; c.inRaw = pl[i].ai ? (menuIntro ? K_S : 0) : pl[i].mask; } /* a intro le os botoes (ex.: escolha de cor); a CPU confirma sozinha com s */ w.step(); return; }
        if (annT < ctrlAt()) { // tempos do fight.def: ROUND N (60), FIGHT, controle 30 depois
            if (annT == 0) { if (lb.ok) roundSound(roundKind() == 0 ? std::string("round.final.snd") : "round" + std::to_string(roundNo) + ".snd"); else if (roundNo <= 3) announce(0, roundNo); } else if (annT == fightAt()) { if (lb.ok) roundSound("fight.snd"); else announce(1, 0); }
            annT++; for (int i = 0; i < 2; i++) { Char& c = pl[i].c; if (c.stateno >= 190 && c.stateno <= 199) { c.changeState(0); c.changed = false; } c.ctrl = 0; c.inRaw = 0; } w.step(); return; }
        if (!introDone) for (int i = 0; i < 2; i++) pl[i].c.ctrl = 1;
        introDone = true;
        if (mode == 1) { for (int i = 0; i < 2; i++) { Char& c = pl[i].c; if (c.life < c.lifemax / 5) c.life = c.lifemax; if (c.power < 1000) c.power = c.powermax; } }
        for (int i = 0; i < 2; i++) pl[i].c.inRaw = pl[i].mask;
        bool ko = pl[0].c.life <= 0 || pl[1].c.life <= 0;
        if (!ko && !timeUp && mode != 1 && w.pauseT == 0 && gOpts().secs > 0 && --timer <= 0) { timer = 0; timeUp = true; }
        if (ko || timeUp) { koTimer++; if (koTimer == 1) { bool a = pl[0].c.life <= 0, b = pl[1].c.life <= 0; if (lb.ok) roundSound(ko ? (a && b ? "dko.snd" : "ko.snd") : "to.snd"); else announce(2, a && b ? 1 : (ko ? 0 : 2)); for (int i = 0; i < 2; i++) if (pl[i].c.life <= 0) w.sounds.push_back({w.tick, i, 11, 0, false, 1.0f}); /* grito de K.O. do personagem (11,0) */ } if (koTimer == 70 && !winPose) { winPose = true; int l0 = pl[0].c.life, l1 = pl[1].c.life; int rw = l0 > l1 ? 0 : (l1 > l0 ? 1 : -1); if (rw >= 0 && pl[rw].cd.states.count(180)) { pl[rw].c.enter(180); pl[rw].c.ctrl = 0; } } if (timeUp && !ko) pl[0].c.inRaw = pl[1].c.inRaw = 0; if (ko) pl[0].c.inRaw = pl[1].c.inRaw = 0;
            if (koTimer > 200) {
                int l0 = pl[0].c.life, l1 = pl[1].c.life; int rw = l0 > l1 ? 0 : (l1 > l0 ? 1 : -1); lastRoundWinner = rw; if (rw >= 0) { wins[rw]++; int kind = (timeUp && l0 > 0 && l1 > 0) ? 5 : pl[1 - rw].c.koType; if (pl[rw].c.life >= pl[rw].c.lifemax) kind |= 16; icons[rw].push_back(kind); }
                if (turns) { // sai quem perdeu (os dois num empate); acaba quando uma equipe fica sem lutadores
                    const bool out[2] = {rw != 0, rw != 1}; const bool end0 = out[0] && at[0] + 1 >= (int)team[0].size(), end1 = out[1] && at[1] + 1 >= (int)team[1].size();
                    if (end0 != end1) { matchOver = true; winner = end0 ? 1 : 0; return; }
                    if (!end0) for (int i = 0; i < 2; i++) if (out[i]) { at[i]++; fresh[i] = nextFighter(i); if (!fresh[i]) { matchOver = true; winner = 1 - i; return; } }
                    if (end0 && end1) fresh[0] = fresh[1] = true; // os ultimos caem juntos: o round e repetido
                    warmed = false; }
                else if (wins[0] >= need() || wins[1] >= need()) { matchOver = true; winner = wins[0] >= need() ? 0 : 1; return; }
                roundNo++; startRound(); return; } }
        w.step(); if (w.shakeT > 0) w.shakeT--;
        postT++;
        { LbState ls = lbState(); bool bh[2] = {pl[0].c.movetype == MT_H, pl[1].c.movetype == MT_H}; lb.tick(ls, bh);
          for (int i = 0; i < 2; i++) { Char& d = pl[i].c; int a = 1 - i; if (d.comboAge == 0 && d.combo >= 2) { cmbHits[a] = d.combo; cmbAge[a] = 0; } else if (cmbAge[a] < 1000) cmbAge[a]++; d.comboAge = 1; if (d.movetype != MT_H) d.combo = 0; }
          for (int i = 0; i < 2; i++) { int lv = pl[i].c.power / 1000; if (lv > lastLv[i] && mixer) w.sounds.push_back({w.tick, i, -2, lv, true, 1.0f}); lastLv[i] = lv; } }
        // camera
        double mid = (pl[0].c.x + pl[1].c.x) / 2; double lo = st.boundL, hi = st.boundR; camX = std::max(lo, std::min(hi, mid));
        { double top = std::min(0.0, std::min(pl[0].c.y, pl[1].c.y) + st.floorTension * st.yscale); double ty = std::max(st.boundHigh * st.yscale, top * st.vFollow); camY += (ty - camY) * 0.2; } w.scrL = camX - 160; w.scrR = camX + 160;
        // jogadores presos a tela
        double l = camX - 160 + st.screenL, r = camX + 160 - st.screenR; w.limL = l; w.limR = r;
        for (int i = 0; i < 2; i++) { Char& c = pl[i].c; if (!c.noBound) { if (c.x < l) c.x = l; if (c.x > r) c.x = r; } }
        if (w.pauseT > 0) return;
        for (auto& b : st.bgs) { b.offx += b.velx; b.offy += b.vely; if (b.anim) { auto it = st.air.find(b.action); if (it != st.air.end() && !it->second.f.empty()) { const Anim& a = it->second; b.animT++; if (a.f[b.animFrame].time > 0 && b.animT >= a.f[b.animFrame].time) { b.animT = 0; b.animFrame++; if (b.animFrame >= (int)a.f.size()) b.animFrame = std::min(a.loopstart, (int)a.f.size() - 1); } } } }
    }

    LbState lbState() {
        LbState s; for (int i = 0; i < 2; i++) { Char& c = pl[i].c; s.life[i] = c.life; s.lifemax[i] = c.lifemax; s.power[i] = c.power; s.powermax[i] = c.powermax; s.name[i] = pl[i].cd.displayName.empty() ? pl[i].cd.name : pl[i].cd.displayName; s.face[i] = &pl[i].sff; s.lcw[i] = pl[i].cd.lcw; } return s;
    }
    // decodifica as animacoes de tela cheia antes de precisar delas
    void warmLifebar(Gfx& g) {
        if (!warmed) { warmed = true; lb.prewarm(g, "fight.anim"); lb.prewarm(g, "ko.anim"); lb.prewarm(g, "dko.anim"); lb.prewarm(g, "to.anim"); lb.prewarm(g, "round.final.anim");
            for (int r = 1; r <= 5; r++) lb.prewarm(g, "round" + std::to_string(r) + ".anim"); // no carregamento, nao no meio da partida
            for (int i = 0; i < 2; i++) { int left = 250; // poses, andar e golpes basicos prontos antes da luta: sem travadas na primeira vez
                for (auto& a : pl[i].cd.air) { if (a.first >= 1000 || left <= 0) break; for (auto& f : a.second.f) { int k = pl[i].sff.find(f.g, f.n); if (k >= 0 && left > 0) { g.prewarm(pl[i].sff, k); left--; } } } } }
        if (warmRound != roundNo) { warmRound = roundNo; lb.prewarm(g, roundKind() == 0 ? std::string("round.final.anim") : "round" + std::to_string(roundNo) + ".anim"); }
    }
    bool barsOff = false; // AssertSpecial nobardisplay
    void drawLifebar(Gfx& g) {
        warmLifebar(g); if (!barsOff) { lb.draw(g, lbState()); lb.drawTime(g, gOpts().secs > 0 ? (timer + 59) / 60 : -1);
        for (int i = 0; i < 2; i++) { lb.drawWins(g, i, icons[i]); lb.drawCombo(g, i, cmbHits[i], cmbAge[i]); } }
        bool ko = pl[0].c.life <= 0 || pl[1].c.life <= 0; int fa = fightAt(), fightT = introDone ? ctrlAt() - fa + postT : annT - fa;
        int fl = lb.has("round", "fight.anim") ? lb.animLen((int)lb.num("round", "fight.anim")) : 40;
        if (!introDone && annT >= 1 && annT <= fa) lb.announceRound(g, "round", annT - 1, std::to_string(roundNo), roundKind());
        else if (!ko && !timeUp && fightT >= 0 && fightT < fl && (introDone || annT > fa)) lb.announceRound(g, "fight", fightT);
        if (ko || timeUp) {
            int l0 = pl[0].c.life, l1 = pl[1].c.life; int rw = l0 > l1 ? 0 : (l1 > l0 ? 1 : -1);
            if (koTimer < 100) lb.announceRound(g, ko ? (l0 <= 0 && l1 <= 0 ? "dko" : "ko") : "to", std::max(0, koTimer - 1));
            else if (rw >= 0) lb.announceRound(g, "win", koTimer - 100, pl[rw].cd.displayName.empty() ? pl[rw].cd.name : pl[rw].cd.displayName);
            else lb.announceRound(g, "draw", koTimer - 100);
        }
    }

    // ---------- desenho
    void drawSpr(Gfx& g, Sff& sff, int gp, int n, double wx, double wy, double scale, double px, double py, int face, int fh, int trans, double alpha, double sc2 = 1.0) {
        int k = sff.find(gp, n); if (k < 0) return; (void)wx; (void)wy;
        g.sprite(sff, k, px, py, scale * sc2, scale * sc2, (face < 0) != (fh != 0), trans, alpha);
    }
    // Decodifica um quadro por vez dos proximos quadros de efeitos e golpes, antes de aparecerem (evita engasgo nos especiais)
    void warmAhead(Gfx& g) {
        auto frameKey = [](Sff& sff, const AFrame& f) { return sff.find(f.g, f.n); };
        for (auto& e : w.explods) { if (e.dead || e.fx || !e.owner) continue; const AirMap& am = e.owner->cd->air; auto it = am.find(e.anim); if (it == am.end() || it->second.f.empty()) continue;
            Sff& sff = pl[e.owner->slot].sff; const int n = (int)it->second.f.size(); const Char* r = e.owner->root ? e.owner->root : e.owner;
            for (int i = 1; i <= 12; i++) { int k = frameKey(sff, it->second.f[(e.frame + i) % n]); if (k < 0) continue;
                if (e.rpG >= 0) { int pi = sff.palByKey(e.rpG, e.rpI); if (pi >= 0) k |= (pi + 1) << 20; } else k = sff.remapped(k, r->rmG, r->rmI);
                if (!g.ready(sff, k)) { g.prewarm(sff, k); return; } } }
        for (Char* c : w.ch) { if (c->dead) continue; const Anim* an = c->curAnim(); if (!an || an->f.empty()) continue; Sff& sff = pl[c->slot].sff; const int n = (int)an->f.size(); const Char& rr = c->root ? *c->root : *c;
            for (int i = 1; i <= 8; i++) { const AFrame& f = an->f[(c->animFrame + i) % n]; int k = frameKey(sff, f); if (k < 0) continue;
                int k1 = sff.remappedPal(k, c->rsG, c->rsI, c->rdG, c->rdI); k = k1 != k ? k1 : sff.remapped(k, rr.rmG, rr.rmI);
                if (!g.ready(sff, k)) { g.prewarm(sff, k); return; } } }
    }
    void render(Gfx& g) {
        warmAhead(g);
        const double S = g.height() / 240.0; // pixels por unidade logica
        double cx = g.width() / 2.0; // tela larga: centro x
        double shY = 0; if (w.shakeT > 0) { double o = w.shakeAmp * S * sin((w.shakeT * w.shakeFreq + w.shakePh) * 3.14159265 / 180.0 * 6.0); if (w.shakeAmp < 0) shY = o; else cx += o; }
        auto sx = [&](double x) { return cx + (x - 0) * S; };
        double groundY = st.zoffset * S + shY;
        // fundo (camada 0..)
        int gasp = 0; for (Char* x : w.ch) if (!x->dead) gasp |= x->asp; // AssertSpecial vale para a tela toda (inclusive dos helpers)
        // controller Zoom: amplia cenario e lutadores (a barra de vida fica como esta)
        double zm = w.zoomOn ? std::max(1.0, std::min(2.5, w.zoomS)) : 1.0;
        ZoomGfx zoomed(g, zm, std::max(0.0, std::min((double)g.width(), cx + w.zoomX * S)), std::max(0.0, std::min((double)g.height(), groundY - camY * S + w.zoomY * S)));
        { Gfx& out = g; Gfx& g = zm > 1.0 ? (Gfx&)zoomed : out; screenGfx = &out;
        auto bgFx = [&]() { if (w.bgT == 0) return; for (int q = 0; q < 3; q++) { g.fxMul[q] = w.bgMul[q]; g.fxAdd[q] = w.bgAdd[q] + (w.bgPer > 0 ? w.bgSin[q] * (float)sin(frame * 6.2831853 / w.bgPer) : 0.f); } };
        auto envRect = [&]() { g.rect(0, 0, g.width(), g.height(), w.envCol[0] / 255.f, w.envCol[1] / 255.f, w.envCol[2] / 255.f, 1); };
        if (gasp & 32) g.rect(0, 0, g.width(), g.height(), 0, 0, 0, 1);
        bgFx();
        for (int pass = 0; pass < 2; pass++) {
            if (pass == 1) { g.fxReset(); if (w.envT != 0 && w.envUnder) envRect(); if (w.pauseT > 0 && w.pauseDark) g.rect(0, 0, g.width(), g.height(), 0, 0, 0, 0.65f); drawActors(g, S, cx, groundY - camY * S, camX); bgFx(); }
            for (auto& b : st.bgs) {
                if ((pass == 0) != (b.layer <= 0)) continue;
                if (gasp & (pass == 0 ? 32 : 64)) continue;
                int gp = b.g, n = b.n; int k = -1; int btr = b.trans; double bal = b.alpha, fox = 0, foy = 0;
                if (b.anim) { auto it = st.air.find(b.action); if (it == st.air.end() || it->second.f.empty()) continue; auto& f = it->second.f[std::min<int>(b.animFrame, it->second.f.size() - 1)]; gp = f.g; n = f.n; fox = f.x; foy = f.y;
                    if (!f.trans.empty()) { airTrans(f.trans, btr, bal); } } // o "A" do quadro tambem vale no fundo
                k = st.sff.find(gp, n); if (k < 0) continue;
                // MUGEN: origem do fundo = topo no centro da tela
                const double H = st.bgscl;
                double bx = b.sx - camX * b.dx + b.offx + fox, by = b.sy - camY * b.dy + b.offy + foy;
                double X = cx + bx * H * S * st.xscale, Y = shY + by * H * S * st.yscale;
                double sc = S * st.xscale * H, scy = S * st.yscale * H; double w = spriteW(st.sff, k) * sc, hgt = st.sff.spr[st.sff.source(k)].h * scy;
                double px = w + b.spacex * sc, py = hgt + b.spacey * scy;
                double x0 = X, y0 = Y; int nx = 1, ny = 1;
                if (b.tilex != 0 && px > 1) { x0 = fmod(X, px); while (x0 > -px) x0 -= px; nx = (int)((g.width() - x0) / px) + 3; }
                if (b.tiley != 0 && py > 1) { y0 = fmod(Y, py); while (y0 > -py) y0 -= py; ny = (int)((g.height() - y0) / py) + 3; }
                for (int iy = 0; iy < ny; iy++) for (int ix = 0; ix < nx; ix++) g.sprite(st.sff, k, x0 + ix * px, y0 + iy * py, sc, scy, false, btr, bal);
            }
        }
        g.fxReset(); if (w.envT != 0 && !w.envUnder) envRect();
        out.fxReset(); out.clipL = out.clipT = -1e9; out.clipR = out.clipB = 1e9; }
        // HUD: a barra do proprio pacote (fight.def); sem ela, uma barra simples
        barsOff = (gasp & 8) != 0; if (barsOff && !lb.ok) {} else if (lb.ok) drawLifebar(g); else
        { double W = g.width(); double bw = W * 0.40;
          for (int i = 0; i < 2; i++) { Char& c = pl[i].c; double x0 = i == 0 ? W * 0.04 : W * 0.96 - bw; double fr = std::max(0.0, std::min(1.0, c.life / (double)c.lifemax));
            g.rect(x0 - 4, 16, bw + 8, 30, 0, 0, 0, 0.75f); g.rect(x0, 20, bw, 22, 0.35f, 0.04f, 0.04f, 1);
            g.rect(i == 0 ? x0 + bw * (1 - fr) : x0, 20, bw * fr, 22, 0.98f, fr > 0.3 ? 0.82f : 0.35f, 0.1f, 1);
            g.rect(i == 0 ? x0 + bw * (1 - fr) : x0, 20, bw * fr, 7, 1, 1, 0.75f, 0.35f);
            double pf = std::min(1.0, c.power / (double)std::max(1, c.powermax)); g.rect(x0, 50, bw * 0.55 * pf, 8, 0.2f, 0.65f, 1.0f, 1);
            Text::draw(g, pl[i].cd.displayName.empty() ? pl[i].cd.name : pl[i].cd.displayName, i == 0 ? x0 : x0 + bw, 62, 24, 1, 1, 1, 1, i == 0 ? 0 : 2);
            for (int k = 0; k < need(); k++) { bool on = wins[i] > k; double px = i == 0 ? x0 + bw + 14 + k * 22 : x0 - 14 - 16 - k * 22; g.rect(px, 24, 16, 16, on ? 1.0f : 0.2f, on ? 0.85f : 0.2f, on ? 0.1f : 0.2f, 1); } }
          char tb[16]; if (gOpts().secs > 0) snprintf(tb, sizeof tb, "%d", (timer + 59) / 60); else snprintf(tb, sizeof tb, "--"); /* sem limite: nao mostra um numero parado */ Text::draw(g, tb, W / 2, 10, 46, 1, 1, 1, 1, 1);
          std::string bn; if (!introDone) { if (annT > 0 && annT <= 60) bn = "ROUND " + std::to_string(roundNo); else if (annT > 60) bn = "FIGHT!"; }
          else if (pl[0].c.life <= 0 || pl[1].c.life <= 0) bn = (pl[0].c.life <= 0 && pl[1].c.life <= 0) ? "DOUBLE K.O." : "K.O."; else if (timeUp) bn = lastRoundWinner == -1 && pl[0].c.life == pl[1].c.life ? tr("EMPATE", "DRAW") : tr("TEMPO ESGOTADO", "TIME UP");
          if (!bn.empty()) { double H = g.height(); g.rect(0, H * 0.36, W, 90, 0, 0, 0, 0.45f); Text::draw(g, bn, W / 2, H * 0.36 + 8, 70, 1, 0.9f, 0.2f, 1, 1); } }
    }
    double spriteW(Sff& s, int k) { return s.spr[s.source(k)].w; }
    // Tela larga: fundos de especial feitos para 4:3 (320 de largura) que nao alcancam as bordas sao esticados na horizontal
    static void fillWide(Gfx& g, const Sff& sff, int k, double S, double& px, double& sx, double sy, bool flip, bool backdrop = false) {
        k &= 0xFFFFF; if (k < 0 || k >= (int)sff.spr.size() || g.rot != 0) return; const SprNode& s = sff.spr[k];
        double W = g.width(), ax = std::fabs(sx), w = s.w * ax, h = s.h * std::fabs(sy); if (w < 315 * S || h < 150 * S) return;
        double L = px - (flip ? s.w - s.x : s.x) * ax, R = L + w;
        if (L > W * (backdrop ? 0.5 : 0.35) || R < W * (backdrop ? 0.5 : 0.65)) return; /* fundo que rola: basta passar pelo meio */ double nl = std::min(L, 0.0), nr = std::max(R, W); if (nl == L && nr == R) return;
        double f = (nr - nl) / (R - L); sx *= f; px = nl + (px - L) * f;
    }
    Gfx* screenGfx = nullptr; // sem o Zoom: imagens presas na tela
    void drawActors(Gfx& g, double S, double cx, double groundY, double cam) {
        auto drawChar = [&](Char& c, Sff& sff) {
            if (c.asp & 1) return; const Anim* an = c.curAnim(); if (!an || an->f.empty()) return; const AFrame& f = an->f[std::min<int>(c.animFrame, an->f.size() - 1)];
            int k = sff.find(f.g, f.n); if (k < 0) return; double sc = S * c.scaleX() * c.drawScale, syc = S * c.scaleY() * c.drawScale;
            const Char& rr = c.root ? *c.root : c; int k1 = sff.remappedPal(k, c.rsG, c.rsI, c.rdG, c.rdI); k = k1 != k ? k1 : sff.remapped(k, rr.rmG, rr.rmI);
            /* o deslocamento do quadro encolhe/aumenta junto com o desenho, como no MUGEN */ const double ox = f.x * c.scaleX() * c.drawScale * c.drawSX, oy = f.y * c.scaleY() * c.drawScale * c.drawSY;
            double px = cx + (c.x + c.offX * c.facing - cam + ox * c.facing) * S, py = groundY + (c.y + c.offY + oy) * S; double scx = sc * c.drawSX, scy = syc * c.drawSY;
            int tr; double al; airTrans(f.trans, tr, al);
            if (c.ctrans == 3) tr = 0; else if (c.ctrans) { tr = c.ctrans; al = c.calpha; }
            // rastro: copias antigas, da mais velha para a mais nova
            for (int i = ((int)c.aiHist.size() / c.aiFgap) * c.aiFgap - 1; i >= c.aiFgap - 1; i -= c.aiFgap) {
                const AiFrame& h = c.aiHist[i]; int hk = sff.find(h.g, h.n); if (hk < 0) continue;
                for (int q = 0; q < 3; q++) { float a = c.aiAdd[q], m = c.aiMul[q]; for (int j = 0; j < i / c.aiFgap; j++) { a = (a + c.aiStepA[q]) * c.aiStepM[q]; m *= c.aiStepM[q]; } g.fxAdd[q] = a; g.fxMul[q] = m; }
                g.rot = h.ang * 3.14159265 / 180.0;
                g.sprite(sff, hk, cx + (h.x - cam) * S, groundY + h.y * S, S * c.scaleX() * h.sx, S * c.scaleY() * h.sy, h.flip, c.aiTrans, c.aiTrans == 0 ? 0.7 : 1.0);
                g.fxReset();
            }
            g.rot = c.drawAng * 3.14159265 / 180.0 * (c.facing < 0 ? -1 : 1);
            if (c.pfxT != 0 && (c.pfxT > 0 || true)) { for (int q = 0; q < 3; q++) { g.fxMul[q] = c.pfxMul[q]; g.fxAdd[q] = c.pfxAdd[q] + (c.pfxPer > 0 ? c.pfxSinA[q] * (float)sin(c.time * 6.2831853 / c.pfxPer) : 0.f); } }
            if (c.root) fillWide(g, sff, k, S, px, scx, scy, (c.facing < 0) != (f.flipH != 0));
            g.sprite(sff, k, px, py, scx, scy, (c.facing < 0) != (f.flipH != 0), tr, al); g.fxReset();
        };
        // sombra: silhueta do sprite achatada e espelhada no chao, como no MUGEN
        if (st.shadowI > 0 && st.shadowY != 0) for (int i = 0; i < 2; i++) {
            Char& c = pl[i].c; if (c.asp & 3) continue; const Anim* an = c.curAnim(); if (!an || an->f.empty()) continue; const AFrame& f = an->f[std::min<int>(c.animFrame, an->f.size() - 1)];
            int k = pl[i].sff.find(f.g, f.n); if (k < 0) continue; double sc = S * c.cd->xscale * c.drawScale, ys = std::fabs(st.shadowY);
            for (int q = 0; q < 3; q++) { g.fxMul[q] = 0; g.fxAdd[q] = 0; }
            g.sprite(pl[i].sff, k, cx + (c.x - cam + f.x * c.scaleX() * c.drawScale * c.drawSX * c.facing) * S, groundY - (c.y + f.y * c.scaleY() * c.drawScale * c.drawSY) * ys * S, sc * c.drawSX, -sc * c.drawSY * ys, (c.facing < 0) != (f.flipH != 0), 0, std::min(1.0, st.shadowI / 255.0) * 0.7); g.fxReset();
        }
        // ordem por sprpriority (personagens, helpers e explods juntos), como no MUGEN; ontop por cima de tudo
        struct It { int top, prio, seq; Char* c; Sff* sff; Explod* e; }; std::vector<It> ord; int seq = 0;
        ord.push_back({0, pl[1].c.sprPri, seq++, &pl[1].c, &pl[1].sff, nullptr}); ord.push_back({0, pl[0].c.sprPri, seq++, &pl[0].c, &pl[0].sff, nullptr});
        for (Char* c : w.ch) if (c->isHelper && !c->dead && (c->born || c->isProj) && fabs(c->x) < 5000) ord.push_back({0, c->sprPri, seq++, c, &pl[c->slot].sff, nullptr});
        for (auto& e0 : w.explods) ord.push_back({e0.ontop ? 1 : 0, e0.prio, seq++, nullptr, nullptr, &e0});
        std::stable_sort(ord.begin(), ord.end(), [](const It& a, const It& b) { return a.top != b.top ? a.top < b.top : (a.prio != b.prio ? a.prio < b.prio : a.seq < b.seq); });
        for (It& it0 : ord) { if (it0.c) { drawChar(*it0.c, *it0.sff); continue; } Explod& e = *it0.e;
            if (e.dead) continue; Sff& sff = e.fx ? fxSff : pl[e.owner->slot].sff; const AirMap& am = e.fx ? fxAir : e.owner->cd->air; auto it = am.find(e.anim); if (it == am.end() || it->second.f.empty()) continue;
            const AFrame& f = it->second.f[std::min<int>(e.frame, it->second.f.size() - 1)]; int k = sff.find(f.g, f.n); if (k < 0) continue;
            if (e.rpG >= 0 && !e.fx) { int pi = sff.palByKey(e.rpG, e.rpI); if (pi >= 0) k |= (pi + 1) << 20; }
            else if (!e.fx && e.owner) { const Char* r = e.owner->root ? e.owner->root : e.owner; k = sff.remapped(k, r->rmG, r->rmI); }
            int tr; double fal; airTrans(f.trans, tr, fal); if (e.trans) { tr = e.trans; fal = 1.0; }
            double px = cx + (e.x - (e.scr ? 160 : cam) + f.x * e.sx * e.facing) * S, py = (e.scr ? 0 : groundY) + (e.y + f.y * e.sy) * S;
            Gfx& eg = e.scr && screenGfx ? *screenGfx : g; /* presas na tela: o Zoom nao amplia */ eg.rot = e.ang * 3.14159265 / 180.0 * (e.facing < 0 ? -1 : 1); double esx = S * e.sx; fillWide(eg, sff, k, S, px, esx, S * e.sy, (e.facing < 0) != (f.flipH != 0), e.scr && e.prio < 0); eg.sprite(sff, k, px, py, esx, S * e.sy, (e.facing < 0) != (f.flipH != 0), tr, e.alpha * fal); eg.fxReset(); g.fxReset();
        }
    }
};

} // namespace mgn

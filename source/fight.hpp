#include <map>
// Motor de luta MUGEN: personagem, gatilhos, controladores, golpes, mundo (C++17)
#pragma once
#include <deque>
#include <memory>
#include "data.hpp"
#include <array>
#include <cstdio>

namespace mgn {

enum ST { ST_S = 0, ST_C = 1, ST_A = 2, ST_L = 3 };
enum MT { MT_I = 0, MT_A = 1, MT_H = 2 };
enum PH { PH_N = 0, PH_S = 1, PH_C = 2, PH_A = 3 };

inline std::string symText(const Node* n);
struct Char; struct World;

struct HitDef {
    bool active = false;
    int attState = 0;          // bits: 1=S 2=C 4=A
    int attType = 0;           // 1=N 2=S 4=H ; classe: 1=A(attack) 2=T 4=P  (bits separados abaixo)
    int attClass = 0; int pairs = 0; int p1spr = 1, p2spr = 0; // pairs: 9 bits (N,S,H) x (A,T,P)
    std::string hitflag = "maf", guardflag = "";
    int dmgHit = 0, dmgGuard = 0; int hsG = 5, hsN = 0, gsG = 6, gsN = 0; bool hsC = true, gsC = true; int sparkN = -1, gSparkN = -1; bool sparkC = true, gSparkC = true; double sparkX = 0, sparkY = 0;
    int p1pause = 0, p2shake = 0, gp1 = 0, gp2 = 0;
    int animtype = 0, gType = 1, aType = 1;
    int slide = 0, gHitTime = 0, gGuardTime = 0, aHitTime = 20;
    double gvx = 0, gvy = 0, avx = 0, avy = 0, gcvx = 0;
    double gGuardVx = 0, aGuardVx = 0;
    int fall = 0; double fallXvel = -1e9, fallYvel = -4.5; int fallRecover = 1, fallRecoverTime = 4; int fallDamage = 0;
    double yaccel = 0.35; int ctrltime = 0, gGuardCtrl = 0;
    int p1stateno = -1, p2stateno = -1; int p2facing = 0;
    int numHits = 1, hitAdd = 1 /* quanto soma no combo ("numhits") */; int id = 0, chainid = -1; int givePowerHit = 0, givePowerGuard = 0, getPowerHit = 0, getPowerGuard = 0;
    int hitsDone = 0; double guardDist = 0; int kill = 1, guardKill = 1;
    int esT = 0, esF = 60, fsT = 0, fsF = 60; double esA = -4, esP = 0, fsA = -4, fsP = 0; // envshake do golpe e da queda
};

struct GetHit {
    int fsT = 0, fsF = 60; double fsA = -4, fsP = 0; // fall.envshake
    int damage = 0, hitshake = 0, hittime = 0, slidetime = 0, ctrltime = 0, animtype = 0, groundtype = 1, airtype = 1;
    double xvel = 0, yvel = 0, yaccel = 0.35; int hitid = 0, chainid = -1, guarded = 0, fall = 0;
    double fallXvel = 0, fallYvel = -4.5; int fallRecover = 1, fallRecoverTime = 4; int isbound = 0; int fallDamage = 0;
};

struct Hist { int mask = 0; int facing = 1; };

// rastro (AfterImage): uma copia do quadro desenhado
struct AiFrame { int g, n; double x, y, sx, sy, ang; bool flip; };

struct Char {
    bool born = false; // helper so aparece depois do primeiro tick
    int aiT = 0, aiLen = 20, aiGap = 1, aiFgap = 4, aiTrans = 0, aiCount = 0; float aiAdd[3] = {0, 0, 0}, aiMul[3] = {1, 1, 1}, aiStepA[3] = {0, 0, 0}, aiStepM[3] = {1, 1, 1}; std::deque<AiFrame> aiHist;
    void recordAfterImage();
    World* W = nullptr; const CharData* cd = nullptr; int slot = 0; int id = 0;
    // estado
    int stateno = 0, prevstateno = 0, time = 0; int ctrl = 1;
    int statetype = ST_S, movetype = MT_I, physics = PH_S;
    double x = 0, y = 0, vx = 0, vy = 0; int facing = 1;
    int life = 1000, lifemax = 1000, power = 0, powermax = 3000;
    int anim = 0, animFrame = 0, animFTime = 0, animT = 0; // animT: ticks desde o inicio
    int vars[60] = {0}, sysvars[5] = {0}; double fvars[40] = {0}, sysfvars[5] = {0};
    int hitpause = 0; int hitshakeLeft = 0; int hitTimeLeft = 0; int pauseMove = 0;
    HitDef hd; GetHit gh; int moveContact = 0, moveHit = 0, moveGuarded = 0, moveAge = 0, hitCount = 0, uniqHit = 0; int hitFall = 0;
    int juggle = 0; int juggleUsed = 0; double defMul = 1.0, atkMul = 1.0; int combo = 0, comboAge = 1000, koType = 0;
    int notHitBy = 0; int notHitByTime = 0; // mascara simples (bits: ver nhbMask)
    int nhbStates = 0, nhbTypes = 0;
    std::string name;
    // entrada
    int inRaw = 0; std::array<Hist, 128> hist; int hhead = 0;
    std::set<std::string> cmdOn;
    std::unordered_map<int, int> fired;  // por controlador: quantas vezes disparou neste estado
    bool changed = false;
    int pushFront = 10, pushBack = 10;
    int roundWon = 0;
    // helpers / alvos / bind
    Char* parent = nullptr; Char* root = nullptr; bool isHelper = false, dead = false; int helperId = 0; int ownKey = 0;
    Char* bindTo = nullptr; int bindTime = 0; double bindX = 0, bindY = 0; int bindFace = 0;
    std::vector<Char*> targets;
    double angVal = 0, drawAng = 0, drawSX = 1, drawSY = 1; int pfxT = 0; float pfxAdd[3] = {0, 0, 0}, pfxMul[3] = {1, 1, 1}, pfxSinA[3] = {0, 0, 0}; int pfxPer = 0; // angulo e palfx
    int sprPri = 0; bool noBound = false; double pushF = 0, pushB = 0; struct Ovr { int state = 0, pairs = 0, stateno = -1, time = 0; } ovr[8]; // HitOverride
    int asp = 0; int rmG = -1, rmI = -1; bool noPush = false; int ctrans = 0; double calpha = 1; // assertspecial: 1=invisible 2=noshadow 4=intro 8=nobardisplay 16=noko 32=nobg 64=nofg
    int rsG = -1, rsI = 0, rdG = -1, rdI = 0; // RemapPal de efeitos (paletas fora do grupo 1)
    HitDef rv; double offX = 0, offY = 0; /* ReversalDef e Offset */ bool ownClsn = false; double hsx = 0, hsy = 0; // size.xscale/yscale pedidos pelo Helper (0 = os do personagem)
    std::map<std::string, Val> sizeOvr; // outros size.* dados na criacao do helper (size.head.pos etc.), lidos por const()
    double scaleX() const { return hsx != 0 ? hsx : cd->xscale; }
    double scaleY() const { return hsx != 0 || hsy != 0 ? (hsy != 0 ? hsy : cd->yscale) : cd->xscale; }
    bool isProj = false; int pState = 0, pStateT = 0, pRemoveTime = -1, pHitAnim = -1, pRemAnim = -1, pCancelAnim = -1, pCool = 0, pMiss = 0; bool pHitFx = false, pRemove = true; double pvx = 0, pvy = 0, pax = 0, pay = 0, pmx = 1, pmy = 1, drawScale = 1;
    void tickProj();

    // --------- API
    const Anim* curAnim() const { auto it = cd->air.find(anim); return it == cd->air.end() ? nullptr : &it->second; }
    Val ev(const Node* n);
    Char* redirTarget(const Node* n);
    bool cmdMatch(const Cmd& cm) const;
    void updateCommands();
    const CharData* scd = nullptr; int forcedNo = -1; // dono dos estados (golpe com p2stateno/targetstate)
    const StateDef* findState(int no) const { if (scd && no >= 0) { /* -1, -2, -3 sao sempre os do proprio personagem */ auto f = scd->states.find(no); if (f != scd->states.end() && (no == forcedNo || (no >= 200 && no < 5000))) return &f->second; } auto it = cd->states.find(no); if (it != cd->states.end()) return &it->second; if (scd && no >= 0) { auto f = scd->states.find(no); if (f != scd->states.end()) return &f->second; } return nullptr; }
    bool inOtherState() const { if (!scd) return false; auto f = scd->states.find(stateno); return f != scd->states.end() && findState(stateno) == &f->second; }
    void changeStateFrom(const CharData* owner, int no) { if (owner && owner != cd && owner->states.count(no)) { scd = owner; forcedNo = no; } changeState(no); }
    bool enter(int no);
    void changeState(int no) { if (enter(no)) changed = true; }
    void setAnim(int no, int elem = 0);
    void stepAnim();
    void runBlock(int no, bool normal);
    bool fire(const Ctrl& c);
    // "F60" e tambem "F(60 + ...)" (common1 do MUGEN); sem isso a expressao virava a animacao 0 = copia do personagem
    std::string refText(const Node* n) {
        std::string s = symText(n); const Node* m = n && n->k == Node::List && !n->a.empty() ? n->a[0].get() : n;
        if ((s == "f" || s == "s") && m && !m->a.empty()) s += std::to_string(ev(m->a[0].get()).n());
        return s;
    }
    void exec(const Ctrl& c);
    void tick();
    void basicActions();
    bool inGuardDist();
    bool inGuardState() const { return stateno >= 120 && stateno <= 155; }
    void physicsStep();
    Char* enemy() const;
    Val trig(const Node* n, int id);
    Val evalBin(const Node* n);
    double constD(const std::string& k, double d = 0) const { auto o = sizeOvr.find(k); if (o != sizeOvr.end()) return o->second.d(); auto it = cd->consts.find(k); return it == cd->consts.end() ? d : it->second.d(); }
    int frontW() const { return (int)constD("size.ground.front", 10); }
    int curElemStart(int elem) const; // tempo acumulado no inicio do elemento (1-based)
};

struct Explod {
    Char* owner = nullptr; int id = 0, anim = -1, frame = 0, ftime = 0, animT = 0, time = 0, removetime = -2, bindtime = 0;
    double x = 0, y = 0, vx = 0, vy = 0, ax = 0, ay = 0; int facing = 1; bool fx = false; bool scr = false; /* space = screen */ int prio = 0; bool ontop = false; bool dead = false; int bound = 0; double bx = 0, by = 0; int trans = 0; int rpG = -1, rpI = -1; double ang = 0; double sx = 1, sy = 1; double alpha = 1; bool superMove = false;
};

struct World {
    int shakeT = 0, shakeFreq = 60; double shakeAmp = 0, shakePh = 0; // envshake
    int pauseT = 0, pauseMove = 0; bool pauseDark = false; Char* pauser = nullptr; // pause / superpause
    bool zoomOn = false; double zoomS = 1, zoomX = 0, zoomY = 0; // controller Zoom (vale enquanto for chamado)
    int envT = 0, envCol[3] = {255, 255, 255}; bool envUnder = false; // envcolor
    int bgT = 0, bgPer = 0; float bgAdd[3] = {0, 0, 0}, bgMul[3] = {1, 1, 1}, bgSin[3] = {0, 0, 0}; // bgpalfx
    void resetFx() { zoomOn = false; zoomS = 1; shakeT = pauseT = pauseMove = envT = bgT = 0; pauser = nullptr; pauseDark = false; }
    void shake(int t, int f, double a, double p) { if (t > 0) { shakeT = t; shakeFreq = f; shakeAmp = a; shakePh = p; } }
    int rumbleT[2] = {0, 0}; float rumbleA[2] = {0, 0}; // ForceFeedback: tempo restante e forca por jogador
    std::vector<Char*> ch; int tick = 0; uint32_t rng = 12345; int roundstate = 2; double stageL = -250, stageR = 250, scrL = -160, scrR = 160, limL = -145, limR = 145; // scr = bordas da tela, lim = ate onde o lutador anda
    std::set<std::string> unknownTrig, unknownCtrl; const AirMap* fxAir = nullptr; void spawnFx(Char* owner, int no, double x, double y, int facing);
    std::vector<std::unique_ptr<Char>> pool; std::vector<Explod> explods; int explodSeq = 0;
    struct Snd { int tick, slot, group, no; bool common = false; float vol = 1; int chan = -1; }; std::vector<Snd> sounds;
    Char* spawnHelper(Char* owner);
    void cleanup();
    int rand() { rng = rng * 1664525u + 1013904223u; return (int)((rng >> 16) % 1000); }
    void step();
    void resolveHits();
    bool overlap(const Char& a, const Char& b, int& hitId, bool bAttack = false);
};

// ======================================================= simbolos
inline int symState(const std::string& s) { if (s == "s") return ST_S; if (s == "c") return ST_C; if (s == "a") return ST_A; if (s == "l") return ST_L; return -1; }
inline int symMove(const std::string& s) { if (s == "i") return MT_I; if (s == "a") return MT_A; if (s == "h") return MT_H; return -1; }
inline int symPhys(const std::string& s) { if (s == "n") return PH_N; if (s == "s") return PH_S; if (s == "c") return PH_C; if (s == "a") return PH_A; return -1; }
inline std::string symText(const Node* n) {
    if (!n) return ""; if (n->k == Node::Call || n->k == Node::Str) return lower(n->s);
    if (n->k == Node::List && !n->a.empty()) return symText(n->a[0].get());
    return "";
}

inline Val numLike(const Val& v) { return v; }

static inline Val boolV(bool b) { return Val::Int(b ? 1 : 0); }

// ======================================================= comandos
inline int heldKeys(const Hist& h) {
    int keys = h.mask & ~(K_L | K_R);
    int l = (h.mask & K_L) != 0, r = (h.mask & K_R) != 0;
    if (h.facing > 0) { if (l) keys |= K_L; if (r) keys |= K_R; } else { if (l) keys |= K_R; if (r) keys |= K_L; }
    return keys; // K_L = tras (B), K_R = frente (F)
}

inline bool Char::cmdMatch(const Cmd& cm) const {
    int n = (int)cm.seq.size(); if (!n) return false;
    auto fr = [&](int back) -> const Hist& { return hist[(hhead - back) & 127]; };
    auto dirsOK = [](const CmdElem& e, int hm) { int hd = hm & 15; if (e.dirs == 0) return true; return e.fourway ? ((hd & e.dirs) == e.dirs) : (hd == e.dirs); };
    auto okAt = [&](const CmdElem& e, int hm) { return dirsOK(e, hm) && (hm & e.btn) == e.btn; };
    auto matches = [&](const CmdElem& e, int back) {
        int cur = heldKeys(fr(back)), prev = heldKeys(fr(back + 1));
        if (e.release) return okAt(e, prev) && !okAt(e, cur);
        bool now = okAt(e, cur); if (!now) return false;
        if (e.hold) return true;
        return !okAt(e, prev);
    };
    for (int b = 0; b < cm.buf; b++) {
        if (!matches(cm.seq[n - 1], b)) continue;
        int t = b; bool ok = true;
        for (int k = n - 2; k >= 0 && ok; k--) {
            bool f = false;
            for (int tk = t + 1; tk <= b + cm.time && tk < 120; tk++) if (matches(cm.seq[k], tk)) { t = tk; f = true; break; }
            ok = f;
        }
        if (ok) return true;
    }
    return false;
}
inline void Char::updateCommands() {
    hhead = (hhead + 1) & 127; hist[hhead].mask = inRaw; hist[hhead].facing = facing;
    cmdOn.clear();
    for (auto& c : cd->cmds) if (cmdMatch(c)) cmdOn.insert(c.name);
}

// ======================================================= animacao
inline int Char::curElemStart(int elem) const {
    const Anim* a = curAnim(); if (!a) return 0; int t = 0;
    for (int i = 0; i < elem - 1 && i < (int)a->f.size(); i++) t += std::max(a->f[i].time, 0);
    return t;
}
inline void Char::setAnim(int no, int elem) {
    anim = no; animFrame = elem > 0 ? elem - 1 : 0; animFTime = 0;
    animT = curElemStart(animFrame + 1);
    const Anim* a = curAnim(); if (a && animFrame >= (int)a->f.size()) animFrame = 0;
    while (a && !a->f.empty() && a->f[animFrame].time == 0 && animFrame + 1 < (int)a->f.size()) animFrame++;
}
inline void Char::stepAnim() {
    const Anim* a = curAnim(); if (!a || a->f.empty()) { animT++; return; }
    const AFrame& f = a->f[animFrame];
    const int n = (int)a->f.size();
    if (f.time >= 0 && animFTime >= f.time) { // ultimo elemento terminou (ou duracao 0): proximo, senao loopstart
        if (animFrame + 1 < n) { animFrame++; animFTime = 0; }
        else { animFrame = std::min(a->loopstart, n - 1); animFTime = 0; animT = curElemStart(animFrame + 1); return; }
    }
    animT++; animFTime++;
    if (f.time >= 0 && animFTime >= f.time && animFrame + 1 < n) { animFrame++; animFTime = 0; }
    while (a->f[animFrame].time == 0 && animFrame + 1 < n) animFrame++; // MUGEN pula elementos de duracao 0
}

// ======================================================= estado
inline bool Char::enter(int no) {
    const StateDef* sdp = findState(no);
    if (!sdp) { W->unknownCtrl.insert("estado_ausente_" + std::to_string(no)); return false; }
    prevstateno = stateno; stateno = no; time = 0; fired.clear(); movetype = MT_I;
    hd.active = false; hd.hitsDone = 0; rv.active = false; moveContact = moveHit = moveGuarded = moveAge = 0;
    const StateDef& sd = *sdp;
    auto P = [&](const char* k) -> const Node* { auto q = sd.par.find(k); return q == sd.par.end() ? nullptr : q->second.get(); };
    if (auto n = P("type")) { int v = symState(symText(n)); if (v >= 0) statetype = v; }
    if (auto n = P("movetype")) { int v = symMove(symText(n)); if (v >= 0) movetype = v; }
    if (auto n = P("physics")) { int v = symPhys(symText(n)); if (v >= 0) physics = v; }
    if (auto n = P("juggle")) juggle = ev(n).n();
    if (auto n = P("sprpriority")) sprPri = ev(n).n();
    if (auto n = P("poweradd")) power = std::min(powermax, power + ev(n).n());
    if (auto n = P("ctrl")) ctrl = ev(n).n() != 0;
    if (auto n = P("velset")) {
        if (n->k == Node::List) { if (n->a.size() > 0) vx = ev(n->a[0].get()).d(); if (n->a.size() > 1 && n->a[1]->k != Node::Str) vy = ev(n->a[1].get()).d(); }
        else vx = ev(n).d();
    }
    if (auto n = P("anim")) setAnim(ev(n).n());
    if (auto n = P("facep2")) { if (ev(n).n()) { Char* e = enemy(); if (e) facing = (e->x >= x) ? 1 : -1; } }
    return true;
}

// ======================================================= gatilhos
enum TID { T_UNK = 0, T_TIME, T_STATENO, T_PREVSTATENO, T_ANIM, T_ANIMTIME, T_ANIMELEM, T_ANIMELEMTIME, T_ANIMELEMNO, T_SELFANIMEXIST, T_ANIMEXIST,
    T_POS, T_VEL, T_FACING, T_LIFE, T_LIFEMAX, T_POWER, T_POWERMAX, T_CTRL, T_STATETYPE, T_MOVETYPE, T_PHYSICS, T_COMMAND, T_RANDOM,
    T_VAR, T_FVAR, T_SYSVAR, T_SYSFVAR, T_CONST, T_COND, T_IFELSE, T_ABS, T_FLOOR, T_CEIL, T_SIN, T_COS, T_ATAN, T_PI, T_EXP, T_LN, T_LOG, T_SQRT,
    T_P2DIST, T_P2BODYDIST, T_P2STATETYPE, T_P2MOVETYPE, T_P2STATENO, T_P2LIFE, T_NUMHELPER, T_NUMENEMY, T_NUMPROJ, T_NUMTARGET, T_NUMEXPLOD,
    T_MOVECONTACT, T_MOVEHIT, T_MOVEGUARDED, T_HITFALL, T_HITOVER, T_HITSHAKEOVER, T_HITPAUSETIME, T_GETHITVAR, T_AILEVEL, T_ALIVE, T_ROUNDSTATE,
    T_GAMETIME, T_WIN, T_LOSE, T_INGUARDDIST, T_BACKEDGEDIST, T_FRONTEDGEDIST, T_NAME, T_ID, T_ISHELPER, T_HITCOUNT, T_UNIQHITCOUNT, T_TIMEMOD,
    T_ROUNDNO, T_MATCHOVER, T_HITDEFATTR, T_PROJHIT, T_PROJCONTACT, T_PROJGUARDED, T_SCREENPOS, T_PARENTDIST, T_ROOTDIST, T_NUMPROJID, T_CONSTP, T_GAMEW, T_GAMEH, T_PIDEXIST, T_BACKBODY, T_FRONTBODY, T_CANRECOVER, T_TEAMSIDE, T_ZERO, T_CAMZOOM, T_AUTHOR, T_MAX };

inline int trigId(const std::string& s) {
    static const std::unordered_map<std::string, int> m = {
        {"time", T_TIME}, {"stateno", T_STATENO}, {"prevstateno", T_PREVSTATENO}, {"anim", T_ANIM}, {"animtime", T_ANIMTIME}, {"animelem", T_ANIMELEM},
        {"animelemtime", T_ANIMELEMTIME}, {"animelemno", T_ANIMELEMNO}, {"selfanimexist", T_SELFANIMEXIST}, {"animexist", T_ANIMEXIST},
        {"pos", T_POS}, {"vel", T_VEL}, {"facing", T_FACING}, {"life", T_LIFE}, {"lifemax", T_LIFEMAX}, {"power", T_POWER}, {"powermax", T_POWERMAX},
        {"ctrl", T_CTRL}, {"statetype", T_STATETYPE}, {"movetype", T_MOVETYPE}, {"physics", T_PHYSICS}, {"command", T_COMMAND}, {"random", T_RANDOM},
        {"var", T_VAR}, {"numprojid", T_NUMPROJID}, {"const720p", T_CONSTP}, {"const480p", T_CONSTP}, {"gamewidth", T_GAMEW}, {"camerazoom", T_CAMZOOM}, {"authorname", T_AUTHOR}, {"gameheight", T_GAMEH}, {"screenwidth", T_GAMEW}, {"screenheight", T_GAMEH}, {"playeridexist", T_PIDEXIST}, {"backedgebodydist", T_BACKBODY}, {"frontedgebodydist", T_FRONTBODY}, {"canrecover", T_CANRECOVER}, {"teamside", T_TEAMSIDE}, {"numpartner", T_ZERO}, {"movereversed", T_ZERO}, {"fvar", T_FVAR}, {"sysvar", T_SYSVAR}, {"sysfvar", T_SYSFVAR}, {"const", T_CONST}, {"const240p", T_CONSTP}, {"cond", T_COND},
        {"ifelse", T_IFELSE}, {"abs", T_ABS}, {"floor", T_FLOOR}, {"ceil", T_CEIL}, {"sin", T_SIN}, {"cos", T_COS}, {"atan", T_ATAN}, {"pi", T_PI},
        {"exp", T_EXP}, {"ln", T_LN}, {"log", T_LOG}, {"sqrt", T_SQRT}, {"p2dist", T_P2DIST}, {"p2bodydist", T_P2BODYDIST},
        {"p2statetype", T_P2STATETYPE}, {"p2movetype", T_P2MOVETYPE}, {"p2stateno", T_P2STATENO}, {"p2life", T_P2LIFE}, {"numhelper", T_NUMHELPER},
        {"numenemy", T_NUMENEMY}, {"numproj", T_NUMPROJ}, {"numtarget", T_NUMTARGET}, {"numexplod", T_NUMEXPLOD}, {"movecontact", T_MOVECONTACT},
        {"movehit", T_MOVEHIT}, {"moveguarded", T_MOVEGUARDED}, {"hitfall", T_HITFALL}, {"hitover", T_HITOVER}, {"hitshakeover", T_HITSHAKEOVER},
        {"hitpausetime", T_HITPAUSETIME}, {"gethitvar", T_GETHITVAR}, {"ailevel", T_AILEVEL}, {"alive", T_ALIVE}, {"roundstate", T_ROUNDSTATE},
        {"gametime", T_GAMETIME}, {"win", T_WIN}, {"lose", T_LOSE}, {"inguarddist", T_INGUARDDIST}, {"backedgedist", T_BACKEDGEDIST},
        {"frontedgedist", T_FRONTEDGEDIST}, {"name", T_NAME}, {"id", T_ID}, {"ishelper", T_ISHELPER}, {"hitcount", T_HITCOUNT},
        {"uniqhitcount", T_UNIQHITCOUNT}, {"timemod", T_TIMEMOD}, {"roundno", T_ROUNDNO}, {"matchover", T_MATCHOVER}, {"hitdefattr", T_HITDEFATTR},
        {"projhit", T_PROJHIT}, {"projcontact", T_PROJCONTACT}, {"projguarded", T_PROJGUARDED}, {"screenpos", T_SCREENPOS},
        {"parentdist", T_PARENTDIST}, {"rootdist", T_ROOTDIST}};
    auto it = m.find(s); return it == m.end() ? T_UNK : it->second;
}

inline Char* Char::enemy() const { for (Char* c : W->ch) if (c != this && c->slot != slot) return c; return nullptr; }

inline Val Char::trig(const Node* n, int id) {
    auto A = [&](size_t i) -> Val { return i < n->a.size() ? ev(n->a[i].get()) : Val::Bad(); };
    auto axis = [&]() -> char { return n->a.size() ? (symText(n->a[0].get()).empty() ? 'x' : symText(n->a[0].get())[0]) : 'x'; };
    switch (id) {
    case T_TIME: return Val::Int(time);
    case T_STATENO: return Val::Int(stateno);
    case T_PREVSTATENO: return Val::Int(prevstateno);
    case T_ANIM: return Val::Int(anim);
    case T_ANIMTIME: { const Anim* a = curAnim(); if (!a || a->total < 0) return Val::Int(0); return Val::Int(animT - a->total); }
    case T_ANIMELEMNO: return Val::Int(animFrame + 1);
    case T_ANIMELEM: return Val::Int(animFrame + 1);
    case T_ANIMELEMTIME: { Val e = A(0); if (e.bad()) return e; return Val::Int(animT - curElemStart(e.n())); }
    case T_SELFANIMEXIST: case T_ANIMEXIST: { Val e = A(0); return boolV(cd->air.count(e.n())); }
    case T_POS: return Val::Flt(axis() == 'y' ? y : x - (W->scrL + W->scrR) / 2); // MUGEN: pos x conta do centro da tela
    case T_VEL: return Val::Flt(axis() == 'y' ? vy : vx);
    case T_FACING: return Val::Int(facing);
    case T_LIFE: return Val::Int(life);
    case T_LIFEMAX: return Val::Int(lifemax);
    case T_POWER: return Val::Int(power);
    case T_POWERMAX: return Val::Int(powermax);
    case T_CTRL: return Val::Int(ctrl);
    case T_STATETYPE: return Val::Int(statetype);
    case T_MOVETYPE: return Val::Int(movetype);
    case T_PHYSICS: return Val::Int(physics);
    case T_COMMAND: return Val::Int(0); // tratado em evalBin (=)
    case T_RANDOM: return Val::Int(W->rand());
    case T_VAR: { Val i = A(0); int k = i.n(); return (k >= 0 && k < 60) ? Val::Int(vars[k]) : Val::Bad(); }
    case T_FVAR: { Val i = A(0); int k = i.n(); return (k >= 0 && k < 40) ? Val::Flt(fvars[k]) : Val::Bad(); }
    case T_SYSVAR: { int k = A(0).n(); return (k >= 0 && k < 5) ? Val::Int(sysvars[k]) : Val::Bad(); }
    case T_SYSFVAR: { int k = A(0).n(); return (k >= 0 && k < 5) ? Val::Flt(sysfvars[k]) : Val::Bad(); }
    case T_CONST: { std::string k = n->a.empty() ? "" : symText(n->a[0].get()); { auto o = sizeOvr.find(k); if (o != sizeOvr.end()) return o->second; } auto it = cd->consts.find(k); if (it != cd->consts.end()) return it->second;
        if (k == "data.life") return Val::Int(1000);
        if (k == "data.power") return Val::Int(3000);
        { static const std::map<std::string, double> D = {
            {"movement.down.bounce.offset.x", 0}, {"movement.down.bounce.offset.y", 20}, {"movement.down.bounce.yaccel", 0.4}, {"movement.down.bounce.groundlevel", 12},
            {"movement.down.gethit.offset.x", 0}, {"movement.down.gethit.offset.y", 15}, {"movement.down.friction.threshold", 0.05},
            {"movement.air.gethit.groundlevel", 25}, {"movement.air.gethit.groundrecover.ground.threshold", -20}, {"movement.air.gethit.groundrecover.groundlevel", 10},
            {"movement.air.gethit.airrecover.threshold", -1}, {"movement.air.gethit.airrecover.yaccel", 0.35}, {"movement.air.gethit.trip.groundlevel", 15},
            {"movement.yaccel", 0.44}, {"movement.stand.friction", 0.85}, {"movement.crouch.friction", 0.82}, {"movement.stand.friction.threshold", 2.0},
            {"velocity.air.gethit.groundrecover.x", -0.15}, {"velocity.air.gethit.groundrecover.y", -3.5},
            {"velocity.air.gethit.airrecover.mul.x", 0.5}, {"velocity.air.gethit.airrecover.mul.y", 0.2}, {"velocity.air.gethit.airrecover.add.x", 0}, {"velocity.air.gethit.airrecover.add.y", -4.5},
            {"velocity.air.gethit.airrecover.back", -1}, {"velocity.air.gethit.airrecover.fwd", 0}, {"velocity.air.gethit.airrecover.up", -2}, {"velocity.air.gethit.airrecover.down", 1.5},
            {"velocity.air.gethit.ko.add.x", -2.5}, {"velocity.air.gethit.ko.add.y", -2}, {"velocity.air.gethit.ko.ymin", -3} };
          auto di = D.find(k); if (di != D.end()) return Val::Flt(di->second); }
        return Val::Int(0); }
    case T_COND: case T_IFELSE: { Val c = A(0); return c.truth() ? A(1) : A(2); }
    case T_ABS: { Val v = A(0); return v.t == Val::F ? Val::Flt(fabs(v.f)) : Val::Int(abs(v.n())); }
    case T_FLOOR: return Val::Int((int)floor(A(0).d()));
    case T_CEIL: return Val::Int((int)ceil(A(0).d()));
    case T_SIN: return Val::Flt(sin(A(0).d())); case T_COS: return Val::Flt(cos(A(0).d())); case T_ATAN: return Val::Flt(atan(A(0).d()));
    case T_PI: return Val::Flt(3.14159265358979323846);
    case T_EXP: return Val::Flt(exp(A(0).d())); case T_LN: return Val::Flt(log(A(0).d())); case T_SQRT: return Val::Flt(sqrt(A(0).d()));
    case T_LOG: return Val::Flt(log(A(1).d()) / log(A(0).d()));
    case T_P2DIST: case T_P2BODYDIST: {
        Char* e = enemy(); if (!e) return Val::Bad(); char ax = axis();
        if (ax == 'y') return Val::Flt(e->y - y);
        double d = (e->x - x) * facing;
        if (id == T_P2BODYDIST) d -= (frontW() + e->frontW());
        return Val::Flt(d); }
    case T_P2STATETYPE: { Char* e = enemy(); return e ? Val::Int(e->statetype) : Val::Bad(); }
    case T_P2MOVETYPE: { Char* e = enemy(); return e ? Val::Int(e->movetype) : Val::Bad(); }
    case T_P2STATENO: { Char* e = enemy(); return e ? Val::Int(e->stateno) : Val::Bad(); }
    case T_P2LIFE: { Char* e = enemy(); return e ? Val::Int(e->life) : Val::Bad(); }
    case T_NUMHELPER: { int hid = n->a.size() ? A(0).n() : -1; int k = 0; for (Char* c : W->ch) if (c->isHelper && !c->isProj && !c->dead && (c->root ? c->root : c->parent) == (root ? root : this) && (hid < 0 || c->helperId == hid)) k++; return Val::Int(k); }
    case T_NUMTARGET: { int k = 0; for (Char* c : targets) if (c) k++; return Val::Int(k); }
    case T_NUMEXPLOD: { int eid = n->a.size() ? A(0).n() : -1; int k = 0; for (auto& e : W->explods) if (!e.dead && e.owner == this && (eid < 0 || e.id == eid)) k++; return Val::Int(k); }
    case T_NUMPROJ: case T_NUMPROJID: { int pid = id == T_NUMPROJID && n->a.size() ? A(0).n() : -1; int k = 0; Char* r = root ? root : this; for (Char* c : W->ch) if (c->isProj && !c->dead && c->pState == 0 && (c->parent == r || (c->parent && c->parent->root == r)) && (pid < 0 || c->helperId == pid)) k++; return Val::Int(k); }
    case T_CONSTP: { if (n->a.empty()) return Val::Int(0); double v = A(0).d(); return Val::Flt(lower(n->s) == "const720p" ? v / 4.0 : lower(n->s) == "const480p" ? v / 2.0 : v); } // personagens em 320x240
    case T_GAMEW: return Val::Int(320);
    case T_CAMZOOM: return Val::Flt(1.0);
    case T_GAMEH: return Val::Int(240);
    case T_PIDEXIST: { int want = n->a.size() ? A(0).n() : -1; for (Char* c : W->ch) if (!c->dead && c->id == want) return Val::Int(1); return Val::Int(0); }
    case T_BACKBODY: { double d = (facing > 0 ? x - W->scrL : W->scrR - x) - constD("size.ground.back", 15); if (facing > 0 ? x <= W->limL + 1 : x >= W->limR - 1) d = std::min(d, 0.0); return Val::Flt(d); } // encostado na tela = 0
    case T_FRONTBODY: { double d = (facing > 0 ? W->scrR - x : x - W->scrL) - frontW(); if (facing > 0 ? x >= W->limR - 1 : x <= W->limL + 1) d = std::min(d, 0.0); return Val::Flt(d); }
    case T_CANRECOVER: return boolV(gh.fallRecover != 0);
    case T_TEAMSIDE: return Val::Int(slot + 1);
    case T_ZERO: return Val::Int(0);
    case T_NUMENEMY: return Val::Int(1);
    case T_MOVECONTACT: return Val::Int(moveContact);
    case T_MOVEHIT: return Val::Int(moveHit);
    case T_MOVEGUARDED: return Val::Int(moveGuarded);
    case T_HITFALL: return Val::Int(hitFall);
    case T_HITOVER: return boolV(hitTimeLeft <= 0 && hitshakeLeft <= 0);
    case T_HITSHAKEOVER: return boolV(hitshakeLeft <= 0);
    case T_HITPAUSETIME: return Val::Int(hitpause);
    case T_GETHITVAR: {
        std::string k = symText(n->a.empty() ? nullptr : n->a[0].get());
        if (k == "damage") return Val::Int(gh.damage); if (k == "hitshaketime") return Val::Int(hitshakeLeft); if (k == "hittime") return Val::Int(hitTimeLeft);
        if (k == "slidetime") return Val::Int(gh.slidetime); if (k == "ctrltime") return Val::Int(gh.ctrltime); if (k == "xvel") return Val::Flt(gh.xvel);
        if (k == "yvel") return Val::Flt(gh.yvel); if (k == "yaccel") return Val::Flt(gh.yaccel); if (k == "animtype") return Val::Int(gh.animtype);
        if (k == "groundtype") return Val::Int(gh.groundtype); if (k == "airtype") return Val::Int(gh.airtype); if (k == "fall") return Val::Int(gh.fall);
        if (k == "fall.xvel") return Val::Flt(gh.fallXvel); if (k == "fall.yvel") return Val::Flt(gh.fallYvel); if (k == "fall.recover") return Val::Int(gh.fallRecover);
        if (k == "fall.recovertime") return Val::Int(gh.fallRecoverTime); if (k == "hitid" || k == "id") return Val::Int(gh.hitid);
        if (k == "guarded") return Val::Int(gh.guarded); if (k == "isbound") return Val::Int(0); if (k == "chainid") return Val::Int(gh.chainid);
        if (k == "fall.damage") return Val::Int(gh.fallDamage); if (k == "fall.kill") return Val::Int(1); if (k == "hitcount") return Val::Int(0);
        W->unknownTrig.insert("gethitvar." + k); return Val::Int(0); }
    case T_AILEVEL: return Val::Int(0);
    case T_ALIVE: return boolV(life > 0);
    case T_ROUNDSTATE: return Val::Int(W->roundstate);
    case T_GAMETIME: return Val::Int(W->tick);
    case T_WIN: case T_LOSE: case T_MATCHOVER: return Val::Int(0);
    case T_ROUNDNO: return Val::Int(1);
    case T_INGUARDDIST: { Char* e = enemy(); if (!e) return Val::Int(0); return boolV(e->hd.active && fabs(e->x - x) < (e->hd.guardDist > 0 ? e->hd.guardDist : 160)); }
    case T_BACKEDGEDIST: return Val::Flt(facing > 0 ? x - W->scrL : W->scrR - x);
    case T_FRONTEDGEDIST: return Val::Flt(facing > 0 ? W->scrR - x : x - W->scrL);
    case T_NAME: return Val::Str(lower(cd->name));
    case T_AUTHOR: return Val::Str(lower(cd->author));
    case T_ID: return Val::Int(id); // ID = PlayerID (o numero do helper e o ishelper(n))
    case T_ISHELPER: return Val::Int(isHelper ? 1 : 0);
    case T_HITCOUNT: return Val::Int(hitCount);
    case T_UNIQHITCOUNT: return Val::Int(uniqHit);
    case T_SCREENPOS: return Val::Flt(axis() == 'y' ? y : x - W->scrL);
    case T_PARENTDIST: case T_ROOTDIST: return Val::Int(0);
    case T_PROJHIT: case T_PROJCONTACT: case T_PROJGUARDED: return Val::Int(0);
    case T_TIMEMOD: case T_HITDEFATTR: return Val::Int(0);
    default: break;
    }
    W->unknownTrig.insert(n->s); return Val::Int(0);
}

// resolve o valor simbolico do lado direito (S, C, A / I, A, H ...)
inline bool symRhs(int tid, const Node* r, int& out) {
    if (!r || r->k != Node::Call || !r->a.empty()) return false;
    std::string s = r->s;
    if (tid == T_STATETYPE || tid == T_P2STATETYPE) { out = symState(s); return out >= 0; }
    if (tid == T_MOVETYPE || tid == T_P2MOVETYPE) { out = symMove(s); return out >= 0; }
    if (tid == T_PHYSICS) { out = symPhys(s); return out >= 0; }
    return false;
}

inline Char* Char::redirTarget(const Node* n) {
        Char* t = nullptr; const std::string& r = n->s;
        if (r == "enemy" || r == "enemynear" || r == "p2") t = enemy();
        else if (r == "root") t = root ? root : this;
        else if (r == "parent") t = parent ? parent : this;
        else if (r == "p1") t = this;
        else if (r == "playerid") { int want = n->a.size() > 1 ? ev(n->a[0].get()).n() : -1; for (Char* c : W->ch) if (!c->dead && c->id == want) { t = c; break; } }
        else if (r == "target") { if (!targets.empty()) t = targets[0]; }
        else if (r == "helper") { int hid = n->a.size() > 1 ? ev(n->a[0].get()).n() : -1; for (Char* c : W->ch) if (c->isHelper && !c->dead && c->parent == this && (hid < 0 || c->helperId == hid)) { t = c; break; } }
        return t;
}

inline Val Char::ev(const Node* n) {
    if (!n) return Val::Bad();
    switch (n->k) {
    case Node::Num: return n->val;
    case Node::Str: return Val::Str(n->s);
    case Node::Call: {
        if (n->cid < 0) n->cid = trigId(n->s);
        return trig(n, n->cid); }
    case Node::Un: {
        Val v = ev(n->a[0].get());
        if (v.bad()) return v;
        if (n->s == "!") return boolV(!v.truth());
        if (n->s == "-") return v.t == Val::F ? Val::Flt(-v.f) : Val::Int(-v.i);
        if (n->s == "~") return Val::Int(~v.n());
        return v; }
    case Node::Bin: return evalBin(n);
    case Node::Redir: {
        Char* t = redirTarget(n);
        if (!t) return Val::Bad();
        return t->ev(n->a.back().get()); }
    case Node::List: {
        // casos especiais "AnimElem = n, >= m" e "TimeMod = a, b"
        const Node* f = n->a[0].get();
        if (f && f->k == Node::Bin && f->s == "=" && f->a[0]->k == Node::Call) {
            const std::string& nm = f->a[0]->s;
            if (nm == "animelem") {
                int e = ev(f->a[1].get()).n(); int d = animT - curElemStart(e);
                if (e < 1 || e > (int)(curAnim() ? curAnim()->f.size() : 0)) return Val::Int(0);
                if (n->a.size() > 1 && n->a[1]->k == Node::CmpTail) {
                    int m = ev(n->a[1]->a[0].get()).n(); const std::string& o = n->a[1]->s;
                    return boolV(o == "=" ? d == m : o == "!=" ? d != m : o == "<" ? d < m : o == "<=" ? d <= m : o == ">" ? d > m : d >= m);
                }
                return boolV(d == 0);
            }
            if (nm == "timemod") { int a = ev(f->a[1].get()).n(); int b = n->a.size() > 1 ? ev(n->a[1].get()).n() : 0; return boolV(a != 0 && time % a == b); }
            if (nm == "hitdefattr" || nm == "projhit" || nm == "projcontact" || nm == "projguarded") return Val::Int(0);
        }
        return ev(n->a[0].get()); }
    default: return Val::Bad();
    }
}

inline Val Char::evalBin(const Node* n) {
    const std::string& o = n->s; const Node* L = n->a[0].get(); const Node* R = n->a[1].get();
    if (o == "&&") { Val a = ev(L); if (a.bad() || !a.truth()) return Val::Int(0); Val b = ev(R); return boolV(!b.bad() && b.truth()); }
    if (o == "||") { Val a = ev(L); if (!a.bad() && a.truth()) return Val::Int(1); Val b = ev(R); return boolV(!b.bad() && b.truth()); }
    if (o == "^^") { Val a = ev(L), b = ev(R); return boolV((!a.bad() && a.truth()) != (!b.bad() && b.truth())); }
    if (o == ":=") {
        // atribuicao: var(n) := v  /  fvar(n) := v
        if (L->k == Node::Call && (L->s == "var" || L->s == "fvar" || L->s == "sysvar" || L->s == "sysfvar") && !L->a.empty()) {
            int k = ev(L->a[0].get()).n(); Val v = ev(R); if (v.bad()) return v;
            if (L->s == "var" && k >= 0 && k < 60) { vars[k] = v.n(); return v; }
            if (L->s == "fvar" && k >= 0 && k < 40) { fvars[k] = v.d(); return v; }
            if (L->s == "sysvar" && k >= 0 && k < 5) { sysvars[k] = v.n(); return v; }
            if (L->s == "sysfvar" && k >= 0 && k < 5) { sysfvars[k] = v.d(); return v; }
        }
        return Val::Bad();
    }
    if (o == "=" || o == "!=") {
        bool neg = o == "!=";
        // command = "nome"
        if (L->k == Node::Call && L->s == "command") {
            std::string nm = R->k == Node::Str ? lower(R->s) : symText(R);
            return boolV((cmdOn.count(nm) != 0) != neg);
        }
        if (L->k == Node::Call) {
            if (L->cid < 0) L->cid = trigId(L->s);
            int sv;
            if (symRhs(L->cid, R, sv)) { Val a = ev(L); return boolV((a.n() == sv) != neg); }
        }
        Val a;
        if (L->k == Node::Redir) {
            Char* tg = redirTarget(L); if (!tg) return Val::Int(0);
            const Node* in = L->a.back().get();
            if (in->k == Node::Call) { if (in->cid < 0) in->cid = trigId(in->s); int sv; if (symRhs(in->cid, R, sv)) { Val q = tg->ev(in); return boolV((q.n() == sv) != neg); } }
            a = tg->ev(in);
        } else a = ev(L);
        if (a.bad()) return Val::Int(0);
        if (R->k == Node::Interval) {
            Val lo = ev(R->a[0].get()), hi = ev(R->a[1].get()); if (lo.bad() || hi.bad()) return Val::Int(0);
            double d = a.d(); bool in = (R->lo_incl ? d >= lo.d() : d > lo.d()) && (R->hi_incl ? d <= hi.d() : d < hi.d());
            return boolV(in != neg);
        }
        Val b = ev(R); if (b.bad()) return Val::Int(0);
        if (a.isStr() || b.isStr()) return boolV((a.isStr() && b.isStr() && (a.i == b.i || lower(internStr(a.i)) == lower(internStr(b.i)))) != neg); // nomes sem diferenciar maiusculas
        bool eq = (a.t == Val::F || b.t == Val::F) ? a.d() == b.d() : a.i == b.i;
        return boolV(eq != neg);
    }
    Val a = ev(L), b = ev(R);
    if (a.bad() || b.bad() || a.isStr() || b.isStr()) return Val::Bad();
    bool fl = a.t == Val::F || b.t == Val::F;
    if (o == "+") return fl ? Val::Flt(a.d() + b.d()) : Val::Int(a.i + b.i);
    if (o == "-") return fl ? Val::Flt(a.d() - b.d()) : Val::Int(a.i - b.i);
    if (o == "*") return fl ? Val::Flt(a.d() * b.d()) : Val::Int(a.i * b.i);
    if (o == "/") { if (b.d() == 0) return Val::Bad(); return fl ? Val::Flt(a.d() / b.d()) : Val::Int(a.i / b.i); }
    if (o == "%") { if (b.n() == 0) return Val::Bad(); return Val::Int(a.n() % b.n()); }
    if (o == "**") { double r = pow(a.d(), b.d()); return fl || b.n() < 0 ? Val::Flt(r) : Val::Int((int)r); }
    if (o == "<") return boolV(a.d() < b.d()); if (o == "<=") return boolV(a.d() <= b.d());
    if (o == ">") return boolV(a.d() > b.d()); if (o == ">=") return boolV(a.d() >= b.d());
    if (o == "&") return Val::Int(a.n() & b.n()); if (o == "|") return Val::Int(a.n() | b.n()); if (o == "^") return Val::Int(a.n() ^ b.n());
    return Val::Bad();
}

// ======================================================= controladores
inline bool Char::fire(const Ctrl& c) {
    for (auto& e : c.all) { Val v = ev(e.get()); if (v.bad() || !v.truth()) return false; }
    bool any = false;
    for (auto& g : c.trig) {
        bool ok = true;
        for (auto& e : g.second) { Val v = ev(e.get()); if (v.bad() || !v.truth()) { ok = false; break; } }
        if (ok) { any = true; break; }
    }
    if (!any) return false;
    int& cnt = fired[c.uid];
    if (c.persistent == 0) { if (cnt > 0) return false; }
    else if (c.persistent > 1) { if (cnt % c.persistent != 0) { cnt++; return false; } }
    cnt++;
    return true;
}

inline void Char::runBlock(int no, bool normal) {
    const StateDef* sdq = findState(no); if (!sdq) return;
    int cur = stateno;
    for (const Ctrl& c : sdq->ctrls) {
        if (hitpause > 0 && !c.ignoreHitPause) continue;
        if (!fire(c)) continue;
        exec(c);
        if (changed && (normal || true)) { if (stateno != cur || changed) break; }
    }
}

inline void setHitFlags(HitDef& h, const std::string& attr) {
    // "S, NA" -> estado + tipo
    std::stringstream ss(attr); std::string t; int idx = 0;
    while (std::getline(ss, t, ',')) {
        t = lower(trim(t));
        if (idx == 0) { for (char ch : t) { if (ch == 's') h.attState |= 1; if (ch == 'c') h.attState |= 2; if (ch == 'a') h.attState |= 4; } }
        else { if (t.size() >= 2) { int ki = t[0] == 'n' ? 0 : t[0] == 's' ? 1 : t[0] == 'h' ? 2 : -1, cl = t[1] == 'a' ? 0 : t[1] == 't' ? 1 : t[1] == 'p' ? 2 : -1; if (ki >= 0 && cl >= 0) h.pairs |= 1 << (ki * 3 + cl); } if (t == "na" || t == "sa" || t == "ha") h.attClass |= 1; if (t == "nt" || t == "st" || t == "ht") h.attClass |= 2; if (t == "np" || t == "sp" || t == "hp") h.attClass |= 4; }
        idx++;
    }
}

inline void Char::exec(const Ctrl& c) {
    auto P = [&](const char* k) -> const Node* { auto q = c.par.find(k); return q == c.par.end() ? nullptr : q->second.get(); };
    auto I = [&](const char* k, int d = 0) { auto n = P(k); if (!n) return d; Val v = ev(n); return v.bad() ? d : v.n(); };
    auto D = [&](const char* k, double d = 0) { auto n = P(k); if (!n) return d; Val v = ev(n); return v.bad() ? d : v.d(); };
    auto listAt = [&](const Node* n, size_t i) -> const Node* { if (!n) return nullptr; if (n->k == Node::List) return i < n->a.size() ? n->a[i].get() : nullptr; return i == 0 ? n : nullptr; };
    const std::string& t = c.type;
    if (t == "changestate" || t == "selfstate") { int v = I("value", stateno); if (t == "selfstate") { scd = nullptr; forcedNo = -1; } if (auto n = P("ctrl")) ctrl = ev(n).n() != 0; auto a = P("anim"); changeState(v); if (changed && a) setAnim(ev(a).n()); if (P("ctrl") && changed) ctrl = I("ctrl", ctrl) != 0; return; }
    if (t == "changeanim" || t == "changeanim2") { setAnim(I("value", anim), I("elem", 0)); return; }
    if (t == "ctrlset") { ctrl = I("value", ctrl) != 0; return; }
    auto parenVars = [&](bool add) -> bool {
        bool any = false;
        for (auto& kv : c.par) {
            const std::string& key = kv.first; size_t o = key.find('('); if (o == std::string::npos || key.back() != ')') continue;
            std::string nm = key.substr(0, o); while (!nm.empty() && nm.back() == ' ') nm.pop_back();
            if (nm != "var" && nm != "fvar" && nm != "sysvar" && nm != "sysfvar") continue;
            NP ix = parseExpr(key.substr(o + 1, key.size() - o - 2)); if (!ix) continue;
            int k = ev(ix.get()).n(); Val v = ev(kv.second.get()); if (v.bad()) continue; any = true;
            if (nm == "var") { if (k >= 0 && k < 60) vars[k] = add ? vars[k] + v.n() : v.n(); }
            else if (nm == "fvar") { if (k >= 0 && k < 40) fvars[k] = add ? fvars[k] + v.d() : v.d(); }
            else if (nm == "sysvar") { if (k >= 0 && k < 5) sysvars[k] = add ? sysvars[k] + v.n() : v.n(); }
            else { if (k >= 0 && k < 5) sysfvars[k] = add ? sysfvars[k] + v.d() : v.d(); }
        }
        return any; };
    if (t == "varset") {
        if (parenVars(false)) return;
        if (auto n = P("v")) { int k = ev(n).n(); if (k >= 0 && k < 60) { if (P("value")) vars[k] = I("value"); } }
        else if (auto n2 = P("fv")) { int k = ev(n2).n(); if (k >= 0 && k < 40) fvars[k] = D("value"); }
        else if (auto n3 = P("sysvar")) { int k = ev(n3).n(); if (k >= 0 && k < 5) sysvars[k] = I("value"); }
        else if (auto n4 = P("sysfvar")) { int k = ev(n4).n(); if (k >= 0 && k < 5) sysfvars[k] = D("value"); }
        else if (auto n5 = P("value")) ev(n5); // var(x) := y
        return; }
    if (t == "varadd") {
        if (parenVars(true)) return;
        if (auto n = P("v")) { int k = ev(n).n(); if (k >= 0 && k < 60) vars[k] += I("value"); }
        else if (auto n2 = P("fv")) { int k = ev(n2).n(); if (k >= 0 && k < 40) fvars[k] += D("value"); }
        else if (auto n3 = P("value")) ev(n3);
        return; }
    if (t == "varrangeset") { int a = I("first", 0), b = I("last", 59); int v = I("value"); for (int k = a; k <= b && k < 60; k++) if (k >= 0) vars[k] = v; if (P("fvalue")) { double f = D("fvalue"); for (int k = I("first", 0); k <= I("last", 39) && k < 40; k++) if (k >= 0) fvars[k] = f; } return; }
    if (t == "velset") { if (P("x")) vx = D("x"); if (P("y")) vy = D("y"); return; }
    if (t == "veladd") { vx += D("x"); vy += D("y"); return; }
    if (t == "velmul") { if (P("x")) vx *= D("x"); if (P("y")) vy *= D("y"); return; }
    if (t == "posset") { if (P("x")) x = D("x") + (W->scrL + W->scrR) / 2; if (P("y")) y = D("y"); return; }
    if (t == "posadd") { x += D("x") * facing; y += D("y"); return; }
    if (t == "posfreeze") return;
    if (t == "turn") { facing = -facing; return; }
    if (t == "sprpriority") { sprPri = I("value", sprPri); return; }
    if (t == "screenbound") { if (I("value", 0) == 0) noBound = true; return; }
    if (t == "width") { const Node* n = P("player"); if (!n) n = P("value"); if (n) { pushF = ev(listAt(n, 0)).d(); if (listAt(n, 1)) pushB = ev(listAt(n, 1)).d(); } return; }
    if (t == "stopsnd") { int ch = I("channel", -1); W->sounds.push_back({W->tick, slot, -1, 0, false, 0.f, ch < 0 ? -(slot + 1) : slot * 1000 + ch}); return; }
    if (t == "hitoverride") { int sl = std::max(0, std::min(7, I("slot", 0))); HitDef tmp; if (auto n = P("attr")) { std::string s; if (n->k == Node::List) { for (size_t i = 0; i < n->a.size(); i++) { if (i) s += ","; s += symText(n->a[i].get()); } } else s = symText(n); setHitFlags(tmp, s); }
        Ovr& o = ovr[sl]; o.state = tmp.attState; o.pairs = tmp.pairs; o.stateno = I("stateno", -1); o.time = I("time", 1); return; }
    if (t == "statetypeset") {
        if (auto n = P("statetype")) { int v = symState(symText(n)); if (v >= 0) statetype = v; }
        if (auto n = P("movetype")) { int v = symMove(symText(n)); if (v >= 0) movetype = v; }
        if (auto n = P("physics")) { int v = symPhys(symText(n)); if (v >= 0) physics = v; }
        return; }
    if (t == "lifeadd") { int v = I("value"); life += v; if (life > lifemax) life = lifemax; if (life < 0) life = 0; return; }
    if (t == "lifeset") { life = std::min(lifemax, std::max(0, I("value", life))); return; }
    if (t == "poweradd") { power = std::min(powermax, std::max(0, power + I("value"))); return; }
    if (t == "powerset") { power = std::min(powermax, std::max(0, I("value"))); return; }
    if (t == "defencemulset") { defMul = D("value", 1); return; }
    if (t == "attackmulset") { atkMul = D("value", 1); return; }
    if (t == "movehitreset") { moveHit = moveContact = moveGuarded = moveAge = 0; return; }
    if (t == "nothitby" || t == "hitby") { nhbTypes = 1; notHitByTime = I("time", 1); std::string v = P("value") ? symText(P("value")) : (P("value2") ? symText(P("value2")) : ""); nhbStates = (t == "nothitby") ? 1 : 2; (void)v; return; }
    if (t == "hitvelset") { if (I("x", 0)) vx = gh.xvel; if (I("y", 0)) vy = gh.yvel; return; }
    if (t == "hitfallset") { if (P("value") && I("value", -1) != -1) hitFall = I("value"); if (P("xvel")) gh.fallXvel = D("xvel"); if (P("yvel")) gh.fallYvel = D("yvel"); return; }
    if (t == "hitfallvel") { vx = gh.fallXvel; vy = gh.fallYvel; return; }
    auto sndRef = [&](const Node* n, bool& common, int& g, int& no, bool defCommon = false) -> bool {
        if (!n) return false; const Node* a0 = n, *a1 = nullptr; if (n->k == Node::List) { if (n->a.size() < 2) return false; a0 = n->a[0].get(); a1 = n->a[1].get(); } else return false;
        common = defCommon; std::string s; if (a0->k == Node::Call || a0->k == Node::Str) s = a0->s; else if (a0->k == Node::Un && a0->a.size() == 1) s = "";
        if (s.size() >= 2 && (s[0] == 'S' || s[0] == 's' || s[0] == 'F' || s[0] == 'f') && isdigit((unsigned char)s[1])) { common = s[0] == 'F' || s[0] == 'f'; g = atoi(s.c_str() + 1); } else g = ev(a0).n(); // S = do personagem, F = comum
        no = ev(a1).n(); return true; };
    if (t == "hitfalldamage") { life = std::max(0, life - gh.fallDamage); return; }
    auto parseHD = [&]() -> HitDef {
        HitDef h; h.active = true; h.hitsDone = 0;
        if (auto n = P("attr")) { std::string s; if (n->k == Node::List) { for (size_t i = 0; i < n->a.size(); i++) { if (i) s += ","; s += symText(n->a[i].get()); } } else s = symText(n); setHitFlags(h, s); }
        h.p1spr = I("p1sprpriority", 1); h.p2spr = I("p2sprpriority", 0);
        if (auto n = P("hitflag")) h.hitflag = symText(n);
        if (auto n = P("guardflag")) h.guardflag = symText(n);
        if (auto n = P("damage")) { h.dmgHit = ev(listAt(n, 0)).n(); h.dmgGuard = listAt(n, 1) ? ev(listAt(n, 1)).n() : 0; }
        if (auto n = P("pausetime")) { h.p1pause = ev(listAt(n, 0)).n(); h.p2shake = listAt(n, 1) ? ev(listAt(n, 1)).n() : 0; }
        if (auto n = P("guard.pausetime")) { h.gp1 = ev(listAt(n, 0)).n(); h.gp2 = listAt(n, 1) ? ev(listAt(n, 1)).n() : 0; } else { h.gp1 = h.p1pause; h.gp2 = h.p2shake; }
        if (auto n = P("animtype")) { std::string s = symText(n); h.animtype = s == "light" ? 0 : s == "medium" ? 1 : s == "hard" ? 2 : s == "back" ? 3 : s == "up" ? 4 : s == "diagup" ? 5 : (int)ev(n).n(); }
        if (auto n = P("ground.type")) { std::string s = symText(n); h.gType = s == "high" ? 1 : s == "low" ? 2 : s == "trip" ? 3 : s == "none" ? 0 : 1; }
        if (auto n = P("air.type")) { std::string s = symText(n); h.aType = s == "high" ? 1 : s == "low" ? 2 : s == "trip" ? 3 : 1; }
        h.slide = I("ground.slidetime", 0); h.gHitTime = I("ground.hittime", 0); h.aHitTime = I("air.hittime", 20); h.gGuardTime = I("guard.hittime", h.gHitTime);
        if (auto n = P("ground.velocity")) { h.gvx = ev(listAt(n, 0)).d(); h.gvy = listAt(n, 1) ? ev(listAt(n, 1)).d() : 0; }
        if (auto n = P("air.velocity")) { h.avx = ev(listAt(n, 0)).d(); h.avy = listAt(n, 1) ? ev(listAt(n, 1)).d() : 0; }
        if (auto n = P("guard.velocity")) { h.gGuardVx = ev(listAt(n, 0)).d(); }
        h.fall = I("fall", 0); if (auto n = P("fall.xvel")) h.fallXvel = ev(n).d(); h.fallYvel = D("fall.yvel", -4.5); h.fallRecover = I("fall.recover", 1); h.fallRecoverTime = I("fall.recovertime", 4);
        h.yaccel = D("yaccel", 0.35); h.ctrltime = I("ground.cornerpush.veloff", 0); h.p2facing = I("p2facing", 0);
        h.p1stateno = I("p1stateno", -1); h.p2stateno = I("p2stateno", -1); h.numHits = 1; h.hitAdd = I("numhits", 1); /* como no MUGEN: cada HitDef acerta uma vez; "numhits" so vale para o contador de combo (Numhits = 0 ainda acerta) */ h.id = I("id", 0); h.chainid = I("chainid", -1);
        h.esT = I("envshake.time", 0); h.esF = I("envshake.freq", 60); h.esA = D("envshake.ampl", -4); h.esP = D("envshake.phase", 0);
        h.fsT = I("fall.envshake.time", 0); h.fsF = I("fall.envshake.freq", 60); h.fsA = D("fall.envshake.ampl", -4); h.fsP = D("fall.envshake.phase", 0);
        h.guardDist = D("guard.dist", 0); h.kill = I("kill", 1); h.guardKill = I("guard.kill", 1);
        // poder como no MUGEN: quem bate ganha 0.7 do dano, quem apanha 0.6; no bloqueio, metade
        h.getPowerHit = (int)(h.dmgHit * 0.7); h.getPowerGuard = h.getPowerHit / 2; h.givePowerHit = (int)(h.dmgHit * 0.6); h.givePowerGuard = h.givePowerHit / 2;
        if (auto n = P("getpower")) { h.getPowerHit = ev(listAt(n, 0)).n(); h.getPowerGuard = listAt(n, 1) ? ev(listAt(n, 1)).n() : h.getPowerHit / 2; }
        if (auto n = P("givepower")) { h.givePowerHit = ev(listAt(n, 0)).n(); h.givePowerGuard = listAt(n, 1) ? ev(listAt(n, 1)).n() : h.givePowerHit / 2; }
        { auto sref = [&](const Node* n, bool& cm, int& no) { std::string s = refText(n); if (s.size() >= 2 && (s[0] == 's' || s[0] == 'S' || s[0] == 'f' || s[0] == 'F') && isdigit((unsigned char)s[1])) { cm = (s[0] == 'f' || s[0] == 'F'); no = atoi(s.c_str() + 1); } else { cm = true; no = ev(n).n(); } };
          if (auto n = P("sparkno")) sref(n, h.sparkC, h.sparkN); if (auto n = P("guard.sparkno")) sref(n, h.gSparkC, h.gSparkN);
          if (auto n = P("sparkxy")) { h.sparkX = ev(listAt(n, 0)).d(); if (listAt(n, 1)) h.sparkY = ev(listAt(n, 1)).d(); } }
        { bool cm; int g, no; if (sndRef(P("hitsound"), cm, g, no, true)) { h.hsC = cm; h.hsG = g; h.hsN = no; } if (sndRef(P("guardsound"), cm, g, no, true)) { h.gsC = cm; h.gsG = g; h.gsN = no; } }
        return h; };
    if (t == "hitdef") { hd = parseHD(); return; }
    if (t == "projectile") {
        Char* p = W->spawnHelper(this); if (!p) return; p->isProj = true; p->parent = this; p->ownKey = 0;
        p->hd = parseHD(); p->hd.numHits = std::max(1, I("projhits", 1)); p->hd.active = true; p->hd.hitsDone = 0;
        auto aref = [&](const char* k, int d, bool* fx) { auto n = P(k); if (!n) return d; std::string s = refText(n); if (s.size() >= 2 && (s[0] == 'f' || s[0] == 'F') && isdigit((unsigned char)s[1])) { if (fx) *fx = true; return atoi(s.c_str() + 1); } if (s.size() >= 2 && (s[0] == 's' || s[0] == 'S') && isdigit((unsigned char)s[1])) return atoi(s.c_str() + 1); return (int)ev(n).n(); };
        bool fxh = false; int pa = aref("projanim", 0, nullptr); p->pHitAnim = aref("projhitanim", -1, &fxh); p->pHitFx = fxh; p->pRemAnim = aref("projremanim", p->pHitAnim, nullptr); p->pCancelAnim = aref("projcancelanim", p->pRemAnim, nullptr);
        std::string pt = P("postype") ? symText(P("postype")) : "p1"; double ox = 0, oy = 0; if (auto n = P("offset")) { ox = ev(listAt(n, 0)).d(); if (listAt(n, 1)) oy = ev(listAt(n, 1)).d(); }
        Char* r0 = root ? root : this; Char* en = r0->enemy();
        p->facing = facing; if (pt == "p2" && en) { p->x = en->x + ox * en->facing; p->y = en->y + oy; p->facing = en->facing; } else if (pt == "front") { p->x = (facing > 0 ? W->scrR : W->scrL) + ox * facing; p->y = oy; } else if (pt == "back") { p->x = (facing > 0 ? W->scrL : W->scrR) + ox * facing; p->y = oy; } else { p->x = x + ox * facing; p->y = y + oy; }
        if (auto n = P("velocity")) { p->pvx = ev(listAt(n, 0)).d(); if (listAt(n, 1)) p->pvy = ev(listAt(n, 1)).d(); }
        if (auto n = P("accel")) { p->pax = ev(listAt(n, 0)).d(); if (listAt(n, 1)) p->pay = ev(listAt(n, 1)).d(); }
        if (auto n = P("velmul")) { p->pmx = ev(listAt(n, 0)).d(); if (listAt(n, 1)) p->pmy = ev(listAt(n, 1)).d(); }
        p->pRemoveTime = I("projremovetime", -1); p->pRemove = I("projremove", 1) != 0; p->pMiss = I("projmisstime", 0);
        if (auto n = P("projscale")) { p->drawScale = ev(listAt(n, 0)).d(); if (p->drawScale <= 0) p->drawScale = 1; }
        p->life = p->lifemax = 1000; p->stateno = -9999; p->movetype = MT_A; p->statetype = ST_A; p->ctrl = 0; p->helperId = I("projid", I("id", 0));
        p->setAnim(pa); return; }

    if (t == "pause" || t == "superpause") {
        bool sup = t == "superpause"; int tm = std::max(0, std::min(600, I("time", sup ? 30 : 0)));
        W->pauseT = tm; W->pauseMove = std::max(0, I("movetime", 0)); W->pauser = root ? root : this; W->pauseDark = sup && I("darken", 1) != 0;
        if (!sup) return;
        power = std::max(0, std::min(powermax, power + I("poweradd", 0)));
        { bool cm; int g, no; if (sndRef(P("sound"), cm, g, no)) W->sounds.push_back({W->tick, slot, g, no, cm, 1.0f}); }
        int an = 30; bool own = false;
        if (auto n = P("anim")) { std::string s = refText(n); if (s.size() >= 2 && (s[0] == 's' || s[0] == 'S') && isdigit((unsigned char)s[1])) { own = true; an = atoi(s.c_str() + 1); } else if (s.size() >= 2 && (s[0] == 'f' || s[0] == 'F') && isdigit((unsigned char)s[1])) an = atoi(s.c_str() + 1); else an = ev(n).n(); }
        double px = x, py = y; if (auto n = P("pos")) { px += ev(listAt(n, 0)).d() * facing; if (listAt(n, 1)) py += ev(listAt(n, 1)).d(); }
        size_t before = W->explods.size();
        if (an >= 0) { if (!own) W->spawnFx(this, an, px, py, facing); else if (cd->air.count(an)) { Explod e; e.owner = this; e.anim = an; e.x = px; e.y = py; e.facing = facing; e.removetime = -2; W->explods.push_back(e); } }
        if (W->explods.size() > before) { W->explods.back().superMove = true; W->explods.back().ontop = true; }
        return; }
    if (t == "afterimage") {
        aiT = I("time", 1); aiLen = std::max(1, std::min(60, I("length", 20))); aiGap = std::max(1, I("timegap", 1)); aiFgap = std::max(1, I("framegap", 4)); aiCount = 0; aiHist.clear();
        std::string tr = P("trans") ? symText(P("trans")) : "none"; aiTrans = tr.rfind("add", 0) == 0 ? 1 : tr == "sub" ? 2 : 0;
        auto rgb = [&](const char* k, double r, double g2, double b, float* out) { double v[3] = {r, g2, b}; if (auto n = P(k)) for (int i = 0; i < 3; i++) if (auto q = listAt(n, i)) v[i] = ev(q).d(); for (int i = 0; i < 3; i++) out[i] = (float)v[i]; };
        float bright[3], contrast[3], post[3], add[3], mul[3];
        rgb("palbright", 30, 30, 30, bright); rgb("palcontrast", 120, 120, 220, contrast); rgb("palpostbright", 0, 0, 0, post); rgb("paladd", 10, 10, 25, add);
        { double v[3] = {0.65, 0.65, 0.75}; if (auto n = P("palmul")) for (int i = 0; i < 3; i++) if (auto q = listAt(n, i)) v[i] = ev(q).d(); for (int i = 0; i < 3; i++) mul[i] = (float)v[i]; }
        for (int i = 0; i < 3; i++) { aiMul[i] = contrast[i] / 256.f; aiAdd[i] = bright[i] * contrast[i] / 65536.f + post[i] / 256.f; aiStepA[i] = add[i] / 256.f; aiStepM[i] = mul[i]; }
        return; }
    if (t == "afterimagetime") { aiT = I("time", I("value", 0)); if (aiT == 0) aiHist.clear(); return; }
    if (t == "envcolor") { W->envT = I("time", 1); W->envUnder = I("under", 0) != 0; for (int i = 0; i < 3; i++) W->envCol[i] = 255; if (auto n = P("value")) for (int i = 0; i < 3; i++) if (auto q = listAt(n, i)) W->envCol[i] = std::max(0, std::min(255, (int)ev(q).n())); return; }
    if (t == "bgpalfx" || t == "allpalfx") {
        int tm = I("time", 1); float add[3] = {0, 0, 0}, mul[3] = {1, 1, 1}, sn[3] = {0, 0, 0}; int per = 0;
        if (auto n = P("add")) for (int i = 0; i < 3; i++) if (auto q = listAt(n, i)) add[i] = (float)ev(q).d() / 256.f;
        if (auto n = P("mul")) for (int i = 0; i < 3; i++) if (auto q = listAt(n, i)) mul[i] = (float)ev(q).d() / 256.f;
        if (auto n = P("sinadd")) { for (int i = 0; i < 3; i++) if (auto q = listAt(n, i)) sn[i] = (float)ev(q).d() / 256.f; if (auto q = listAt(n, 3)) per = (int)ev(q).d(); }
        W->bgT = tm; W->bgPer = per; for (int i = 0; i < 3; i++) { W->bgAdd[i] = add[i]; W->bgMul[i] = mul[i]; W->bgSin[i] = sn[i]; }
        if (t == "allpalfx") for (Char* c : W->ch) { c->pfxT = tm ? tm : 1; c->pfxPer = per; for (int i = 0; i < 3; i++) { c->pfxAdd[i] = add[i]; c->pfxMul[i] = mul[i]; c->pfxSinA[i] = sn[i]; } }
        return; }
    if (t == "fallenvshake") { W->shake(gh.fsT, gh.fsF, gh.fsA, gh.fsP); gh.fsT = 0; return; }
    if (t == "helper") {
        if (!findState(I("stateno", 0))) return; // estado inexistente (ex.: trava anti-copia do personagem): nao cria nada
        Char* h = W->spawnHelper(this); if (!h) return;
        h->helperId = I("id", 0); h->ownKey = I("keyctrl", 0);
        h->ownClsn = I("ownclsnscale", 0) != 0; h->hsx = P("size.xscale") ? D("size.xscale") : 0; h->hsy = P("size.yscale") ? D("size.yscale") : 0;
        h->sizeOvr = sizeOvr; // MUGEN: o helper herda as medidas de quem o criou e aceita trocar qualquer size.*
        for (const char* k : {"size.head.pos", "size.mid.pos"}) if (auto n = P(k)) { if (listAt(n, 0)) h->sizeOvr[std::string(k) + ".x"] = ev(listAt(n, 0)); if (listAt(n, 1)) h->sizeOvr[std::string(k) + ".y"] = ev(listAt(n, 1)); }
        for (const char* k : {"size.ground.back", "size.ground.front", "size.air.back", "size.air.front", "size.height", "size.proj.doscale", "size.shadowoffset"}) if (P(k)) h->sizeOvr[k] = ev(P(k));
        int face = I("facing", 1); std::string pt = P("postype") ? symText(P("postype")) : "p1"; if (pt.empty()) pt = "p1";
        double px = 0, py = 0; if (auto n = P("pos")) { px = ev(listAt(n, 0)).d(); if (listAt(n, 1)) py = ev(listAt(n, 1)).d(); }
        Char* r0 = root ? root : this; Char* e = r0->enemy();
        if (pt == "p2" && e) { h->x = e->x + px * e->facing; h->y = e->y + py; h->facing = e->facing * face; }
        else if (pt == "front") { h->x = (facing > 0 ? W->scrR : W->scrL) + px * facing; h->y = py; h->facing = facing * face; }
        else if (pt == "back") { h->x = (facing > 0 ? W->scrL : W->scrR) + px * facing; h->y = py; h->facing = facing * face; }
        else if (pt == "left") { h->x = W->scrL + px; h->y = py; h->facing = face; }
        else if (pt == "right") { h->x = W->scrR + px; h->y = py; h->facing = face; }
        else { h->x = x + px * facing; h->y = y + py; h->facing = facing * face; }
        if (!h->enter(I("stateno", 0))) h->dead = true; // estado inexistente: nao deixa um clone parado
        h->ctrl = 1; return;
    }
    if (t == "destroyself") { dead = true; if (I("removeexplods", 0)) for (auto& e : W->explods) if (e.owner == this) e.dead = true; return; }
    if (t == "parentvarset" || t == "parentvaradd") {
        Char* p = parent; if (!p) return; bool add = t == "parentvaradd";
        if (auto n = P("v")) { int k = ev(n).n(); if (k >= 0 && k < 60) p->vars[k] = add ? p->vars[k] + I("value") : I("value"); }
        else if (auto n2 = P("fv")) { int k = ev(n2).n(); if (k >= 0 && k < 40) p->fvars[k] = add ? p->fvars[k] + D("value") : D("value"); }
        return; }
    if (t == "bindtoparent" || t == "bindtoroot" || t == "bindtotarget") {
        Char* tg = t == "bindtoparent" ? parent : t == "bindtoroot" ? (root ? root : parent) : (targets.empty() ? nullptr : targets[0]);
        if (!tg) return; bindTo = tg; bindTime = I("time", 1); bindFace = I("facing", 0);
        bindX = bindY = 0; if (auto n = P("pos")) { bindX = ev(listAt(n, 0)).d(); if (listAt(n, 1)) bindY = ev(listAt(n, 1)).d(); } return; }
    if (t == "targetstate" || t == "targetvelset" || t == "targetveladd" || t == "targetlifeadd" || t == "targetfacing" || t == "targetpoweradd" || t == "targetbind" || t == "targetdrop") {
        int tid = I("id", -1);
        for (Char* d : targets) { if (!d) continue;
            if (tid >= 0 && d->gh.hitid != tid) continue;
            if (t == "targetstate") { d->changeStateFrom(cd, I("value", d->stateno)); d->changed = false; }
            else if (t == "targetvelset") { if (P("x")) d->vx = D("x") * facing; if (P("y")) d->vy = D("y"); }
            else if (t == "targetveladd") { d->vx += D("x") * facing; d->vy += D("y"); }
            else if (t == "targetlifeadd") { int v = I("value"); d->life = std::max(0, std::min(d->lifemax, d->life + v)); }
            else if (t == "targetpoweradd") { d->power = std::max(0, std::min(d->powermax, d->power + I("value"))); }
            else if (t == "targetfacing") { int v = I("value"); d->facing = v > 0 ? facing : -facing; }
            else if (t == "targetbind") { d->bindTo = this; d->bindTime = I("time", 1); d->bindX = 0; d->bindY = 0; if (auto n = P("pos")) { d->bindX = ev(listAt(n, 0)).d(); if (listAt(n, 1)) d->bindY = ev(listAt(n, 1)).d(); } }
            else if (t == "targetdrop") { }
        }
        if (t == "targetdrop") targets.clear();
        return; }
    if (t == "explod") {
        Explod e; e.owner = this; e.id = I("id", 0); e.facing = facing;
        if (auto n = P("anim")) { std::string s = refText(n); if (s.size() >= 2 && (s[0] == 'f' || s[0] == 'F') && isdigit((unsigned char)s[1])) { e.fx = true; e.anim = atoi(s.c_str() + 1); } else if (s.size() >= 2 && (s[0] == 's' || s[0] == 'S') && isdigit((unsigned char)s[1])) e.anim = atoi(s.c_str() + 1); else e.anim = ev(n).n(); }
        std::string pt = P("postype") ? symText(P("postype")) : "p1"; double px = 0, py = 0; if (auto n = P("pos")) { px = ev(listAt(n, 0)).d(); if (listAt(n, 1)) py = ev(listAt(n, 1)).d(); }
        Char* r0 = root ? root : this; Char* en = r0->enemy();
        if (pt == "p2" && en) { e.x = en->x + px * en->facing; e.y = en->y + py; if (!P("facing") || I("facing", 1) > 0) e.facing = en->facing; else e.facing = -en->facing; }
        else if (pt == "left") { e.x = W->scrL + px; e.y = py; e.facing = I("facing", 1); }
        else if (pt == "right") { e.x = W->scrR + px; e.y = py; e.facing = I("facing", 1); }
        else if (pt == "front") { e.x = (facing > 0 ? W->scrR : W->scrL) + px * facing; e.y = py; e.facing = facing * I("facing", 1); }
        else if (pt == "back") { e.x = (facing > 0 ? W->scrL : W->scrR) + px * facing; e.y = py; e.facing = facing * I("facing", 1); }
        else { e.x = x + px * facing; e.y = y + py; e.facing = facing * I("facing", 1); e.bound = I("bindtime", 1); e.bx = px; e.by = py; }
        std::string space = P("space") ? symText(P("space")) : "";
        if (space == "screen") { e.scr = true; e.x = px; e.y = py; e.facing = I("facing", 1); e.bound = 0; }
        else if (space != "stage" && (pt == "left" || pt == "right" || pt == "front" || pt == "back")) {
            // MUGEN: posicao relativa a TELA (y contado do topo), nao ao chao
            bool right = pt == "right" || (pt == "front" && facing > 0) || (pt == "back" && facing < 0);
            e.scr = true; e.x = (right ? 320 : 0) + (pt == "back" && right ? -px : px); e.y = py; e.bound = 0;
            e.facing = (pt == "back" ? facing : 1) * I("facing", 1);
        }
        if (auto n = P("vel")) { e.vx = ev(listAt(n, 0)).d() * e.facing; if (listAt(n, 1)) e.vy = ev(listAt(n, 1)).d(); }
        if (auto n = P("accel")) { e.ax = ev(listAt(n, 0)).d() * e.facing; if (listAt(n, 1)) e.ay = ev(listAt(n, 1)).d(); }
        e.ang = D("angle"); e.removetime = I("removetime", -2); e.bindtime = I("bindtime", 1); e.ontop = I("ontop", 0) != 0; e.prio = I("sprpriority", 0);
        if (auto n = P("trans")) { std::string s = symText(n); e.trans = s.rfind("add", 0) == 0 ? 1 : s == "sub" ? 2 : 0; }
        if (I("ownpal", 0)) if (auto n = P("remappal")) { e.rpG = (int)ev(listAt(n, 0)).d(); e.rpI = listAt(n, 1) ? (int)ev(listAt(n, 1)).d() : 0; }
        if (auto n = P("scale")) { e.sx = ev(listAt(n, 0)).d(); if (listAt(n, 1)) e.sy = ev(listAt(n, 1)).d(); else e.sy = e.sx; if (e.sx == 0) e.sx = 1; if (e.sy == 0) e.sy = 1; }
        if (e.anim < 0 || (e.fx && !(W->fxAir && W->fxAir->count(e.anim)))) return;
        if (auto n = P("trans")) { std::string s = symText(n); if (s == "addalpha") { if (auto an = P("alpha")) e.alpha = std::max(0.0, std::min(1.0, ev(listAt(an, 0)).d() / 256.0)); } }
        if (P("bindtime") == nullptr) e.bindtime = 1;
        W->explods.push_back(e); return; }
    if (t == "removeexplod") { int eid = I("id", -1); for (auto& e : W->explods) if (e.owner == this && (eid < 0 || e.id == eid)) e.dead = true; return; }
    if (t == "playsnd") { bool cm; int g, no; if (sndRef(P("value"), cm, g, no)) { World::Snd s{W->tick, slot, g, no, cm, 1.0f}; if (auto vn = P("volumescale")) s.vol = std::max(0.f, (float)ev(vn).d() / 100.f); if (auto cn = P("channel")) { int ch = ev(cn).n(); if (ch >= 0) s.chan = slot * 1000 + ch; } W->sounds.push_back(s); } return; }
    if (t == "varrandom") { int v = I("v", 0); int lo = 0, hi = 1000; if (auto n = P("range")) { if (listAt(n, 1)) { lo = ev(listAt(n, 0)).n(); hi = ev(listAt(n, 1)).n(); } else hi = ev(listAt(n, 0)).n(); } if (v >= 0 && v < 60 && hi >= lo) vars[v] = lo + (int)(W->rand() % (uint32_t)(hi - lo + 1)); return; }
    if (t == "trans") { std::string s = P("trans") ? symText(P("trans")) : "default"; if (s.rfind("addalpha", 0) == 0) { ctrans = 1; if (auto an = P("alpha")) calpha = std::max(0.0, std::min(1.0, ev(listAt(an, 0)).d() / 256.0)); } else if (s.rfind("add", 0) == 0) { ctrans = 1; if (s == "add1") calpha = 0.6; } else if (s.rfind("sub", 0) == 0) ctrans = 2; else if (s == "none") ctrans = 3; return; }
    if (t == "remappal") { auto s = P("source"); auto d = P("dest"); if (s && d && listAt(d, 1) && listAt(s, 1)) { int sg = ev(listAt(s, 0)).n(); if (sg == 1) { Char* r = root ? root : this; r->rmG = ev(listAt(d, 0)).n(); r->rmI = ev(listAt(d, 1)).n(); } else { rsG = sg; rsI = ev(listAt(s, 1)).n(); rdG = ev(listAt(d, 0)).n(); rdI = ev(listAt(d, 1)).n(); } } return; }
    if (t == "gravity") { vy += constD("movement.yaccel", 0.44); return; }
    if (t == "assertspecial") { for (const char* k : {"flag", "flag2", "flag3"}) if (auto n = P(k)) { std::string s = symText(n); if (s == "invisible") asp |= 1; else if (s == "noshadow") asp |= 2; else if (s == "intro") asp |= 4; else if (s == "nobardisplay") asp |= 8; else if (s == "noko") asp |= 16; else if (s == "nobg") asp |= 32; else if (s == "nofg") asp |= 64; } return; }
    if (t == "playerpush") { if (P("value") && I("value", 1) == 0) noPush = true; return; }
    if (t == "modifyexplod") { int eid = I("id", -1); for (auto& e : W->explods) if (!e.dead && e.owner == this && (eid < 0 || e.id == eid)) {
        if (auto n = P("pos")) { e.bx = ev(listAt(n, 0)).d(); if (listAt(n, 1)) e.by = ev(listAt(n, 1)).d(); if (!e.bound) { e.x = e.owner->x + e.bx * e.owner->facing; e.y = e.owner->y + e.by; } }
        if (auto n = P("vel")) { e.vx = ev(listAt(n, 0)).d() * e.facing; if (listAt(n, 1)) e.vy = ev(listAt(n, 1)).d(); } if (auto n = P("accel")) { e.ax = ev(listAt(n, 0)).d() * e.facing; if (listAt(n, 1)) e.ay = ev(listAt(n, 1)).d(); }
        if (auto n = P("scale")) { e.sx = ev(listAt(n, 0)).d(); e.sy = listAt(n, 1) ? ev(listAt(n, 1)).d() : e.sx; } if (P("removetime")) e.removetime = I("removetime", -2); if (P("bindtime")) e.bindtime = I("bindtime", 1); } return; }
    if (t == "angleset") { if (P("value")) angVal = D("value"); return; }
    if (t == "angleadd") { if (P("value")) angVal += D("value"); return; }
    if (t == "anglemul") { if (P("value")) angVal *= D("value"); return; }
    if (t == "angledraw") { drawAng = P("value") ? D("value") : angVal; if (auto n = P("scale")) { drawSX = ev(listAt(n, 0)).d(); drawSY = listAt(n, 1) ? ev(listAt(n, 1)).d() : drawSX; if (drawSX == 0) drawSX = 1; if (drawSY == 0) drawSY = 1; } return; }
    if (t == "envshake") { W->shakeT = I("time", 1); W->shakeFreq = I("freq", 60); W->shakeAmp = P("ampl") ? D("ampl") : -4; W->shakePh = D("phase"); return; }
    if (t == "palfx") { pfxT = I("time", 1); if (pfxT == 0) pfxT = 1; for (int i = 0; i < 3; i++) { pfxAdd[i] = 0; pfxMul[i] = 1; pfxSinA[i] = 0; } pfxPer = 0;
        if (auto n = P("add")) for (int i = 0; i < 3; i++) if (auto q = listAt(n, i)) pfxAdd[i] = (float)ev(q).d() / 256.f;
        if (auto n = P("mul")) for (int i = 0; i < 3; i++) if (auto q = listAt(n, i)) pfxMul[i] = (float)ev(q).d() / 256.f;
        if (auto n = P("sinadd")) { for (int i = 0; i < 3; i++) if (auto q = listAt(n, i)) pfxSinA[i] = (float)ev(q).d() / 256.f; if (auto q = listAt(n, 3)) pfxPer = (int)ev(q).d(); }
        return; }
    if (t == "reversaldef") { // contra-ataque: o Clsn1 daqui pega o Clsn1 do golpe do outro
        if (rv.active) return; HitDef r = parseHD(); r.attState = 0; r.pairs = 0; std::string s;
        if (auto n = P("reversal.attr")) { if (n->k == Node::List) { for (size_t i = 0; i < n->a.size(); i++) { if (i) s += ","; s += symText(n->a[i].get()); } } else s = symText(n); }
        setHitFlags(r, s); r.active = true; r.hitsDone = 0; if (!P("sparkno")) r.sparkN = -1; rv = r; return; }
    if (t == "offset") { if (P("x")) offX = D("x"); if (P("y")) offY = D("y"); return; }
    if (t == "makedust") { int sp = std::max(1, I("spacing", 3)); if (time % sp) return; double px = 0, py = 0; if (auto n = P("pos")) { px = ev(listAt(n, 0)).d(); if (listAt(n, 1)) py = ev(listAt(n, 1)).d(); } W->spawnFx(this, 120, x + px * facing, y + py, facing); return; }
    if (t == "gamemakeanim") { double px = 0, py = 0; if (auto n = P("pos")) { px = ev(listAt(n, 0)).d(); if (listAt(n, 1)) py = ev(listAt(n, 1)).d(); }
        int rnd = I("random", 0); if (rnd > 0) { W->rng = W->rng * 1103515245u + 12345u; px += (int)((W->rng >> 16) % (unsigned)rnd) - rnd / 2; W->rng = W->rng * 1103515245u + 12345u; py += (int)((W->rng >> 16) % (unsigned)rnd) - rnd / 2; }
        size_t had = W->explods.size(); W->spawnFx(this, I("value", 0), x + px * facing, y + py, facing); if (W->explods.size() > had) W->explods.back().prio = I("under", 0) ? -5 : 5; return; }
    if (t == "zoom") { W->zoomOn = true; W->zoomS = P("scale") ? D("scale") : 1.0; W->zoomX = W->zoomY = 0; if (auto n = P("pos")) { W->zoomX = ev(listAt(n, 0)).d(); if (listAt(n, 1)) W->zoomY = ev(listAt(n, 1)).d(); } return; }
    if (t == "forcefeedback") { // vibra o controle de quem executa (self = 0: o do adversario)
        const int who = (I("self", 1) != 0 ? slot : 1 - slot) & 1; if (auto n = P("waveform")) if (symText(n) == "off") { W->rumbleT[who] = 0; return; }
        double amp = 128; if (auto n = P("ampl")) amp = ev(listAt(n, 0)).d();
        W->rumbleT[who] = std::max(0, std::min(600, I("time", 60))); W->rumbleA[who] = (float)(std::max(0.0, std::min(255.0, amp)) / 255.0); return; }
    static const char* ignored[] = {
        "null", "displaytoclipboard",
        "appendtoclipboard", "clearclipboard", "dispositionmod", nullptr};
    for (int i = 0; ignored[i]; i++) if (t == ignored[i]) return;
    W->unknownCtrl.insert(t);
}

// ======================================================= fisica + tick
inline void Char::physicsStep() {
    if (physics == PH_S) { vx *= constD("movement.stand.friction", 0.85); if (fabs(vx) < 1.0) { /* limiar */ } vy = 0; }
    else if (physics == PH_C) { vx *= constD("movement.crouch.friction", 0.82); }
    x += vx * facing; y += vy;
    if (physics == PH_A) vy += constD("movement.yaccel", 0.44); // como no MUGEN: move e depois acelera
}

inline bool Char::inGuardDist() {
    Char* e = enemy(); if (!e || !e->hd.active) return false;
    double gd = e->hd.guardDist > 0 ? e->hd.guardDist : e->constD("size.attack.dist", 160);
    return fabs(e->x - x) < gd;
}

// Acoes basicas embutidas no motor (andar, agachar, pular, frear, guardar)
inline void Char::basicActions() {
    int k = heldKeys(hist[hhead]); bool U = k & K_U, D = k & K_D, F = k & K_R, B = k & K_L;
    if (hitpause > 0) return;
    if (ctrl) {
        if (statetype == ST_S && U) { if (stateno != 40) changeState(40); }
        else if (statetype == ST_S && D) { if (stateno != 10) { if (stateno != 100) vx = 0; changeState(10); } }
        else if (statetype == ST_C && !D) { if (stateno != 12) changeState(12); }
        else if (statetype == ST_S && (F != ((!inGuardDist()) && B))) { if (stateno != 20) changeState(20); }
    }
    if (stateno == 20 && (B == F)) changeState(0);
    // inicio de guarda
    if (ctrl && !inGuardState() && inGuardDist() && B && (statetype == ST_S || statetype == ST_C) && movetype == MT_I) changeState(120);
}

inline void Char::tickProj() {
    if (hitpause > 0) { hitpause--; return; } asp = 0; ctrans = 0; calpha = 1; time++;
    const Anim* an = curAnim(); double dur = 0; bool inf = false; if (an) { for (auto& fr : an->f) { if (fr.time < 0) inf = true; else dur += fr.time; } }
    if (pState == 0) {
        if (!an || an->f.empty()) { dead = true; return; }
        if (hd.hitsDone >= hd.numHits) {
            if (!pRemove) { hd.hitsDone = 0; pCool = std::max(pMiss, 8); hd.active = false; }
            else { pState = 1; pStateT = 0; hd.active = false; pvx = pvy = 0; if (pHitFx) { W->spawnFx(this, pHitAnim, x, y, facing); dead = true; return; } if (pHitAnim >= 0 && cd->air.count(pHitAnim)) setAnim(pHitAnim); else { dead = true; return; } return; } }
        if (pCool > 0 && --pCool == 0) hd.active = true;
        x += pvx * facing; y += pvy; pvx = pvx * pmx + pax; pvy = pvy * pmy + pay; x = x; 
        if (pRemoveTime >= 0 && time >= pRemoveTime) { pState = 2; pStateT = 0; hd.active = false; pvx = pvy = 0; if (pRemAnim >= 0 && cd->air.count(pRemAnim)) setAnim(pRemAnim); else { dead = true; return; } return; }
        if (x < W->stageL - 150 || x > W->stageR + 150 || y < -600 || y > 200) { dead = true; return; }
        stepAnim(); return;
    }
    pStateT++; stepAnim(); if (!inf && pStateT >= (int)dur) dead = true; else if (pStateT > 60) dead = true;
}

inline void Char::tick() {
    if (isProj) { tickProj(); return; }
    born = true; noBound = false; pushF = pushB = 0; noPush = false;
    // na pausa do impacto o MUGEN mantem invisivel/transparencia/angulo; zerar aqui fazia ajudantes ocultos aparecerem como copias
    if (hitpause <= 0) { offX = offY = 0; asp = 0; ctrans = 0; calpha = 1; drawAng = 0; drawSX = drawSY = 1; } if (pfxT > 0) { if (--pfxT == 0) { for (int i = 0; i < 3; i++) { pfxAdd[i] = 0; pfxMul[i] = 1; pfxSinA[i] = 0; } } }
    changed = false;
    updateCommands();
    if (hitshakeLeft > 0) hitshakeLeft--;
    if (bindTo && bindTime != 0) {
        x = bindTo->x + bindX * bindTo->facing; y = bindTo->y + bindY; if (bindFace) facing = bindTo->facing * bindFace; if (bindTime > 0) bindTime--; if (bindTime == 0) bindTo = nullptr; }
    if (!isHelper && (stateno == 0 || stateno == 11 || stateno == 20 || stateno == 10 || stateno == 12 || stateno == 52 || stateno == 100)) { Char* e = enemy(); if (e && e->x != x) { int nf = e->x > x ? 1 : -1; if (nf != facing) { facing = nf; if (stateno != 52) vx = vx; } } }
    changed = false; if (!isHelper || ownKey) basicActions(); changed = false;
    // -3, -2, -1, depois estado atual
    for (int blk = -3; blk <= -1; blk++) { if (isHelper && !(blk == -1 && ownKey)) continue; if (blk == -3 && inOtherState()) continue; /* MUGEN: -3 nao roda com os estados de outro jogador */ changed = false; runBlock(blk, false); }
    for (int guard = 0; guard < 10; guard++) {
        changed = false; int before = stateno; (void)before;
        runBlock(stateno, true);
        if (!changed) break;
    }
    if (!isHelper && life <= 0 && stateno != 5150 && movetype != MT_I + 99) { if (cd->states.count(5150) && stateno != 5150 && !(stateno >= 5150 && stateno <= 5160)) changeState(5150); }
    if (hitpause > 0) { hitpause--; return; }
    if (moveContact && moveAge++ > 0) { moveContact++; if (moveHit) moveHit++; if (moveGuarded) moveGuarded++; }
    if (!isHelper && stateno == 5110 && time >= 1 && life > 0 && cd->states.count(5120)) { changed = false; changeState(5120); changed = false; }
    physicsStep();
    if (physics == PH_A && vy > 0 && y >= 0 && stateno != 105) { changed = false; changeState(52); }
    stepAnim(); time++;
    if (hitTimeLeft > 0) hitTimeLeft--;
    if (notHitByTime > 0 && --notHitByTime == 0) nhbStates = 0;
    for (auto& o : ovr) if (o.time > 0) o.time--;
    // chao
    if (statetype != ST_A && (physics == PH_S || physics == PH_C) && y > 0) y = 0;
    recordAfterImage();
}

inline void Char::recordAfterImage() {
    if (aiT == 0) { aiHist.clear(); return; }
    if (aiT > 0) aiT--;
    const Anim* an = curAnim(); if (!an || an->f.empty() || (aiCount++ % aiGap) != 0) return;
    const AFrame& f = an->f[std::min<int>(animFrame, (int)an->f.size() - 1)];
    aiHist.push_front({f.g, f.n, x + f.x * scaleX() * drawScale * drawSX * facing, y + f.y * scaleY() * drawScale * drawSY, drawScale * drawSX, drawScale * drawSY, drawAng * (facing < 0 ? -1 : 1), (facing < 0) != (f.flipH != 0)});
    while ((int)aiHist.size() > aiLen) aiHist.pop_back();
}

// ======================================================= golpes
inline bool World::overlap(const Char& a, const Char& b, int& hitId, bool bAttack) {
    (void)hitId; const Anim* aa = a.curAnim(); const Anim* ba = b.curAnim(); if (!aa || !ba || aa->f.empty() || ba->f.empty()) return false;
    const AFrame& fa = aa->f[a.animFrame]; const AFrame& fb = ba->f[b.animFrame];
    auto tr = [](const Char& c, const Box& bx, int& l, int& t, int& r, int& bt) {
        // MUGEN: o Clsn segue a escala do personagem dono da animacao, nao o size.xscale do Helper (salvo ownclsnscale)
        double s = c.ownClsn && c.hsx != 0 ? c.hsx : c.cd->xscale, sy = c.ownClsn && c.hsy != 0 ? c.hsy : c.cd->yscale; int x1 = (int)(bx.x1 * s), x2 = (int)(bx.x2 * s);
        if (c.facing > 0) { l = (int)c.x + x1; r = (int)c.x + x2; } else { l = (int)c.x - x2; r = (int)c.x - x1; }
        t = (int)c.y + (int)(bx.y1 * sy); bt = (int)c.y + (int)(bx.y2 * sy); };
    for (auto& ba1 : fa.c1) for (auto& bb2 : (bAttack ? fb.c1 : fb.c2)) {
        int l1, t1, r1, b1, l2, t2, r2, b2; tr(a, ba1, l1, t1, r1, b1); tr(b, bb2, l2, t2, r2, b2);
        if (l1 <= r2 && l2 <= r1 && t1 <= b2 && t2 <= b1) return true;
    }
    return false;
}

inline void World::resolveHits() {
    std::vector<Char*> snapA = ch;
    for (Char* a : snapA) {
        if (!a->hd.active || a->hitpause > 0 || a->hd.hitsDone >= a->hd.numHits) continue;
        std::vector<Char*> snapD = ch; for (Char* d : snapD) {
            if (d == a || d->slot == a->slot || d->isHelper) continue;
            if (d->rv.active && d->rv.hitsDone == 0 && (d->rv.attState & a->hd.attState) && (d->rv.pairs & a->hd.pairs)) { int rh = 0; if (overlap(*d, *a, rh, true)) {
                const HitDef r = d->rv; d->rv.hitsDone = 1; a->hd.hitsDone = a->hd.numHits;
                d->moveContact = 1; d->moveHit = 1; d->moveAge = 0; d->hitCount++; d->hitpause = r.p1pause; a->hitpause = r.p2shake;
                if (r.hsG >= 0) sounds.push_back({tick, d->slot, r.hsG, r.hsN, r.hsC, 1.0f});
                if (r.sparkN >= 0) { if (r.sparkC) spawnFx(d, r.sparkN, a->x, d->y + r.sparkY, d->facing); }
                d->targets.clear(); d->targets.push_back(a);
                if (r.p2stateno >= 0 && !a->isProj && !a->isHelper) { a->changeStateFrom(d->cd, r.p2stateno); a->movetype = MT_H; a->changed = false; }
                if (r.p1stateno >= 0) { d->changeState(r.p1stateno); d->changed = false; }
                break; } }
            if (d->nhbStates == 1 && d->notHitByTime > 0) continue;
            int hid = 0; if (!overlap(*a, *d, hid)) continue;
            const HitDef& h = a->hd;
            // hitflag vs estado do alvo
            const std::string& f = h.hitflag; auto has = [&](char c2) { return f.find(c2) != std::string::npos; };
            bool can = d->statetype == ST_A ? has('a') : d->statetype == ST_C ? (has('l') || has('m')) : d->statetype == ST_S ? (has('h') || has('m')) : has('d');
            if (d->movetype == MT_H && d->hitFall && !has('f')) can = false;
            if (!can) continue;
            { bool over = false; for (auto& o : d->ovr) if (o.time != 0 && o.stateno >= 0 && (o.state & h.attState) && (o.pairs & h.pairs)) { a->moveContact = 1; a->moveAge = 0; a->hd.hitsDone++; d->changeState(o.stateno); d->changed = false; over = true; break; } if (over) break; }
            // defesa
            bool guard = false; const std::string& gf = h.guardflag;
            int dk = heldKeys(d->hist[d->hhead]); bool dBack = dk & K_L;
            if (!gf.empty() && d->statetype != ST_A && dBack && (d->inGuardState() || (d->movetype == MT_I && (d->ctrl || d->stateno == 52)))) {
                guard = (d->statetype == ST_S && (gf.find('h') != std::string::npos || gf.find('m') != std::string::npos)) ||
                        (d->statetype == ST_C && (gf.find('l') != std::string::npos || gf.find('m') != std::string::npos));
            }
            int dmg = guard ? h.dmgGuard : h.dmgHit;
            { const Char* ar = a->root ? a->root : a; double atk = ar->constD("data.attack", 100) / 100.0, def = d->constD("data.defence", 100) / 100.0; if (d->movetype == MT_H && d->hitFall) def *= 1.0 + d->constD("data.fall.defence_up", 50) / 100.0;
              dmg = (int)lround(dmg * atk * a->atkMul / std::max(0.01, def * d->defMul)); }
            d->life = std::max((guard ? h.guardKill : h.kill) || d->life <= 0 ? 0 : 1, d->life - dmg);
            if (guard) d->koType = 4; else d->koType = (h.pairs & 0222) ? 3 : (h.pairs & 0700) ? 2 : (h.pairs & 070) ? 1 : 0;
            if (!guard) { d->combo = (d->movetype == MT_H ? d->combo : 0) + h.hitAdd; d->comboAge = 0; }
            d->gh = GetHit(); d->gh.damage = dmg; d->gh.animtype = h.animtype; d->gh.fsT = h.fsT; d->gh.fsF = h.fsF; d->gh.fsA = h.fsA; d->gh.fsP = h.fsP; if (!guard) shake(h.esT, h.esF, h.esA, h.esP); d->gh.groundtype = h.gType; d->gh.airtype = h.aType;
            d->gh.xvel = d->statetype == ST_A ? h.avx : h.gvx; d->gh.yvel = d->statetype == ST_A ? h.avy : h.gvy;
            if (guard) d->gh.xvel = h.gGuardVx != 0 ? h.gGuardVx : h.gvx * 0.7;
            d->gh.slidetime = h.slide ? h.slide : h.gHitTime; d->gh.hitid = h.id; d->gh.chainid = h.chainid; d->gh.guarded = guard; d->gh.fall = h.fall; d->hitFall = h.fall;
            d->gh.fallXvel = h.fallXvel < -1e8 ? d->gh.xvel : h.fallXvel; d->gh.fallYvel = h.fallYvel; d->gh.yaccel = h.yaccel; d->gh.fallRecover = h.fallRecover; d->gh.fallRecoverTime = h.fallRecoverTime;
            d->gh.ctrltime = h.gGuardCtrl; d->gh.hittime = d->statetype == ST_A ? h.aHitTime : (guard ? h.gGuardTime : h.gHitTime);
            d->hitTimeLeft = d->gh.hittime;
            d->facing = -a->facing;
            int p1 = guard ? h.gp1 : h.p1pause, p2 = guard ? h.gp2 : h.p2shake;
            a->hitpause = p1; d->hitpause = p2; d->hitshakeLeft = p2;
            if (guard) sounds.push_back({tick, a->slot, h.gsG, h.gsN, h.gsC, 1.0f}); else sounds.push_back({tick, a->slot, h.hsG, h.hsN, h.hsC, 1.0f});
            { int sn = guard ? (h.gSparkN >= 0 ? h.gSparkN : (int)a->constD("data.guard.sparkno", 40)) : (h.sparkN >= 0 ? h.sparkN : (int)a->constD("data.sparkno", 2)); bool sc = guard ? h.gSparkC : h.sparkC;
              if (sc) spawnFx(a, sn, d->x + d->frontW() * d->facing - h.sparkX * a->facing, a->y + h.sparkY, a->facing); else if (a->cd->air.count(sn)) { Explod e; e.owner = a; e.anim = sn; e.x = d->x + d->frontW() * d->facing - h.sparkX * a->facing; e.y = a->y + h.sparkY; e.facing = a->facing; e.bound = 0; explods.push_back(e); } }
            if (a->isProj && a->parent) { Char* pr = a->parent; pr->moveAge = 0; pr->moveContact = 1; if (guard) pr->moveGuarded = 1; else pr->moveHit = 1; pr->hitCount++; pr->power = std::min(pr->powermax, pr->power + (guard ? h.getPowerGuard : h.getPowerHit)); }
            a->moveAge = 0; a->moveContact = 1; if (guard) a->moveGuarded = 1; else a->moveHit = 1; a->hitCount++; a->hd.hitsDone++; a->uniqHit++;
            a->power = std::min(a->powermax, a->power + (guard ? h.getPowerGuard : h.getPowerHit));
            d->power = std::min(d->powermax, d->power + (guard ? h.givePowerGuard : h.givePowerHit));
            int target = guard ? (d->statetype == ST_C ? 152 : d->statetype == ST_A ? 154 : 150) : (d->statetype == ST_C ? 5010 : d->statetype == ST_A ? 5020 : 5000);
            if (h.p2stateno >= 0) target = h.p2stateno;
            if (a->hd.hitsDone <= 1) { a->targets.clear(); if (a->root) a->root->targets.clear(); }
            a->targets.push_back(d); { Char* ro = a->root ? a->root : nullptr; if (ro) ro->targets.push_back(d); }
            a->sprPri = h.p1spr; d->sprPri = h.p2spr;
            if (h.p2stateno >= 0) d->changeStateFrom(a->isProj && a->parent ? a->parent->cd : a->cd, target); else { d->scd = nullptr; d->forcedNo = -1; /* golpe comum: volta aos estados do proprio personagem */ d->changeState(target); } d->movetype = MT_H; d->changed = false;
            { int hp = d->hitpause; d->hitpause = 0; for (int gd = 0; gd < 4; gd++) { d->changed = false; d->runBlock(d->stateno, true); if (!d->changed) break; } d->hitpause = hp; d->changed = false; }
            if (h.p1stateno >= 0) { a->changeState(h.p1stateno); a->changed = false; }
            break;
        }
    }
}

inline Char* World::spawnHelper(Char* owner) {
    Char* r0 = owner->root ? owner->root : owner;
    int n = 0; for (Char* c : ch) if (c->isHelper && !c->isProj && !c->dead && c->root == r0) n++; if (n >= 56) return nullptr;
    pool.emplace_back(new Char()); Char* h = pool.back().get();
    h->W = this; h->cd = owner->cd; h->slot = owner->slot; h->id = 58 + (int)pool.size(); // unico, como no MUGEN
    h->name = owner->name + "_helper";
    h->isHelper = true; h->parent = owner; h->root = r0; h->life = h->lifemax = 1000; h->facing = owner->facing;
    for (auto& f : h->hist) { f.mask = 0; f.facing = owner->facing; }
    ch.push_back(h); return h;
}

inline void World::spawnFx(Char* owner, int no, double x, double y, int facing) {
    if (!fxAir || !fxAir->count(no)) return; Explod e; e.owner = owner; e.fx = true; e.anim = no; e.x = x; e.y = y; e.facing = facing; e.bound = 0; e.removetime = -2; explods.push_back(e);
}

inline void World::cleanup() {
    for (Char* c : ch) if (c->isHelper && c->dead) for (Char* o : ch) { for (auto& tg : o->targets) if (tg == c) tg = nullptr; if (o->bindTo == c) o->bindTo = nullptr; }
    ch.erase(std::remove_if(ch.begin(), ch.end(), [](Char* c) { return c->isHelper && c->dead; }), ch.end());
    explods.erase(std::remove_if(explods.begin(), explods.end(), [](const Explod& e) { return e.dead; }), explods.end());
}

inline void World::step() {
    tick++; zoomOn = false; for (int i = 0; i < 2; i++) if (rumbleT[i] > 0) rumbleT[i]--;
    // pause/superpause: so quem pediu (e seus helpers) se move, e apenas durante o movetime
    bool paused = pauseT > 0; Char* mover = paused && pauseMove > 0 ? pauser : nullptr;
    if (paused) { pauseT--; if (pauseMove > 0) pauseMove--; }
    { for (size_t ci = 0; ci < ch.size() && ci < 400; ci++) { Char* c = ch[ci]; /* helper criado agora roda no mesmo quadro, como no MUGEN */ if (c->dead) continue; if (!paused || (mover && (c == mover || c->root == mover))) c->tick(); else if (!c->isHelper) c->updateCommands(); } }
    if (!paused || mover) resolveHits();
    if (envT > 0) envT--;
    if (bgT > 0) bgT--;
    for (auto& e : explods) {
        if (e.dead || !e.owner) { e.dead = true; continue; }
        if (paused && !e.superMove && !(mover && (e.owner == mover || e.owner->root == mover))) continue;
        const Anim* a = nullptr; { const AirMap* am = e.fx ? fxAir : &e.owner->cd->air; if (am) { auto it = am->find(e.anim); if (it != am->end()) a = &it->second; } }
        if (e.bound != 0) { e.x = e.owner->x + e.bx * e.owner->facing; e.y = e.owner->y + e.by; if (e.bound > 0) e.bound--; }
        else { e.x += e.vx; e.y += e.vy; e.vx += e.ax; e.vy += e.ay; }
        e.time++;
        if (e.removetime >= 0 && e.time >= e.removetime) e.dead = true;
        if (!a || a->f.empty()) { e.dead = true; continue; }
        e.ftime++; const AFrame& f = a->f[e.frame];
        if (f.time >= 0 && e.ftime >= f.time) {
            e.ftime = 0; e.frame++;
            if (e.frame >= (int)a->f.size()) { if (e.removetime == -2) e.dead = true; e.frame = std::min(a->loopstart, (int)a->f.size() - 1); }
        }
    }
    cleanup();
    // empurrao
    if (ch.size() >= 2) {
        Char* a = ch[0]; Char* b = ch[1];
        double dist = fabs(a->x - b->x), min = a->frontW() + b->frontW() + a->pushF + b->pushF;
        if (dist < min && fabs(a->y - b->y) < 40) { double push = (min - dist) / 2; if (a->x <= b->x) { a->x -= push; b->x += push; } else { a->x += push; b->x -= push; } }
    }
    for (Char* c : ch) { if (c->isHelper) continue; if (c->x < stageL) c->x = stageL; if (c->x > stageR) c->x = stageR; }
}

} // namespace mgn

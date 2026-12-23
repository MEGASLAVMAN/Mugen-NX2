// Menus: selecao de personagem/cenario, pausa, resultado. Independente de plataforma.
#pragma once
#include <set>
#include <cmath>
#include "game.hpp"
#include "storyboard.hpp"
#include "selscreen.hpp"
#include <dirent.h>
#include <sys/stat.h>
#include <memory>

namespace mgn {

enum { B_UP = 1, B_DOWN = 2, B_LEFT = 4, B_RIGHT = 8, B_OK = 16, B_BACK = 32, B_START = 64, B_L = 128, B_R = 256 };
struct Input { unsigned down[2] = {0, 0}; unsigned held[2] = {0, 0}; int fight[2] = {0, 0}; bool pad2 = false; };

inline std::vector<std::string> listDir(const std::string& p, bool dirs) {
    std::vector<std::string> r; DIR* d = opendir(p.c_str()); if (!d) return r;
    while (dirent* e = readdir(d)) { std::string n = e->d_name; if (n == "." || n == "..") continue; struct stat sb; if (stat((p + "/" + n).c_str(), &sb) != 0) continue; if ((S_ISDIR(sb.st_mode) != 0) == dirs) r.push_back(n); }
    closedir(d); std::sort(r.begin(), r.end(), [](const std::string& a, const std::string& b) { return lower(a) < lower(b); }); return r;
}

struct RosterEntry { std::string def, dir, label; std::vector<uint32_t> px; int pw = 0, ph = 0; int npal = 0; std::string homeStage, music; };
struct StageEntry { std::string def, name; };

struct App {
    enum St { MENU, OPTIONS, SELECT, STAGE, LOADING, FIGHT, PAUSE, RESULT, STORY } st = MENU;
    // storyboards: fila de telas; no fim segue para o menu ou para a primeira luta do arcade
    std::unique_ptr<Story> story; std::vector<std::string> storyQueue; bool storyThenFight = false;
    enum Mode { ARCADE, VERSUS, TRAIN, WATCH, SURVIVAL } mode = ARCADE; int menuCur = 0, optCur = 0; std::vector<int> arc; int arcStep = 0; bool arcEnd = false; int menuMus = 0; // 0 nada, 1 menu, 2 selecao, 3 vitoria
    // menu do pacote: uma tela pronta por opcao (data/menu.sff)
    struct Screen { std::vector<uint32_t> px; int w = 0, h = 0; } menuImg[7]; bool hasMenuImg = false; int survWins = 0; double survLife = 1.0;
    std::string base; std::vector<RosterEntry> roster; std::vector<StageEntry> stages;
    int cur[2] = {0, 0}, palSel[2] = {1, 1}, pick[2] = {-1, -1}; int phase = 0; bool p2human = false; int stageCur = 0; int pauseCur = 0;
    int teamN = 1; bool teamAsk = false; std::vector<int> tm[2], tmPal[2]; // equipe (Turns)
    void openSelect() { st = SELECT; phase = 0; pick[0] = pick[1] = -1; teamN = 1; tm[0].clear(); tm[1].clear(); tmPal[0].clear(); tmPal[1].clear(); teamAsk = mode == ARCADE || mode == VERSUS || mode == WATCH; }
    void addMember(int side, int idx, int pal) { tm[side].push_back(idx); tmPal[side].push_back(pal); }
    SelScreen sel; SelectDef selDef; int selCell[2] = {0, 0}, selT = 0; // tela de selecao do system.def
    VsScreen vs, win; int winT = 0, vsT = 0; bool vsLoaded = false, vsWarm = false;
    Mixer* mixer = nullptr; std::unique_ptr<Game> game; int loadWait = 0, resultT = 0, quitArm = 0, errT = 0, tick = 0; std::string err; bool quit = false; unsigned long seed = 12345;
    int cols = 9; bool in2 = false; // in2: ha um segundo controle conectado
    FILE* lg = nullptr;

    unsigned rnd() { seed = seed * 1103515245u + 12345u; return (unsigned)(seed >> 8); }

    void init(const std::string& baseDir, FILE* log = nullptr) {
        Game::commonSndPath() = baseDir + "data/common.snd"; Game::musicRoot() = baseDir; Game::dataDir() = baseDir + "data/";
        base = baseDir; lg = log; loadOpts(); loadMenuImg(); std::string logo = sysStory("files", "logo.storyboard"); { struct stat sb; if (stat((base + "data/nologo").c_str(), &sb) == 0) logo.clear(); } // arquivo data/nologo desliga o logo do pacote
        for (auto& d : listDir(base + "chars", true)) {
            if (d == "Kirito") continue; std::string dir = base + "chars/" + d + "/"; std::string def = dir + d + ".def";
            struct stat sb; if (stat(def.c_str(), &sb) != 0) { auto fs = listDir(dir, false); def.clear(); for (auto& f : fs) if (lower(f).size() > 4 && lower(f).substr(lower(f).size() - 4) == ".def") { def = dir + f; break; } }
            if (def.empty()) continue;
            CharData cd; std::string e; std::string txt; if (!readFile(def, txt)) continue;
            // so le [Info] e [Files] (rapido): reaproveita loadChar apenas para nomes/paletas? loadChar e pesado -> parse leve
            RosterEntry r; r.def = def; r.dir = dir; r.label = d;
            { auto secs = parseIni(txt); std::string spr; for (auto& s : secs) { if (s.name == "info") for (auto& kv : s.kv) { std::string v = trim(kv.second); if (v.size() > 1 && v[0] == '"') v = v.substr(1, v.size() - 2); if (kv.first == "displayname" && !v.empty()) r.label = v; else if (kv.first == "name" && r.label == d && !v.empty()) r.label = v; }
                    if (s.name == "files") for (auto& kv : s.kv) { std::string v = trim(kv.second); if (v.size() > 1 && v[0] == '"') v = v.substr(1, v.size() - 2); if (kv.first == "sprite") spr = v; else if (kv.first.rfind("pal", 0) == 0 && kv.first.size() > 3 && isdigit((unsigned char)kv.first[3])) r.npal = std::max(r.npal, atoi(kv.first.c_str() + 3)); } }
                Sff sff; if (spr.empty() || !(sff.open(dir + spr) || sff.open(dir + lower(spr)))) { if (lg) fprintf(lg, "roster: sem sprite %s\n", d.c_str()); continue; }
                int k = sff.find(9000, 0); if (k < 0) k = sff.find(9000, 1); if (k < 0) k = sff.find(0, 0); if (k < 0) continue;
                if (!sff.decode(k, r.px, r.pw, r.ph)) continue; }
            roster.push_back(std::move(r));
        }
        for (auto& f : listDir(base + "stages", false)) { std::string lf = lower(f); if (lf.size() < 5 || lf.substr(lf.size() - 4) != ".def") continue;
            StageEntry s; s.def = base + "stages/" + f; s.name = f.substr(0, f.size() - 4); std::string txt; if (readFile(s.def, txt)) { for (auto& sc : parseIni(txt)) if (sc.name == "info") for (auto& kv : sc.kv) if (kv.first == "name") { std::string v = trim(kv.second); if (v.size() > 1 && v[0] == '"') v = v.substr(1, v.size() - 2); if (!v.empty()) s.name = v; } }
            stages.push_back(s); }
        { // data/select.def manda na ordem, no cenario e na musica de cada um; o que nao estiver listado entra no fim
            std::string sd; if (readFile(findFileCI(base + "data/", "select.def"), sd)) { SelectDef def = parseSelectDef(sd); selDef = def;
                auto rankC = [&](const RosterEntry& r) { std::string d = r.dir.substr(0, r.dir.size() - 1); d = lower(d.substr(d.find_last_of('/') + 1)); for (size_t i = 0; i < def.chars.size(); i++) if (def.chars[i].key == d) return (int)i; return (int)def.chars.size(); };
                for (auto& r : roster) { int i = rankC(r); if (i < (int)def.chars.size()) { r.homeStage = def.chars[i].stage; r.music = def.chars[i].music; } }
                std::stable_sort(roster.begin(), roster.end(), [&](const RosterEntry& a, const RosterEntry& b) { return rankC(a) < rankC(b); });
                auto rankS = [&](const StageEntry& s) { std::string f = lower(s.def.substr(s.def.find_last_of('/') + 1)); for (size_t i = 0; i < def.stages.size(); i++) if (def.stages[i] == f) return (int)i; return (int)def.stages.size(); };
                std::stable_sort(stages.begin(), stages.end(), [&](const StageEntry& a, const StageEntry& b) { return rankS(a) < rankS(b); }); } }
        if (sel.load(base + "data/")) { std::vector<std::string> keys; for (auto& r : roster) { std::string d = r.dir.substr(0, r.dir.size() - 1); keys.push_back(lower(d.substr(d.find_last_of('/') + 1))); } sel.layout(selDef, keys); selCell[0] = sel.start(0); selCell[1] = sel.start(1); }
        if (lg) fprintf(lg, "roster: %d personagens, %d cenarios\n", (int)roster.size(), (int)stages.size());
        if (!roster.empty()) playStories({logo}, false);
    }
    void loadMenuImg() {
        hasMenuImg = false; Sff m; bool ok = gOpts().lang && m.open(base + "data/menu_en.sff"); if (!ok) ok = m.open(base + "data/menu.sff");
        if (ok) { hasMenuImg = true; for (int i = 0; i < 7; i++) { int k = m.find(0, i); if (k < 0 || !m.decode(k, menuImg[i].px, menuImg[i].w, menuImg[i].h)) hasMenuImg = false; } }
        if (lg) fprintf(lg, "menu do pacote: %d\n", (int)hasMenuImg);
    }
    void applyOpts() { if (mixer) { mixer->master = gOpts().sfx / 100.0f * 1.0f; mixer->mvol = gOpts().music / 100.0f; } }
    void saveOpts() { FILE* f = fopen((base + "options.cfg").c_str(), "w"); if (!f) return; Opts& o = gOpts(); fprintf(f, "diff=%d\nsecs=%d\nlife=%d\nrounds=%d\nsfx=%d\nmusic=%d\nlang=%d\n", o.diff, o.secs, o.lifePct, o.rounds, o.sfx, o.music, o.lang); fclose(f); }
    void loadOpts() { std::string t; if (!readFile(base + "options.cfg", t)) return; Opts& o = gOpts(); size_t p = 0; while (p < t.size()) { size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); std::string ln = t.substr(p, e - p); p = e + 1; size_t q = ln.find('='); if (q == std::string::npos) continue; std::string k = ln.substr(0, q); int v = atoi(ln.c_str() + q + 1);
            if (k == "diff") o.diff = std::max(1, std::min(8, v)); else if (k == "secs") o.secs = std::max(0, std::min(99, v)); else if (k == "life") o.lifePct = std::max(25, std::min(300, v)); else if (k == "rounds") o.rounds = std::max(1, std::min(3, v)); else if (k == "sfx") o.sfx = std::max(0, std::min(100, v)); else if (k == "music") o.music = std::max(0, std::min(100, v)); else if (k == "lang") o.lang = v != 0; } }
    void menuMusic() { // musicas do pacote: menu, select e win (.mp3 ou .ogg)
        if (!mixer || (st == RESULT && !win.active())) return; int want = st == RESULT ? 3 : (st == SELECT || st == STAGE ? 2 : 1); if (menuMus == want) return; menuMus = want;
        auto has = [](const std::string& p) { struct stat sb; return stat(p.c_str(), &sb) == 0; };
        auto pick = [&](const char* n) { std::string a = Game::dataDir() + n + ".mp3", b = Game::dataDir() + n + ".ogg"; return has(a) ? a : has(b) ? b : std::string(); };
        std::string p = pick(want == 3 ? "win" : want == 2 ? "select" : "menu");
        if (p.empty()) { if (want == 3) return; p = pick("menu"); if (p.empty()) return; }
        mixer->playMusic(p, want != 3); } // vitoria toca uma vez (system.def: victory.bgm.loop = 0)
    // ---- pausa no estilo do Ikemen: luta congelada, caixa com cursor, sons do system.snd
    struct Move { std::string name; std::vector<CmdElem> seq; int target; };
    std::vector<Move> moves; int cmdPage = -1, pauseWho = 0; SndBank sysSnd; bool sysSndTried = false;
    void menuSnd(int n) { if (!mixer) return; if (!sysSndTried) { sysSndTried = true; sysSnd.open(base + "data/system.snd"); } auto c = sysSnd.get(100, n); if (c) mixer->play(c, 1.0f); }
    void resume() { st = FIGHT; if (mixer) mixer->resumeSfx(); }
    static bool usesCmd(const Node* n, const std::string& name) {
        if (!n) return false;
        if (n->k == Node::Bin && n->s == "=" && n->a.size() == 2 && n->a[0] && n->a[1] && lower(n->a[0]->s) == "command" && lower(n->a[1]->s) == name) return true;
        for (auto& k : n->a) if (usesCmd(k.get(), name)) return true;
        return false;
    }
    // golpe que o comando aciona no [Statedef -1]: estado de destino e nome escrito pelo autor
    static int moveTarget(const CharData& cd, const std::string& name, std::string& label, bool attack) {
        auto it = cd.states.find(-1); if (it == cd.states.end()) return -1;
        int first = -1;
        for (const Ctrl& c : it->second.ctrls) { if (c.type != "changestate") continue;
            bool hit = false; for (auto& e : c.all) hit = hit || usesCmd(e.get(), name); for (auto& t : c.trig) for (auto& e : t.second) hit = hit || usesCmd(e.get(), name);
            auto v = c.par.find("value"); if (!hit || v == c.par.end() || !v->second || v->second->k != Node::Num) continue;
            int no = v->second->val.n(); if (first < 0) { first = no; label = c.label; }
            if (!attack || (no >= 200 && no < 700)) { label = c.label; return no; } }
        return first;
    }
    // Muitos personagens so tem golpes normais em a, b, c (x e y sao especiais). Neles o Y e o X do controle
    // tambem atacam (Y = a, X = b) e os especiais de x/y ficam no ZR/ZL. Quem usa x/y como golpe normal fica no padrao.
    struct Layout { bool three = false, hasY = false; };
    static Layout layoutOf(const CharData& cd) {
        bool normal = false, abc = false, abcSuper = false; Layout l;
        for (const Cmd& c : cd.cmds) {
            if (c.seq.size() != 1 || c.seq[0].dirs || c.seq[0].release || c.seq[0].hold) continue;
            int b = c.seq[0].btn; if (b != K_X && b != K_Y && b != K_A && b != K_B && b != K_C) continue;
            std::string label; int t = moveTarget(cd, lower(c.name), label, b != K_X && b != K_Y); bool hit = t >= 200 && t < 700; // o primeiro golpe do botao (sem cancelamentos)
            if (b == K_X || b == K_Y) normal = normal || hit; else { abc = abc || hit; abcSuper = abcSuper || t >= 1000; }
            if (b == K_Y && t > 0) l.hasY = true; }
        l.three = !normal && (abc || !abcSuper); return l; // a/b/c como especiais (ex.: maga): fica no padrao
    }
    static int padMap(int m, const Layout& l, bool cine = false) {
        if (m < 0) return m;
        bool zr = m & P_ZR, zl = m & P_ZL; int r = m & ~(P_ZR | P_ZL);
        if (l.three) { if (r & K_X) r = (r & ~K_X) | K_A; if (r & K_Y) r = (r & ~K_Y) | K_B; if (zr) r |= K_X; if (zl) r |= l.hasY ? K_Y : (K_A | K_B); }
        else { if (zr) r |= K_X | K_Y; if (zl) r |= K_A | K_B; }
        if (l.three && cine && (m & (K_X | K_Y))) r |= K_X; // cenas com "Press x to skip": Y ou X pulam
        return r;
    }
    Layout lay[2];
    std::string moveName(int target, std::string label, const std::string& cmd) const {
        for (auto& ch : label) ch = (char)toupper((unsigned char)ch);
        std::string raw = cmd; for (auto& ch : raw) ch = (char)toupper((unsigned char)ch);
        static const char* es[][3] = {{"CORRER ADELANTE", "CORRER PARA FRENTE", "RUN FORWARD"}, {"CORRER ATRAS", "RECUAR", "BACK DASH"}, {"SUPER JUMP", "SUPER PULO", "SUPER JUMP"}, {"POWER CHARGE", "CARREGAR ENERGIA", "POWER CHARGE"}};
        for (auto& e : es) if (label.rfind(e[0], 0) == 0) return tr(e[1], e[2]);
        if (target < 0) return raw;
        std::string kind = target >= 3000 ? tr("SUPER", "SUPER") : target >= 1000 ? tr("ESPECIAL", "SPECIAL") : (target >= 200 && target < 700) ? tr("ATAQUE", "ATTACK") : "";
        for (const char* p : {"SPECIAL", "SKILL", "SUPER"}) if (label.rfind(p, 0) == 0) { label = trim(label.substr(strlen(p))); break; }
        if (label.size() == 1 && strchr("AXBYCZ", label[0])) label = strchr("AX", label[0]) ? tr("FRACO", "LIGHT") : strchr("BY", label[0]) ? tr("MEDIO", "MEDIUM") : tr("FORTE", "STRONG");
        if (kind.empty()) return label.empty() ? raw : label;
        return label.empty() ? kind : kind + " " + label;
    }
    void buildMoves(int who) {
        moves.clear(); if (!game) return; std::set<std::string> seen;
        for (const Cmd& c : game->pl[who].cd.cmds) {
            if (c.seq.empty() || c.seq.size() > 10 || c.name.find("recovery") != std::string::npos || c.name.rfind("hold", 0) == 0 || c.name.rfind("ai", 0) == 0 || c.name.rfind("cpu", 0) == 0) continue;
            int btn = 0; for (auto& e : c.seq) btn |= e.btn; if (!btn) continue;
            int n = 0; for (int m = c.seq.back().btn; m; m &= m - 1) n++;
            std::string label; int target = moveTarget(game->pl[who].cd, lower(c.name), label, c.seq.size() < 2 && n < 2);
            if (c.seq.size() < 2 && n < 2 && !((target >= 200 && target < 700) || target >= 3000)) continue; // um botao so: entra apenas se for ataque ou super
            std::string key; for (auto& e : c.seq) key += std::to_string(e.dirs) + "," + std::to_string(e.btn) + (e.hold ? "h" : "") + ";";
            if (!seen.insert(key).second) continue;
            moves.push_back({moveName(target, label, c.name), c.seq, target}); }
        // ataques primeiro, depois especiais, supers e o resto
        if (std::any_of(moves.begin(), moves.end(), [](const Move& m) { return m.target >= 0; })) // comandos que nao acionam golpe nenhum ficam fora
            moves.erase(std::remove_if(moves.begin(), moves.end(), [](const Move& m) { return m.target < 0; }), moves.end());
        auto rank = [](int t) { return t >= 200 && t < 700 ? 0 : t >= 1000 && t < 3000 ? 1 : t >= 3000 ? 2 : 3; };
        std::stable_sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b) { return rank(a.target) < rank(b.target); });
    }
    static void drawArrow(Gfx& g, double x, double y, double s, int dirs) { // x,y = centro; "tras" aponta para a esquerda
        double dx = (dirs & K_R) ? 1 : (dirs & K_L) ? -1 : 0, dy = (dirs & K_D) ? 1 : (dirs & K_U) ? -1 : 0; if (dx == 0 && dy == 0) return;
        double k = std::sqrt(dx * dx + dy * dy); dx /= k; dy /= k; double t = s * 0.16;
        auto dot = [&](double px, double py) { g.rect(px - t / 2, py - t / 2, t, t, 1, 1, 1, 1); };
        for (int i = -10; i <= 10; i++) dot(x + dx * s * 0.45 * i / 10.0, y + dy * s * 0.45 * i / 10.0);
        double tx = x + dx * s * 0.45, ty = y + dy * s * 0.45;
        for (int i = 1; i <= 8; i++) { double u = s * 0.34 * i / 8.0, a = 0.7071;
            dot(tx + (-dx * a + dy * a) * u, ty + (-dy * a - dx * a) * u); dot(tx + (-dx * a - dy * a) * u, ty + (-dy * a + dx * a) * u); }
    }
    static std::string btnNames(int m, bool three = false) { static const int bit[7] = {K_X, K_Y, K_Z, K_A, K_B, K_C, K_S}; const char* nm[7] = {three ? "ZR" : "Y", three ? "ZL" : "X", "R", three ? "Y/B" : "B", three ? "X/A" : "A", "L", "-"};
        std::string r; for (int i = 0; i < 7; i++) if (m & bit[i]) r += (r.empty() ? "" : "+") + std::string(nm[i]); return r; }
    void drawPause(Gfx& g) {
        double W = g.width(), H = g.height(), u = H / 240.0, ox = W / 2 - 160 * u;
        g.rect(0, 0, W, H, 0, 0, 0, 0.35f);
        if (cmdPage >= 0) {
            g.rect(W * 0.12, H * 0.05, W * 0.76, H * 0.90, 0, 0, 0, 0.8f);
            int pages = std::max(1, ((int)moves.size() + 9) / 10);
            Text::draw(g, std::string(tr("LISTA DE GOLPES", "COMMAND LIST")) + "  " + std::to_string(cmdPage + 1) + "/" + std::to_string(pages), W / 2, H * 0.07, 34, 1, 0.9f, 0.2f, 1, 1);
            double y = H * 0.17, rowH = H * 0.064;
            for (int i = cmdPage * 10; i < (int)moves.size() && i < cmdPage * 10 + 10; i++, y += rowH) {
                Text::draw(g, moves[i].name.substr(0, 26), W * 0.15, y, 26, 0.85f, 0.85f, 0.85f, 1, 0);
                double x = W * 0.48;
                for (auto& e : moves[i].seq) {
                    if (e.hold) { std::string h = tr("segure", "hold"); Text::draw(g, h, x, y, 22, 0.6f, 0.8f, 1, 1, 0); x += 98; }
                    if (e.dirs) { drawArrow(g, x + 14, y + 13, 28, e.dirs); x += 36; }
                    if (e.btn) { std::string b = btnNames(e.btn, lay[pauseWho & 1].three); Text::draw(g, b, x, y, 26, 1, 0.85f, 0.2f, 1, 0); x += 18 + 17 * b.size(); }
                } }
            if (moves.empty()) Text::draw(g, tr("Sem golpes na lista.", "Command list not found."), W / 2, H * 0.45, 28, 1, 1, 1, 1, 1);
            Text::draw(g, lay[pauseWho & 1].three ? tr("Y, B = fraco    X, A = medio    L = forte    ZR, ZL = especial", "Y, B = light    X, A = medium    L = strong    ZR, ZL = special") : "ZR = Y+X    ZL = B+A", W / 2, H * 0.83, 24, 0.6f, 0.8f, 1, 1, 1);
            Text::draw(g, tr("Setas: virado para a direita.  B: voltar", "Arrows assume you face right.  B: back"), W / 2, H * 0.89, 22, 0.7f, 0.7f, 0.7f, 1, 1);
            return; }
        Text::draw(g, tr("PAUSA", "PAUSE"), W / 2, 40 * u, 16 * u, 1, 1, 1, 1, 1);
        const char* it[5] = {tr("CONTINUAR", "CONTINUE"), tr("LISTA DE GOLPES", "COMMAND LIST"), tr("TROCAR PERSONAGEM", "CHARACTER CHANGE"), tr("MENU PRINCIPAL", "MAIN MENU"), tr("SAIR", "EXIT")};
        double x0 = ox + 85 * u, y0 = 66 * u, step = 14 * u;
        g.rect(x0 - 5 * u, y0 - 4 * u, 159 * u, step * 5 + 6 * u, 0, 0, 0, 0.5f);
        float pulse = 0.18f + 0.12f * (float)std::fabs(std::sin(tick * 0.08));
        g.rect(x0 - 4 * u, y0 + pauseCur * step - 1.5 * u, 157 * u, step, 1, 1, 1, pulse);
        for (int i = 0; i < 5; i++) { float c = i == pauseCur ? 1.0f : 0.75f; Text::draw(g, it[i], x0, y0 + i * step, 9 * u, c, c, c, 1, 0); }
    }
    void toMenu() { if (mixer) mixer->stopAll(); game.reset(); st = MENU; phase = 0; pick[0] = pick[1] = -1; menuMus = 0; }
    static const char* quote(const std::string& name, int variant) {
        static const char* Q[] = {"Ainda falta muito para me alcancar.", "A luta acabou. Descanse.", "Foi um bom combate... para voce.", "Nao subestime o meu poder.", "Mais forte do que ontem, mais fraco que amanha. Eu venci.", "Treine mais e tente de novo.", "Esse e o resultado da minha determinacao.", "Minha vontade nao se quebra.", "Eu nao posso perder aqui.", "Que o destino decida o proximo duelo."};
        static const char* E[] = {"You still have a long way to go.", "The fight is over. Rest now.", "That was a good battle... for you.", "Do not underestimate my power.", "Stronger than yesterday. I win.", "Train harder and try again.", "This is what determination looks like.", "My will cannot be broken.", "I cannot lose here.", "Let fate decide the next duel."};
        unsigned h = 7; for (char c : name) h = h * 31 + (unsigned char)c; return gOpts().lang ? E[(h + variant) % 10] : Q[(h + variant) % 10]; }
    int nItems() const { return (int)roster.size() + 1; } // + aleatorio

    static void move(int& c, unsigned d, int n, int cols) {
        if (d & B_LEFT) c = (c + n - 1) % n; if (d & B_RIGHT) c = (c + 1) % n;
        if (d & B_UP) { c -= cols; if (c < 0) c = std::min(n - 1, c + ((n + cols - 1) / cols) * cols); }
        if (d & B_DOWN) { c += cols; if (c >= n) c = c % cols; }
    }

    void startMatch() { st = LOADING; loadWait = 2; vsT = 0; vsLoaded = vsWarm = false; vs = VsScreen(); }
    void leaders() { if (teamN > 1) for (int i = 0; i < 2; i++) if (!tm[i].empty()) { pick[i] = tm[i][0]; palSel[i] = tmPal[i][0]; } } // toda luta comeca pelo primeiro da equipe
    void doLoad() {
        leaders();
        if (mixer && !vs.active()) mixer->stopAll(); game.reset(new Game()); game->mixer = mixer; if (lg) fprintf(lg, "carregando %s x %s em %s\n", roster[pick[0]].def.c_str(), roster[pick[1]].def.c_str(), stages[stageCur].def.c_str());
        std::string e; int s2 = stageCur; (void)s2;
        if (!game->load(roster[pick[0]].def, roster[pick[1]].def, stages[stageCur].def, e, palSel[0], palSel[1])) { err = e; errT = 240; toMenu(); if (lg) fprintf(lg, "ERRO: %s\n", e.c_str()); return; }
        if (teamN > 1 && mode != TRAIN && mode != SURVIVAL && (int)tm[0].size() == teamN && (int)tm[1].size() == teamN) { game->turns = true; game->needWins = teamN; for (int i = 0; i < 2; i++) { for (int k : tm[i]) game->team[i].push_back(roster[k].def); game->teamPal[i] = tmPal[i]; } }
        game->mode = mode == TRAIN ? 1 : (mode == WATCH ? 2 : 0); for (int i = 0; i < 2; i++) lay[i] = layoutOf(game->pl[i].cd);
        if (mode == SURVIVAL) { game->needWins = 1; Char& c = game->pl[0].c; c.life = std::max(1, (int)(c.lifemax * survLife)); } if (!roster[pick[1]].music.empty()) game->st.bgm = roster[pick[1]].music;
        applyOpts(); menuMus = 0; vsLoaded = true; if (!vs.active()) beginFight(); if (lg) fprintf(lg, "partida pronta\n");
    }

    // tela de vitoria do system.def ([Victory Screen], com enabled = 1)
    void loadVictory() {
        win = VsScreen(); winT = 0; if (!game || mode == TRAIN || game->winner < 0 || game->winner > 1) return; int wi = game->winner; if (pick[wi] < 0) return;
        if (!win.load(Game::dataDir(), roster[pick[wi]].def, "", true)) { win = VsScreen(); return; }
        const auto& qs = game->pl[wi].cd.quotes; if (!qs.empty()) win.quote = qs[(size_t)game->frame % qs.size()];
        if (!game->pl[wi].cd.displayName.empty()) win.side[0].name = game->pl[wi].cd.displayName;
    }
    bool selUpdate() { // carrega o retrato grande de quem esta sob o cursor; true = limpar o cache de texturas
        if (!sel.ok || (st != SELECT && st != STAGE)) { selT = 0; return false; }
        selT++; bool drop = false; for (int p = 0; p < 2; p++) { int i = selShown(p); if (i >= 0) drop = sel.need(i, roster[i].def) || drop; } return drop; }
    int selShown(int p) const { if (p == 1 && !(phase == 1 || st == STAGE)) return -1; int i = (p == 0 && (phase >= 1 || st == STAGE)) || (p == 1 && st == STAGE) ? pick[p] : cur[p]; return i >= 0 && i < (int)roster.size() ? i : -1; }
    void drawSelect(Gfx& g) {
        const double W = g.width(), H = g.height(), s = H / (double)sel.sp.lh, ox = W / 2 - sel.sp.lw / 2.0 * s, fs = 32 * H / 720; const int t = selT;
        g.rect(0, 0, W, H, sel.sp.clear[0], sel.sp.clear[1], sel.sp.clear[2], 1); sel.sp.drawBg(g, t, false);
        for (int p = 0; p < 2; p++) { int i = selShown(p); if (i < 0) continue; auto it = sel.faces.find(i); if (it == sel.faces.end() || !it->second.sff) continue; VsScreen::Side& d = sel.sp.side[p]; Sff& f = *it->second.sff;
            int k = f.find(d.g, d.n); if (k < 0) continue; const double unit = sel.sp.lw / (double)it->second.lcw * s;
            if (d.window) { g.clipL = ox + d.wx1 * s; g.clipR = ox + d.wx2 * s; g.clipT = d.wy1 * s; g.clipB = d.wy2 * s; }
            g.sprite(f, k, ox + d.ox * s, d.oy * s, d.sx * unit, d.sy * unit, d.facing < 0, 0, 1.0); g.clipL = g.clipT = -1e9; g.clipR = g.clipB = 1e9; }
        const int total = ((int)sel.cells.size() + sel.cols - 1) / sel.cols, row = selCell[std::min(phase, 1)] / sel.cols, top = std::max(0, std::min(row - sel.rows / 2, total - sel.rows));
        for (int c = 0; c < (int)sel.cells.size(); c++) { double x, y; if (sel.cells[c] == -2 || !sel.cellPos(g, c, top, x, y)) continue; x = ox + x * s; y *= s;
            if (sel.bgG >= 0) sel.sysSprite(g, sel.bgG, sel.bgN, x, y);
            if (sel.cells[c] < 0) { if (sel.rndG >= 0) sel.sysSprite(g, sel.rndG, sel.rndN, x, y); else Text::draw(g, "?", x + sel.cw * s / 2, y + 16 * s, 48 * H / 720, 1, 0.85f, 0.2f, 1, 1); continue; }
            RosterEntry& r = roster[sel.cells[c]]; if (r.px.empty()) continue; const double u = sel.sp.lw / 320.0 * s; // retrato pequeno: 9000,0 do personagem
            g.image(1000 + sel.cells[c], r.px.data(), r.pw, r.ph, x + sel.ox0 * s, y + sel.oy0 * s, std::min(r.pw * sel.psx * u, sel.cw * s), std::min(r.ph * sel.psy * u, sel.ch * s), 1, 1, 1, 1, 0, 0, 1, 1); }
        for (int p = 0; p < 2; p++) { if (p == 1 && !(phase == 1 || st == STAGE)) continue; double x, y; if (!sel.cellPos(g, selCell[p], top, x, y)) continue;
            const bool fixed = st == STAGE || phase > p; sel.cursor(g, fixed ? sel.done[p] : sel.cur[p], t, ox + x * s, y * s); }
        for (int p = 0; p < 2; p++) { VsScreen::Side& d = sel.sp.side[p]; int i = selShown(p); if (!d.showName || (p == 1 && !(phase == 1 || st == STAGE))) continue;
            const std::string nm = i < 0 ? std::string(tr("ALEATORIO", "RANDOM")) : roster[i].label; Text::draw(g, nm, ox + d.nx * s, d.ny * s - fs, fs, 1, 1, 1, 1, d.align);
            if (i >= 0 && palSel[p] > 1) Text::draw(g, tr("COR ", "COLOR ") + std::to_string(palSel[p]), ox + d.nx * s, d.ny * s + 4 * s, fs * 0.6, 0.8f, 0.8f, 0.8f, 1, d.align); }
        sel.sp.drawBg(g, t, true);
        for (int p = 0; p < 2; p++) if (teamN > 1) { VsScreen::Side& d = sel.sp.side[p]; for (size_t k = 0; k < tm[p].size(); k++) Text::draw(g, std::to_string(k + 1) + ". " + roster[tm[p][k]].label, p ? W - 16 * s : 16 * s, (90 + 40 * k) * s, fs * 0.8, 1, 1, 1, 1, p ? 2 : 0); (void)d; }
        if (teamAsk) { g.rect(W / 2 - 230 * s, 200 * s, 460 * s, 330 * s, 0, 0, 0, 0.85f); Text::draw(g, tr("EQUIPE", "TEAM MODE"), W / 2, 215 * s, fs, 1, 0.9f, 0.3f, 1, 1);
            for (int k = 1; k <= 4; k++) { const std::string nm = k == 1 ? std::string("Single") : "Turns  x" + std::to_string(k); if (k == teamN) g.rect(W / 2 - 200 * s, (270 + 60 * (k - 1) - 6) * s, 400 * s, 52 * s, 0.1f, 0.45f, 0.75f, 0.9f); Text::draw(g, nm, W / 2, (270 + 60 * (k - 1)) * s, fs, 1, 1, 1, 1, 1); } }
        if (sel.showTitle) { const char* mn[5] = {"Arcade", "Versus Mode", tr("Treino", "Training Mode"), "Watch", "Survival"}; Text::draw(g, mn[mode], ox + sel.tx * s, sel.ty * s - fs, fs, sel.titleCol[0], sel.titleCol[1], sel.titleCol[2], 1, sel.titleAlign); }
        if (st == STAGE) { const bool blink = (tick / 8) % 2 == 0; const float* c = blink ? sel.stageCol : sel.stageDone;
            const std::string nm = stageCur < (int)stages.size() ? tr("Cenario ", "Stage ") + std::to_string(stageCur + 1) + ": " + stages[stageCur].name : std::string(tr("Cenario: Aleatorio", "Stage: Random"));
            Text::draw(g, "<  " + nm + "  >", ox + sel.stx * s, sel.sty * s - fs, fs, c[0], c[1], c[2], 1, 1); }
        if (mode == VERSUS && phase == 1 && st == SELECT && in2) Text::draw(g, p2human ? tr("+: ADVERSARIO CPU", "+: CPU OPPONENT") : tr("+: 2 JOGADORES", "+: 2 PLAYERS"), W / 2, H - 22 * H / 240, 18 * H / 720, 0.8f, 0.85f, 0.9f, 1, 1);
        if (errT > 0) { g.rect(0, H / 2 - 50, W, 100, 0.5f, 0, 0, 0.9f); Text::draw(g, tr("ERRO: ", "ERROR: ") + err, W / 2, H / 2 - 24, 24, 1, 1, 1, 1, 1); }
    }
    void beginFight() { if (mixer) mixer->stopAll(); game->startMusic(); applyOpts(); st = FIGHT; vs = VsScreen(); }

    // chave de um .def (secao/chave) como caminho de arquivo dentro de dir
    std::string defFile(const std::string& def, const std::string& dir, const std::string& sec, const std::string& key, const char* needEnabled = nullptr) {
        std::string txt, v; if (!readFile(def, txt)) return ""; bool on = !needEnabled;
        for (auto& s : parseIni(txt)) if (s.name == sec) { for (auto& kv : s.kv) { if (kv.first == key) v = Story::unquote(kv.second); else if (needEnabled && kv.first == needEnabled) on = atoi(kv.second.c_str()) != 0; } break; }
        return on ? findFileCI(dir, v) : "";
    }
    std::string sysStory(const std::string& sec, const std::string& key, const char* en = nullptr) { return defFile(findFileCI(base + "data/", "system.def"), base + "data/", sec, key, en); }
    std::string charStory(int idx, const std::string& key) { return idx >= 0 && idx < (int)roster.size() ? defFile(roster[idx].def, roster[idx].dir, "arcade", key) : ""; }
    bool nextStory() { // carrega a proxima da fila; false se acabou
        while (!storyQueue.empty()) { std::string p = storyQueue.front(); storyQueue.erase(storyQueue.begin()); std::unique_ptr<Story> s(new Story()); if (s->load(p)) { story = std::move(s); if (lg) fprintf(lg, "storyboard: %s\n", p.c_str()); return true; } if (lg) fprintf(lg, "storyboard falhou: %s\n", p.c_str()); }
        story.reset(); return false;
    }
    void playStories(std::vector<std::string> q, bool thenFight) {
        storyQueue.clear(); for (auto& p : q) if (!p.empty()) storyQueue.push_back(p); storyThenFight = thenFight;
        if (nextStory()) st = STORY; else endStories();
    }
    void endStories() { if (mixer) mixer->stopMusic(); menuMus = 0; if (storyThenFight) startArcadeFight(); else st = MENU; }

    void startArcadeFight() { leaders(); pick[1] = arc[arcStep]; palSel[1] = 1; tm[1].clear(); tmPal[1].clear(); addMember(1, pick[1], 1);
        for (int tries = 0; (int)tm[1].size() < teamN && tries < 200; tries++) { int o = (int)(rnd() % roster.size()); if (std::find(tm[1].begin(), tm[1].end(), o) == tm[1].end()) addMember(1, o, 1); } // equipe adversaria stageCur = rnd() % stages.size();
        { const std::string& h = roster[pick[1]].homeStage; for (size_t i = 0; !h.empty() && i < stages.size(); i++) if (lower(stages[i].def.substr(stages[i].def.find_last_of('/') + 1)) == h) stageCur = (int)i; }
        startMatch(); }
    void startSurvivalFight() { int n = (int)roster.size(); int o = n > 1 ? (int)(rnd() % (n - 1)) : 0; if (n > 1 && o >= pick[0]) o++; pick[1] = o; palSel[1] = 1; stageCur = rnd() % stages.size(); startMatch(); }
    bool update(const Input& in) {
        tick++; if (tick == 1) applyOpts(); in2 = in.pad2; bool flushGfx = false; if (errT > 0) errT--;
        if (roster.empty()) { if (in.down[0] & (B_BACK | B_START)) quit = true; return false; }
        if (st == MENU || st == OPTIONS || st == SELECT || st == STAGE || st == RESULT) menuMusic();
        if (st == MENU) {
            // quadros: 0 arcade, 1 survival, 2 watch, 3 versus, 4 treino, 5 options, 6 exit
            static const int up[7] = {3, 4, 6, 0, 1, 2, 5}, dn[7] = {3, 4, 5, 0, 1, 6, 2}, lf[7] = {2, 0, 1, 5, 3, 4, 4}, rt[7] = {1, 2, 0, 4, 5, 3, 3};
            unsigned d = in.down[0]; int old = menuCur; if (d & B_UP) menuCur = up[menuCur]; else if (d & B_DOWN) menuCur = dn[menuCur]; else if (d & B_LEFT) menuCur = lf[menuCur]; else if (d & B_RIGHT) menuCur = rt[menuCur];
            (void)old;
            if (d & B_OK) {
                static const int md[5] = {ARCADE, SURVIVAL, WATCH, VERSUS, TRAIN};
                if (menuCur <= 4) { mode = (Mode)md[menuCur]; openSelect(); p2human = false; } else if (menuCur == 5) { st = OPTIONS; optCur = 0; } else quit = true; }
        } else if (st == STORY) {
            bool skip = ((in.down[0] | in.down[1]) & (B_OK | B_BACK | B_START)) != 0;
            if (!story || !story->update(mixer, skip)) { flushGfx = true; if (!nextStory()) endStories(); }
        } else if (st == OPTIONS) {
            unsigned d = in.down[0]; Opts& o = gOpts(); const int N = 8;
            if (d & B_UP) optCur = (optCur + N - 1) % N; if (d & B_DOWN) optCur = (optCur + 1) % N;
            int dir = (d & B_RIGHT) ? 1 : ((d & B_LEFT) ? -1 : 0);
            if (dir) { static const int secs[] = {30, 60, 99, 0}; static const int lifes[] = {50, 75, 100, 150, 200, 300};
                if (optCur == 0) o.diff = std::max(1, std::min(8, o.diff + dir));
                else if (optCur == 1) { int i = 0; for (int k = 0; k < 4; k++) if (secs[k] == o.secs) i = k; i = (i + dir + 4) % 4; o.secs = secs[i]; }
                else if (optCur == 2) { int i = 2; for (int k = 0; k < 6; k++) if (lifes[k] == o.lifePct) i = k; i = std::max(0, std::min(5, i + dir)); o.lifePct = lifes[i]; }
                else if (optCur == 3) o.rounds = std::max(1, std::min(3, o.rounds + dir));
                else if (optCur == 4) o.music = std::max(0, std::min(100, o.music + 10 * dir));
                else if (optCur == 5) o.sfx = std::max(0, std::min(100, o.sfx + 10 * dir));
                else if (optCur == 6) { o.lang = !o.lang; loadMenuImg(); flushGfx = true; }
                applyOpts(); }
            if ((d & B_BACK) || ((d & B_OK) && optCur == 7)) { saveOpts(); st = MENU; }
        } else if (st == SELECT) {
            int who = (phase == 1 && in.pad2 && p2human) ? 1 : 0; unsigned d = in.down[who];
            if (mode == VERSUS && phase == 1 && (in.down[0] & B_START) && in.pad2) p2human = !p2human;
            if (phase == 1 && (!in.pad2 || mode != VERSUS)) p2human = false;
            if (teamAsk) { const int old = teamN; if (d & (B_UP | B_LEFT)) teamN = (teamN + 2) % 4 + 1; if (d & (B_DOWN | B_RIGHT)) teamN = teamN % 4 + 1; if (old != teamN) menuSnd(0);
                if (d & B_OK) { teamAsk = false; menuSnd(1); } else if (d & B_BACK) { menuSnd(2); st = MENU; } if (selUpdate()) flushGfx = true; return flushGfx; }
            if ((d & B_BACK) && !tm[phase].empty()) { tm[phase].pop_back(); tmPal[phase].pop_back(); menuSnd(2); if (selUpdate()) flushGfx = true; return flushGfx; }
            if (sel.ok) { int old = selCell[phase]; sel.move(selCell[phase], (d & B_RIGHT) ? 1 : (d & B_LEFT) ? -1 : 0, (d & B_DOWN) ? 1 : (d & B_UP) ? -1 : 0); if (old != selCell[phase]) menuSnd(0);
                const int c = sel.cells.empty() ? -1 : sel.cells[selCell[phase]]; cur[phase] = c < 0 ? (int)roster.size() : c; if (d & B_OK) menuSnd(1); else if (d & B_BACK) menuSnd(2); }
            else move(cur[phase], d, nItems(), cols);
            if (sel.ok && phase == 0 && (d & B_OK)) selCell[1] = selCell[0];
            if (d & (B_L | B_R)) { int c = cur[phase]; if (c < (int)roster.size() && roster[c].npal > 0) { int np = roster[c].npal; palSel[phase] += (d & B_R) ? 1 : -1; if (palSel[phase] > np) palSel[phase] = 1; if (palSel[phase] < 1) palSel[phase] = np; } }
            if (d & B_OK) { int c = cur[phase]; if (c >= (int)roster.size()) c = rnd() % roster.size(); addMember(phase, c, palSel[phase]);
                if ((int)tm[phase].size() < teamN) { if (selUpdate()) flushGfx = true; return flushGfx; } // falta gente na equipe
                pick[phase] = tm[phase][0]; c = pick[phase]; palSel[phase] = tmPal[phase][0];
                if (phase == 0) {
                    if (mode == SURVIVAL) { survWins = 0; survLife = 1.0; startSurvivalFight(); }
                    else if (mode == ARCADE) { arc.clear(); for (int i = 0; i < (int)roster.size(); i++) if (std::find(tm[0].begin(), tm[0].end(), i) == tm[0].end()) arc.push_back(i); for (int i = (int)arc.size() - 1; i > 0; i--) std::swap(arc[i], arc[rnd() % (i + 1)]); if (arc.size() > 7) arc.resize(7); arcStep = 0; arcEnd = false; playStories({charStory(c, "intro.storyboard")}, true); }
                    else { phase = 1; cur[1] = cur[0]; palSel[1] = 1; if (pick[0] == cur[1]) palSel[1] = roster[c].npal >= 2 ? 2 : 1; } }
                else { if (pick[1] == pick[0] && palSel[1] == palSel[0] && roster[pick[0]].npal >= 2) palSel[1] = palSel[0] % roster[pick[0]].npal + 1; st = STAGE; } }
            else if (d & B_BACK) { if (phase == 1) { phase = 0; if (!tm[0].empty()) { tm[0].pop_back(); tmPal[0].pop_back(); } } else st = MENU; }
        } else if (st == STAGE) {
            unsigned d = in.down[0]; int n = (int)stages.size() + 1; int c = stageCur;
            if (d & (B_UP | B_LEFT)) c = (c + n - 1) % n; if (d & (B_DOWN | B_RIGHT)) c = (c + 1) % n;
            if (c != stageCur) menuSnd(0); if (sel.ok && (d & B_OK)) menuSnd(1); else if (sel.ok && (d & B_BACK)) menuSnd(2);
            stageCur = c;
            if (d & B_OK) { if (stageCur >= (int)stages.size()) stageCur = rnd() % stages.size(); startMatch(); }
            else if (d & B_BACK) { st = SELECT; phase = 1; if (!tm[1].empty()) { tm[1].pop_back(); tmPal[1].pop_back(); } }
        } else if (st == LOADING) {
            // tela VS: aparece, carrega a luta por tras dela e sai no tempo do system.def (um botao pula)
            if (vsT == 0 && !vsLoaded && mode != TRAIN && !vs.active() && loadWait == 2) { if (vs.load(Game::dataDir(), roster[pick[0]].def, roster[pick[1]].def)) { flushGfx = true; if (mixer) { mixer->stopAll(); if (!vs.music.empty()) mixer->playMusic(vs.music, vs.musicLoop); applyOpts(); } } }
            if (!vs.active()) { if (--loadWait <= 0) { flushGfx = true; doLoad(); } }
            else { loadWait = 1;
                if (vsT < vs.fin + 2) vsT++; else if (!vsLoaded) { flushGfx = true; doLoad(); } // o carregamento demora com a imagem VS na tela
                else if (vsWarm) { vsT++; if (((in.down[0] | in.down[1]) & (B_OK | B_START)) && vsT < vs.time - vs.fout) vsT = vs.time - vs.fout; if (vsT >= vs.time) { flushGfx = true; beginFight(); } } }
        } else if (st == FIGHT) {
            if (in.down[0] & B_START || (in.pad2 && p2human && (in.down[1] & B_START))) { st = PAUSE; pauseCur = 0; cmdPage = -1; pauseWho = (in.down[0] & B_START) ? 0 : 1; if (mixer) mixer->pauseSfx(); menuSnd(1); }
            else { auto cine = [&](int i) { const Char& c = game->pl[i].c; return !c.ctrl && c.movetype == MT_I && c.stateno >= 900 && c.stateno < 5000; };
                game->update(padMap(in.fight[0], lay[0], cine(0)), p2human && in.pad2 ? padMap(in.fight[1], lay[1], cine(1)) : -1); if (game->swapped) { game->swapped = false; flushGfx = true; for (int i = 0; i < 2; i++) { pick[i] = tm[i][game->at[i]]; palSel[i] = tmPal[i][game->at[i]]; lay[i] = layoutOf(game->pl[i].cd); } } if (game->matchOver) { st = RESULT; resultT = 0; loadVictory(); flushGfx = true; arcEnd = (mode == ARCADE && game->winner == 0 && arcStep + 1 >= (int)arc.size()); } }
        } else if (st == PAUSE) {
            unsigned d = in.down[0] | (p2human ? in.down[1] : 0);
            if (cmdPage >= 0) { // lista de golpes
                int pages = std::max(1, ((int)moves.size() + 9) / 10);
                if (d & (B_RIGHT | B_DOWN)) { cmdPage = (cmdPage + 1) % pages; menuSnd(0); }
                if (d & (B_LEFT | B_UP)) { cmdPage = (cmdPage + pages - 1) % pages; menuSnd(0); }
                if (d & (B_BACK | B_OK | B_START)) { cmdPage = -1; menuSnd(2); }
                return false; }
            if (d & B_UP) { pauseCur = (pauseCur + 4) % 5; menuSnd(0); }
            if (d & B_DOWN) { pauseCur = (pauseCur + 1) % 5; menuSnd(0); }
            if (d & (B_BACK | B_START)) { menuSnd(2); resume(); }
            else if (d & B_OK) { menuSnd(1);
                if (pauseCur == 0) resume();
                else if (pauseCur == 1) { buildMoves(pauseWho); cmdPage = 0; }
                else if (pauseCur == 2) { if (mixer) mixer->stopAll(); game.reset(); openSelect(); menuMus = 0; flushGfx = true; }
                else if (pauseCur == 3) { toMenu(); flushGfx = true; }
                else quit = true; }
        } else if (st == RESULT) {
            resultT++; bool skipWin = ((in.down[0] | in.down[1]) & (B_OK | B_START | B_BACK)) != 0, winDone;
            if (win.active()) { winT++; if (skipWin && winT > win.fin + 20 && winT < win.time - win.fout) winT = win.time - win.fout; winDone = winT >= win.time; }
            else winDone = resultT > 90; // sem tela de vitoria o MUGEN segue direto
            if (winDone) {
                flushGfx = true;
                if (mode == SURVIVAL && game->winner == 0) { Char& c = game->pl[0].c; survLife = std::min(1.0, (double)std::max(0, c.life) / c.lifemax + 0.3); survWins++; startSurvivalFight(); }
                else if (mode == ARCADE && game->winner == 0 && !arcEnd) { arcStep++; startArcadeFight(); }
                else if (mode == VERSUS) { { if (mixer) mixer->stopAll(); game.reset(); } openSelect(); menuMus = 0; }
                else if (mode == ARCADE && game->winner != 0) { toMenu(); playStories({sysStory("game over screen", "storyboard", "enabled")}, false); }
                else if (mode == ARCADE) { leaders(); std::string end = charStory(pick[0], "ending.storyboard"); if (end.empty()) end = sysStory("default ending", "storyboard", "enabled"); std::string cr = sysStory("end credits", "storyboard"); toMenu(); playStories({end, cr}, false); }
                else toMenu(); }
        }
        if (selUpdate()) flushGfx = true;
        return flushGfx;
    }

    // ---------------- desenho
    void bg(Gfx& g) {
        double W = g.width(), H = g.height();
        g.rect(0, 0, W, H, 0.04f, 0.05f, 0.12f, 1);
        for (int i = 0; i < 12; i++) { double y = i * H / 12.0; g.rect(0, y, W, H / 12.0, 0.04f + 0.012f * i / 12.0f, 0.05f + 0.03f * i / 12.0f, 0.12f + 0.07f * i / 12.0f, 1); }
        double off = fmod(tick * 0.6, 120); for (int i = -2; i < 16; i++) g.rect(i * 120 + off, 0, 3, H, 0.1f, 0.12f, 0.3f, 0.35f);
        g.rect(0, 0, W, 70, 0, 0, 0, 0.55f); g.rect(0, 66, W, 4, 0.9f, 0.1f, 0.15f, 1);
    }
    void portrait(Gfx& g, int idx, double x, double y, double s, float a = 1.0f) {
        if (idx < 0 || idx >= (int)roster.size()) return; RosterEntry& r = roster[idx]; if (r.px.empty()) return;
        double sc = std::min(s / r.pw, s / r.ph); double w = r.pw * sc, h = r.ph * sc;
        g.image(1000 + idx, r.px.data(), r.pw, r.ph, x + (s - w) / 2, y + (s - h) / 2, w, h, 1, 1, 1, a, 0, 0, 1, 1);
    }
    void render(Gfx& g) {
        if (st == STORY) { if (story) story->draw(g); return; }
        double W = g.width(), H = g.height();
        if (st == RESULT && win.active()) { win.draw(g, winT, 0); return; }
        if (st == FIGHT || st == PAUSE || st == RESULT) {
            if (game) game->render(g);
            if (st == RESULT && resultT > 70) g.rect(0, 0, W, H, 0, 0, 0, std::min(1.0f, (resultT - 70) / 20.0f)); // fadeout do fim da luta
            if (st == FIGHT && mode == ARCADE && !(game && game->barsOff)) Text::draw(g, "ARCADE " + std::to_string(arcStep + 1) + "/" + std::to_string(arc.size()), W / 2, g.height() * (game->lb.ok && game->lb.LH > 240 ? 0.2 : 0.112), 18, 0.9f, 0.9f, 0.5f, 1, 1);
            if (st == FIGHT && mode == SURVIVAL) Text::draw(g, tr("SURVIVAL  -  VITORIAS: ", "SURVIVAL  -  WINS: ") + std::to_string(survWins), W / 2, 62, 18, 0.9f, 0.9f, 0.5f, 1, 1);
            if (st == FIGHT && mode == TRAIN) Text::draw(g, tr("TREINO  (+: PAUSA)", "TRAINING  (+: PAUSE)"), W / 2, 62, 18, 0.5f, 1, 0.6f, 1, 1);
            if (st == PAUSE) drawPause(g);
            return;
        }
        if (st == MENU && hasMenuImg) {
            Screen& m = menuImg[menuCur]; g.image(2000 + menuCur, m.px.data(), m.w, m.h, 0, 0, W, H, 1, 1, 1, 1, 0, 0, 1, 1);
            if (errT > 0) { g.rect(0, H / 2 - 50, W, 100, 0.5f, 0, 0, 0.9f); Text::draw(g, tr("ERRO: ", "ERROR: ") + err, W / 2, H / 2 - 24, 24, 1, 1, 1, 1, 1); }
            return; }
        bg(g);
        Text::draw(g, "MUGEN-NX2", 30, 8, 44, 1, 1, 1, 1); Text::draw(g, "SWITCH 2  -  MEGASLAVMAN", W - 30, 22, 22, 0.7f, 0.8f, 1, 1, 2);
        if (st == MENU) {
            const char* it[7] = {"ARCADE", "SURVIVAL", "WATCH", "VERSUS", tr("TREINO", "TRAINING"), tr("OPCOES", "OPTIONS"), tr("SAIR", "EXIT")};
            for (int i = 0; i < 7; i++) { bool s = i == menuCur; double y = H * 0.16 + i * 74; if (s) g.rect(W / 2 - 300, y - 8, 600, 66, 0.9f, 0.15f, 0.2f, 0.85f); Text::draw(g, it[i], W / 2, y, 44, 1, 1, 1, s ? 1.0f : 0.7f, 1); }
            return; }
        if (st == OPTIONS) {
            Opts& o = gOpts(); Text::draw(g, tr("OPCOES", "OPTIONS"), W / 2, 90, 44, 1, 0.9f, 0.2f, 1, 1);
            std::string v[8] = {std::to_string(o.diff) + " / 8", o.secs ? std::to_string(o.secs) + " S" : tr("SEM LIMITE", "NO LIMIT"), std::to_string(o.lifePct) + "%", std::to_string(o.rounds) + (o.rounds == 1 ? " ROUND" : " ROUNDS"), std::to_string(o.music) + "%", std::to_string(o.sfx) + "%", o.lang ? "ENGLISH" : "PORTUGUES", ""};
            const char* nm[8] = {tr("DIFICULDADE", "DIFFICULTY"), tr("TEMPO DO ROUND", "ROUND TIME"), tr("VIDA", "LIFE"), tr("ROUNDS PARA VENCER", "ROUNDS TO WIN"), tr("VOLUME MUSICA", "MUSIC VOLUME"), tr("VOLUME EFEITOS", "SOUND VOLUME"), "IDIOMA / LANGUAGE", tr("VOLTAR", "BACK")};
            for (int i = 0; i < 8; i++) { bool s = i == optCur; double y = 150 + i * 62; if (s) g.rect(W / 2 - 400, y - 6, 800, 56, 0.9f, 0.15f, 0.2f, 0.85f); Text::draw(g, nm[i], W / 2 - 370, y, 32, 1, 1, 1, s ? 1.0f : 0.75f, 0); Text::draw(g, i < 7 ? "< " + v[i] + " >" : v[i], W / 2 + 370, y, 32, 1, 0.9f, 0.3f, s ? 1.0f : 0.8f, 2); }
            Text::draw(g, tr("CIMA/BAIXO: ESCOLHER    ESQ/DIR: MUDAR    B: VOLTAR", "UP/DOWN: SELECT    LEFT/RIGHT: CHANGE    B: BACK"), W / 2, H - 48, 22, 0.8f, 0.8f, 0.8f, 1, 1); return; }
        if (st == LOADING && vs.active()) { vs.draw(g, vsT, mode == ARCADE ? arcStep + 1 : 0); if (vsLoaded && !vsWarm && game) { game->warmLifebar(g); vsWarm = true; } return; }
        if (st == LOADING && mode == TRAIN) { Text::draw(g, tr("CARREGANDO...", "LOADING..."), W / 2, H / 2 - 40, 64, 1, 1, 1, 1, 1); if (pick[0] >= 0 && pick[1] >= 0) Text::draw(g, roster[pick[0]].label + "  X  " + roster[pick[1]].label, W / 2, H / 2 + 50, 34, 0.9f, 0.85f, 0.3f, 1, 1); return; }
        if (sel.ok && (st == SELECT || st == STAGE)) { drawSelect(g); return; }
        if (st == STAGE) {
            Text::draw(g, tr("ESCOLHA O CENARIO", "CHOOSE THE STAGE"), W / 2, 90, 40, 1, 0.9f, 0.2f, 1, 1);
            int n = (int)stages.size() + 1; int vis = 11; int top = std::max(0, std::min(stageCur - vis / 2, n - vis));
            for (int i = top; i < std::min(n, top + vis); i++) { bool s = i == stageCur; double y = 150 + (i - top) * 46; std::string nm = i < (int)stages.size() ? stages[i].name : tr("ALEATORIO", "RANDOM");
                if (s) g.rect(W / 2 - 330, y - 4, 660, 44, 0.9f, 0.15f, 0.2f, 0.85f);
                Text::draw(g, nm, W / 2, y, 30, 1, 1, 1, s ? 1.0f : 0.75f, 1); }
            if (top > 0) Text::draw(g, "^", W / 2, 120, 26, 1, 1, 1, 1, 1); if (top + vis < n) Text::draw(g, "v", W / 2, 150 + vis * 46, 26, 1, 1, 1, 1, 1);
            Text::draw(g, tr("A: JOGAR     B: VOLTAR", "A: PLAY     B: BACK"), W / 2, H - 50, 24, 0.8f, 0.8f, 0.8f, 1, 1); return; }
        // SELECT
        int n = nItems(); double cell = 100, gx = (W - cols * cell) / 2, gy = 80;
        // rolagem: no maximo 5 linhas na tela (assim cabem personagens novos)
        const int VIS = 5; int rows = (n + cols - 1) / cols, curRow = cur[phase] / cols, top = std::max(0, std::min(curRow - VIS / 2, rows - VIS));
        for (int i = top * cols; i < std::min(n, (top + VIS) * cols); i++) { int cx = i % cols, cy = i / cols - top; double x = gx + cx * cell, y = gy + cy * cell;
            g.rect(x + 4, y + 4, cell - 8, cell - 8, 0.0f, 0.0f, 0.0f, 0.55f); g.rect(x + 4, y + 4, cell - 8, 2, 1, 1, 1, 0.12f);
            if (i < (int)roster.size()) portrait(g, i, x + 8, y + 8, cell - 16); else Text::draw(g, "?", x + cell / 2, y + 24, 56, 1, 0.85f, 0.2f, 1, 1); }
        auto frame = [&](int idx, float r, float gg, float b, double inset) { int cx = idx % cols, cy = idx / cols - top; if (cy < 0 || cy >= VIS) return; double x = gx + cx * cell + inset, y = gy + cy * cell + inset, w = cell - 2 * inset, t = 4;
            g.rect(x, y, w, t, r, gg, b, 1); g.rect(x, y + w - t, w, t, r, gg, b, 1); g.rect(x, y, t, w, r, gg, b, 1); g.rect(x + w - t, y, t, w, r, gg, b, 1); };
        if (pick[0] >= 0 && phase >= 1) frame(pick[0], 0.9f, 0.15f, 0.2f, 2);
        if (phase == 0 || (tick / 20) % 2 == 0) frame(cur[phase], phase == 0 ? 1.0f : 0.2f, phase == 0 ? 0.25f : 0.5f, phase == 0 ? 0.3f : 1.0f, 0);
        // painel inferior
        double py = gy + std::min(rows, VIS) * cell + 8;
        if (top > 0) Text::draw(g, "^", gx - 30, gy + 10, 30, 1, 0.85f, 0.2f, 1, 1); if (top + VIS < rows) Text::draw(g, "v", gx - 30, gy + VIS * cell - 40, 30, 1, 0.85f, 0.2f, 1, 1);
        for (int p = 0; p < 2; p++) { double x = p == 0 ? 40 : W - 40; int idx = (p == 0 ? (phase == 0 ? cur[0] : pick[0]) : (phase == 1 ? cur[1] : -1)); std::string nm = idx < 0 ? "-" : (idx >= (int)roster.size() ? tr("ALEATORIO", "RANDOM") : roster[idx].label);
            float r = p == 0 ? 1.0f : 0.3f, gg = p == 0 ? 0.35f : 0.6f, b = p == 0 ? 0.35f : 1.0f;
            std::string who = mode == WATCH ? (p == 0 ? "CPU 1" : "CPU 2") : (p == 0 ? tr("JOGADOR 1", "PLAYER 1") : (mode == TRAIN ? tr("BONECO", "DUMMY") : (p2human ? tr("JOGADOR 2", "PLAYER 2") : "CPU")));
            Text::draw(g, who, x, py, 22, r, gg, b, 1, p == 0 ? 0 : 2); Text::draw(g, nm, x, py + 26, 34, 1, 1, 1, 1, p == 0 ? 0 : 2);
            if (idx >= 0 && idx < (int)roster.size() && roster[idx].npal > 0) Text::draw(g, tr("COR ", "COLOR ") + std::to_string(palSel[p]) + "/" + std::to_string(roster[idx].npal) + "  (L/R)", x, py + 66, 20, 0.8f, 0.8f, 0.8f, 1, p == 0 ? 0 : 2); }
        const char* mn[5] = {"ARCADE", "VERSUS", tr("TREINO", "TRAINING"), "WATCH", "SURVIVAL"}; Text::draw(g, mn[mode], W / 2, 14, 30, 1, 0.9f, 0.3f, 1, 1);
        std::string hint = (mode == ARCADE || mode == SURVIVAL) ? tr("ESCOLHA SEU PERSONAGEM  -  A: CONFIRMAR   L/R: COR   B: VOLTAR", "CHOOSE YOUR CHARACTER  -  A: CONFIRM   L/R: COLOR   B: BACK") : mode == WATCH ? (phase == 0 ? tr("ESCOLHA A CPU 1  -  A: CONFIRMAR   B: VOLTAR", "CHOOSE CPU 1  -  A: CONFIRM   B: BACK") : tr("ESCOLHA A CPU 2  -  A: CONFIRMAR   B: VOLTAR", "CHOOSE CPU 2  -  A: CONFIRM   B: BACK")) : mode == TRAIN && phase == 1 ? tr("ESCOLHA O BONECO DE TREINO  -  A: CONFIRMAR   B: VOLTAR", "CHOOSE THE TRAINING DUMMY  -  A: CONFIRM   B: BACK") : phase == 0 ? tr("ESCOLHA O JOGADOR 1  -  A: CONFIRMAR   L/R: COR   B: VOLTAR", "CHOOSE PLAYER 1  -  A: CONFIRM   L/R: COLOR   B: BACK") : (p2human ? tr("JOGADOR 2 ESCOLHE  -  A: CONFIRMAR   B: VOLTAR", "PLAYER 2 CHOOSES  -  A: CONFIRM   B: BACK") : (in2 ? tr("ESCOLHA O ADVERSARIO (CPU)  -  A: CONFIRMAR   +: TROCAR PARA 2 JOGADORES", "CHOOSE THE OPPONENT (CPU)  -  A: CONFIRM   +: SWITCH TO 2 PLAYERS") : tr("ESCOLHA O ADVERSARIO (CPU)  -  A: CONFIRMAR   B: VOLTAR", "CHOOSE THE OPPONENT (CPU)  -  A: CONFIRM   B: BACK")));
        Text::draw(g, hint, W / 2, H - 38, 20, 0.75f, 0.8f, 0.9f, 1, 1);
        
        if (errT > 0) { g.rect(0, H / 2 - 50, W, 100, 0.5f, 0, 0, 0.9f); Text::draw(g, tr("ERRO: ", "ERROR: ") + err, W / 2, H / 2 - 24, 24, 1, 1, 1, 1, 1); }
    }
};

} // namespace mgn

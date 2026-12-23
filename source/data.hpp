// Carregamento de dados MUGEN: .def, .air, .cmd, .cns/.st  (C++17)
#pragma once
#include "expr.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <unordered_map>
#include <set>
#include <functional>

namespace mgn {

inline std::string lower(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }
inline std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b-1])) b--;
    return s.substr(a, b - a);
}
inline bool readFile(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary); if (!f) return false;
    std::stringstream ss; ss << f.rdbuf(); out = ss.str();
    if (out.size() >= 3 && (unsigned char)out[0] == 0xEF && (unsigned char)out[1] == 0xBB && (unsigned char)out[2] == 0xBF) out.erase(0, 3);
    return true;
}
inline std::string dirOf(const std::string& p) { size_t i = p.find_last_of("/\\"); return i == std::string::npos ? "" : p.substr(0, i + 1); }

struct Sec { std::string name; std::vector<std::pair<std::string, std::string>> kv; };

inline std::vector<Sec> parseIni(const std::string& text) {
    std::vector<Sec> out; std::istringstream is(text); std::string line;
    while (std::getline(is, line)) {
        // remove comentario ; fora de aspas
        bool q = false; size_t cut = std::string::npos;
        for (size_t i = 0; i < line.size(); i++) { if (line[i] == '"') q = !q; else if (line[i] == ';' && !q) { cut = i; break; } }
        if (cut != std::string::npos) line.erase(cut);
        line = trim(line); if (line.empty()) continue;
        if (line[0] == '[') {
            size_t e = line.find(']'); Sec s; s.name = lower(trim(line.substr(1, e == std::string::npos ? std::string::npos : e - 1)));
            out.push_back(std::move(s)); continue;
        }
        if (out.empty()) continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        out.back().kv.push_back({lower(trim(line.substr(0, eq))), trim(line.substr(eq + 1))});
    }
    return out;
}

// ---------------------------------------------------------------- AIR
struct Box { int x1, y1, x2, y2; };
struct AFrame { int g = 0, n = 0, x = 0, y = 0, time = 0; int flipH = 0, flipV = 0; std::string trans; float xs = 1, ys = 1; std::vector<Box> c1, c2; };
struct Anim { std::vector<AFrame> f; int loopstart = 0; int total = 0; /* total<0 => infinito */ };
using AirMap = std::map<int, Anim>;

inline void finishAnim(Anim& a) {
    a.total = 0; bool inf = false;
    for (auto& f : a.f) { if (f.time < 0) inf = true; else a.total += f.time; }
    if (inf) a.total = -1;
}
inline AirMap parseAir(const std::string& txt) {
    AirMap m; int cur = -1; Anim* A = nullptr;
    std::vector<Box> d1, d2, p1, p2; bool hasP1 = false, hasP2 = false; std::vector<Box>* curBox = nullptr;
    std::istringstream is(txt); std::string raw;
    while (std::getline(is, raw)) {
        size_t sc = raw.find(';'); if (sc != std::string::npos) raw.erase(sc);
        std::string line = lower(trim(raw)); if (line.empty()) continue;
        if (line[0] == '[') {
            if (line.find("begin action") != std::string::npos) {
                if (A) finishAnim(*A);
                size_t p = line.find("action") + 6; cur = atoi(line.c_str() + p);
                A = &m[cur]; A->f.clear(); A->loopstart = 0; d1.clear(); d2.clear(); p1.clear(); p2.clear(); hasP1 = hasP2 = false;
            }
            continue;
        }
        if (!A) continue;
        if (line.rfind("loopstart", 0) == 0) { A->loopstart = (int)A->f.size(); continue; }
        if (line.rfind("clsn", 0) == 0) {
            bool isdef = line.find("default") != std::string::npos; int which = line[4] - '0';
            size_t col = line.find(':');
            if (col != std::string::npos) { // clsnX[default]: N
                if (isdef) { curBox = which == 1 ? &d1 : &d2; curBox->clear(); }
                else if (which == 1) { p1.clear(); hasP1 = true; curBox = &p1; } else { p2.clear(); hasP2 = true; curBox = &p2; }
                continue;
            }
            size_t eq = line.find('=');
            if (eq != std::string::npos && curBox) {
                int v[4] = {0,0,0,0}; int k = 0; std::string rest = line.substr(eq + 1); std::stringstream ss(rest); std::string tok;
                while (std::getline(ss, tok, ',') && k < 4) v[k++] = (int)atof(trim(tok).c_str());
                if (k == 4) curBox->push_back({std::min(v[0], v[2]), std::min(v[1], v[3]), std::max(v[0], v[2]), std::max(v[1], v[3])});
            }
            continue;
        }
        // frame:  g,n,x,y,time[,flip[,trans...]]
        std::vector<std::string> pr; { std::stringstream ss(line); std::string tok; while (std::getline(ss, tok, ',')) pr.push_back(trim(tok)); }
        if (pr.size() >= 5) {
            AFrame f; f.g = atoi(pr[0].c_str()); f.n = atoi(pr[1].c_str()); f.x = (int)atof(pr[2].c_str()); f.y = (int)atof(pr[3].c_str()); f.time = (int)atof(pr[4].c_str());
            if (pr.size() > 5) { f.flipH = pr[5].find('h') != std::string::npos; f.flipV = pr[5].find('v') != std::string::npos; }
            if (pr.size() > 6) f.trans = pr[6];
            if (pr.size() > 8 && !pr[7].empty() && !pr[8].empty()) { f.xs = (float)atof(pr[7].c_str()); f.ys = (float)atof(pr[8].c_str()); }
            f.c1 = hasP1 ? p1 : d1; f.c2 = hasP2 ? p2 : d2; hasP1 = hasP2 = false; p1.clear(); p2.clear();
            A->f.push_back(std::move(f));
        }
    }
    if (A) finishAnim(*A);
    return m;
}

// ---------------------------------------------------------------- CMD
enum { K_U = 1, K_D = 2, K_L = 4, K_R = 8, K_A = 16, K_B = 32, K_C = 64, K_X = 128, K_Y = 256, K_Z = 512, K_S = 1024 };
enum { P_ZR = 1 << 16, P_ZL = 1 << 17 }; // botoes ZR/ZL do controle, traduzidos por personagem antes da luta
struct CmdElem { int dirs = 0; int btn = 0; bool release = false, hold = false, fourway = false, nonext = false; };
struct Cmd { std::string name; std::vector<CmdElem> seq; int time = 15; int buf = 1; };

// Interpreta o texto "~D, DF, F, a+b"
inline std::vector<CmdElem> parseCmdSeq(const std::string& s) {
    std::vector<CmdElem> out; std::stringstream ss(s); std::string tok;
    while (std::getline(ss, tok, ',')) {
        tok = trim(tok); if (tok.empty()) continue;
        CmdElem e; size_t i = 0;
        std::string t = tok;
        // modificadores iniciais
        while (i < t.size() && (t[i] == '~' || t[i] == '/' || t[i] == '$' || t[i] == '>')) {
            if (t[i] == '~') e.release = true; else if (t[i] == '/') e.hold = true; else if (t[i] == '$') e.fourway = true; else e.nonext = true; i++;
        }
        while (i < t.size() && isdigit((unsigned char)t[i])) i++; // tempo de segurar: ignorado
        // teclas separadas por +
        std::string body = t.substr(i); std::stringstream bs(body); std::string kt;
        // pode haver "$" no meio (ex.: "a+$D"): tratamos removendo
        while (std::getline(bs, kt, '+')) {
            kt = trim(kt);
            if (!kt.empty() && kt[0] == '$') { e.fourway = true; kt = kt.substr(1); }
            if (!kt.empty() && kt[0] == '/') { e.hold = true; kt = kt.substr(1); }
            if (!kt.empty() && kt[0] == '~') { e.release = true; kt = kt.substr(1); }
            std::string k = kt;
            if (k == "U") e.dirs |= K_U; else if (k == "D") e.dirs |= K_D; else if (k == "B") e.dirs |= K_L; /* relativo, trocado depois */
            else if (k == "F") e.dirs |= K_R;
            else if (k == "UB") e.dirs |= K_U | K_L; else if (k == "UF") e.dirs |= K_U | K_R;
            else if (k == "DB") e.dirs |= K_D | K_L; else if (k == "DF") e.dirs |= K_D | K_R;
            else if (k == "a") e.btn |= K_A; else if (k == "b") e.btn |= K_B; else if (k == "c") e.btn |= K_C;
            else if (k == "x") e.btn |= K_X; else if (k == "y") e.btn |= K_Y; else if (k == "z") e.btn |= K_Z; else if (k == "s") e.btn |= K_S;
        }
        out.push_back(e);
    }
    return out;
}

// ---------------------------------------------------------------- CNS
struct Ctrl {
    std::string type;
    std::vector<NP> all;                       // triggerall
    std::map<int, std::vector<NP>> trig;       // trigger1, trigger2...
    std::unordered_map<std::string, NP> par;   // parametros
    int persistent = 1; bool ignoreHitPause = false;
    int uid = 0; // indice unico dentro do personagem
    std::string label; // nome escrito em [State -1, nome], usado na lista de golpes
};
struct StateDef {
    int no = 0; std::unordered_map<std::string, NP> par; std::vector<Ctrl> ctrls;
};
using StateMap = std::map<int, StateDef>;

inline NP parseExpr(const std::string& s) { Parser p(s); return p.parse(); }

struct ParseStats { int ctrls = 0, badParams = 0; std::vector<std::string> bad; };

inline void loadStates(const std::string& text, StateMap& st, int& uidCounter, ParseStats* ps = nullptr) {
    auto secs = parseIni(text); StateDef* cur = nullptr; std::set<int> seen;
    for (auto& s : secs) {
        if (s.name.rfind("statedef", 0) == 0) {
            int no = atoi(s.name.c_str() + 8);
            // como no MUGEN: num estado repetido vale a PRIMEIRA definicao; os especiais (-1, -2, -3) de arquivos diferentes se somam
            const bool had = st.count(no) != 0; if (had && no >= 0) { cur = nullptr; continue; }
            if (!had) { StateDef nd; nd.no = no; st[no] = std::move(nd); } cur = &st[no];
            for (auto& kv : s.kv) { NP e = parseExpr(kv.second); if (e) cur->par[kv.first] = std::move(e); }
        } else if (s.name.rfind("state", 0) == 0 && cur) {
            Ctrl c; c.uid = uidCounter++;
            { size_t cm = s.name.find(','); if (cm != std::string::npos) c.label = trim(s.name.substr(cm + 1)); }
            for (auto& kv : s.kv) {
                const std::string& k = kv.first;
                if (k == "type") { c.type = lower(kv.second); continue; }
                NP e = parseExpr(kv.second);
                if (!e) { if (ps) { ps->badParams++; if (ps->bad.size() < 20) ps->bad.push_back(k + " = " + kv.second); } continue; }
                if (k == "triggerall") c.all.push_back(std::move(e));
                else if (k.rfind("trigger", 0) == 0) { int n = atoi(k.c_str() + 7); c.trig[n].push_back(std::move(e)); }
                else if (k == "persistent") { c.persistent = e->k == Node::Num ? e->val.n() : 1; }
                else if (k == "ignorehitpause") { c.ignoreHitPause = e->k == Node::Num ? e->val.n() != 0 : false; }
                else c.par[k] = std::move(e);
            }
            if (ps) ps->ctrls++;
            cur->ctrls.push_back(std::move(c));
        }
    }
}

// ---------------------------------------------------------------- Def + constantes
struct CharData {
    std::string dir, name = "?";
    std::string sffFile, airFile, sndFile, displayName; int lcw = 320; /* localcoord do personagem */ std::vector<std::pair<int,std::string>> palFiles; std::vector<int> palDefaults;
    AirMap air; std::vector<Cmd> cmds; StateMap states;
    std::unordered_map<std::string, Val> consts;
    std::vector<std::pair<std::string, std::string>> commonRemap;
    std::vector<std::string> quotes; // [Quotes] victoryN
    std::string author; // gatilho AuthorName
    int uidCount = 0;
    double xscale = 1, yscale = 1;
};

inline void addConsts(CharData& cd, const std::string& cnsText) {
    auto secs = parseIni(cnsText);
    for (auto& s : secs) {
        if (s.name != "data" && s.name != "size" && s.name != "velocity" && s.name != "movement" && s.name != "quotes") continue;
        for (auto& kv : s.kv) {
            std::string base = s.name + "." + kv.first;
            std::vector<std::string> parts; { std::stringstream ss(kv.second); std::string t; while (std::getline(ss, t, ',')) parts.push_back(trim(t)); }
            auto mk = [&](const std::string& v) { bool f = v.find('.') != std::string::npos; return f ? Val::Flt(atof(v.c_str())) : Val::Int(atoi(v.c_str())); };
            if (parts.empty()) continue;
            if (s.name == "quotes") { if (kv.first.rfind("victory", 0) == 0) { std::string q = kv.second; size_t a = q.find('"'), b = q.rfind('"'); if (a != std::string::npos && b > a + 1) cd.quotes.push_back(q.substr(a + 1, b - a - 1)); } continue; }
            if (parts.size() == 1) { cd.consts[base] = mk(parts[0]); cd.consts[base + ".x"] = mk(parts[0]); }
            else { cd.consts[base + ".x"] = mk(parts[0]); cd.consts[base + ".y"] = mk(parts[1]); if (parts.size() > 2) cd.consts[base + ".z"] = mk(parts[2]); cd.consts[base] = mk(parts[0]); }
        }
    }
    // nomes usados nos estados: velocity.jump.y = componente y de jump.neu (idem airjump)
    for (const char* k : {"velocity.jump", "velocity.airjump"}) { auto it = cd.consts.find(std::string(k) + ".neu.y"); if (it != cd.consts.end()) { Val v = it->second; cd.consts[std::string(k) + ".y"] = v; } }
    if (cd.consts.count("size.xscale")) cd.xscale = cd.consts["size.xscale"].d();
    if (cd.consts.count("size.yscale")) cd.yscale = cd.consts["size.yscale"].d();
}

inline void loadCommands(const std::string& text, std::vector<Cmd>& out) {
    auto secs = parseIni(text);
    for (auto& s : secs) {
        if (s.name != "command") continue;
        Cmd c; std::string seq;
        for (auto& kv : s.kv) {
            if (kv.first == "name") { c.name = lower(trim(kv.second)); if (!c.name.empty() && c.name[0] == '"') c.name = c.name.substr(1, c.name.size() - 2); }
            else if (kv.first == "command") seq = kv.second;
            else if (kv.first == "time") c.time = atoi(kv.second.c_str());
            else if (kv.first == "buffer.time") c.buf = atoi(kv.second.c_str());
        }
        c.seq = parseCmdSeq(seq); if (c.buf < 1) c.buf = 1;
        if (!c.name.empty()) out.push_back(std::move(c));
    }
}

inline bool loadChar(const std::string& defPath, CharData& cd, std::string* err = nullptr, ParseStats* ps = nullptr) {
    std::string txt; if (!readFile(defPath, txt)) { if (err) *err = "nao abriu " + defPath; return false; }
    cd.dir = dirOf(defPath);
    auto secs = parseIni(txt); std::vector<std::string> stFiles; std::string stcommon, cmdf, cnsf;
    auto unq = [](std::string v) { v = trim(v); if (v.size() >= 2 && v[0] == '"') v = v.substr(1, v.size() - 2); return v; };
    for (auto& s : secs) {
        if (s.name == "info") for (auto& kv : s.kv) { if (kv.first == "author") cd.author = unq(kv.second); else if (kv.first == "name") cd.name = unq(kv.second); else if (kv.first == "displayname") cd.displayName = unq(kv.second); else if (kv.first == "localcoord") cd.lcw = std::max(1, atoi(kv.second.c_str()));
            else if (kv.first == "pal.defaults") { std::stringstream ps2(kv.second); std::string q; while (std::getline(ps2, q, ',')) cd.palDefaults.push_back(atoi(q.c_str())); } }
        if (s.name == "files") for (auto& kv : s.kv) {
            std::string v = unq(kv.second);
            if (kv.first == "sprite") cd.sffFile = v; else if (kv.first == "anim") cd.airFile = v; else if (kv.first == "sound") cd.sndFile = v;
            else if (kv.first == "cmd") cmdf = v; else if (kv.first == "cns") cnsf = v; else if (kv.first == "stcommon") stcommon = v;
            else if (kv.first.rfind("pal", 0) == 0 && kv.first.size() > 3 && isdigit((unsigned char)kv.first[3])) cd.palFiles.push_back({atoi(kv.first.c_str() + 3), v});
            else if (kv.first.rfind("st", 0) == 0 && kv.first != "stcommon") stFiles.push_back(v);
        }
    }
    auto rd = [&](const std::string& f, std::string& o) { if (readFile(cd.dir + f, o)) return true; std::string l = lower(f); return readFile(cd.dir + l, o); };
    std::string t;
    if (!cd.airFile.empty() && rd(cd.airFile, t)) cd.air = parseAir(t);
    if (!cmdf.empty() && rd(cmdf, t)) { loadCommands(t, cd.cmds); }
    if (!cnsf.empty() && rd(cnsf, t)) { addConsts(cd, t); }
    size_t ch = lower(cd.dir).rfind("chars/"); // personagens antigos (WinMUGEN) usam o common1.cns de data/
    // prioridade do MUGEN: st, st0..st9, cns, cmd e por ultimo o stcommon (so completa o que falta)
    std::set<std::string> done; // o mesmo arquivo citado em st e cns nao pode somar os estados negativos duas vezes
    for (auto& f : stFiles) if (done.insert(lower(f)).second && rd(f, t)) loadStates(t, cd.states, cd.uidCount, ps);
    if (!cnsf.empty() && done.insert(lower(cnsf)).second && rd(cnsf, t)) loadStates(t, cd.states, cd.uidCount, ps);
    if (!cmdf.empty() && done.insert(lower(cmdf)).second && rd(cmdf, t)) loadStates(t, cd.states, cd.uidCount, ps);
    if (!stcommon.empty() && (rd(stcommon, t) || (ch != std::string::npos && (readFile(cd.dir.substr(0, ch) + "data/" + stcommon, t) || readFile(cd.dir.substr(0, ch) + "data/" + lower(stcommon), t))))) loadStates(t, cd.states, cd.uidCount, ps);
    return true;
}

} // namespace mgn

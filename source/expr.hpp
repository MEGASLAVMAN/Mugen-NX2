// Interpretador de expressoes MUGEN (cabecalho unico, C++17, sem dependencias)
#pragma once
#include <string>
#include <vector>
#include <memory>
#include <cmath>
#include <cstdlib>
#include <cctype>
#include <cstdint>
#include <algorithm>

namespace mgn {

struct InternPool { std::vector<std::string> v; };
inline InternPool& pool_() { static InternPool p; return p; }
inline int intern(const std::string& s) {
    auto& v = pool_().v;
    for (size_t i = 0; i < v.size(); i++) if (v[i] == s) return (int)i;
    v.push_back(s); return (int)v.size() - 1;
}
inline const std::string& internStr(int id) { return pool_().v[id]; }
struct Val {
    enum T : uint8_t { I, F, BAD, S } t = I;
    int32_t i = 0; double f = 0;
    Val() {}
    static Val Int(int32_t v) { Val x; x.t = I; x.i = v; return x; }
    static Val Flt(double v) { Val x; x.t = F; x.f = v; return x; }
    static Val Bad() { Val x; x.t = BAD; return x; }
    static Val Str(const std::string& s) { Val x; x.t = S; x.i = intern(s); return x; }
    bool isStr() const { return t == S; }
    double d() const { return t == F ? f : (double)i; }
    int32_t n() const { return t == F ? (int32_t)f : i; }
    bool truth() const { return t == F ? f != 0 : i != 0; }
    bool bad() const { return t == BAD; }
};

enum class Tk { End, Num, Str, Id, Op };
struct Token { Tk k = Tk::End; std::string s; double num = 0; bool isf = false; };

struct Node;
using NP = std::unique_ptr<Node>;
struct Node {
    enum K { Num, Str, Call, Un, Bin, Interval, Redir, List, CmpTail } k = Num;
    Val val;                 // Num
    std::string s;           // Str / nome / operador
    std::vector<NP> a;       // argumentos / filhos
    bool lo_incl = true, hi_incl = true; // Interval
    mutable int cid = -1;    // cache de id resolvido (gatilho/operador)
};

class Lexer {
public:
    explicit Lexer(const std::string& src) { run(src); }
    std::vector<Token> t;
private:
    void run(const std::string& s) {
        size_t i = 0, n = s.size();
        while (i < n) {
            unsigned char c = s[i];
            if (isspace(c)) { i++; continue; }
            if (c == ';') break;
            if (isdigit(c) || (c == '.' && i + 1 < n && isdigit((unsigned char)s[i+1]))) {
                size_t j = i; bool f = false;
                while (j < n && isdigit((unsigned char)s[j])) j++;
                if (j < n && s[j] == '.') { f = true; j++; while (j < n && isdigit((unsigned char)s[j])) j++; }
                Token k; k.k = Tk::Num; k.num = atof(s.substr(i, j - i).c_str()); k.isf = f; t.push_back(k); i = j; continue;
            }
            if (isalpha(c) || c == '_') {
                size_t j = i;
                while (j < n && (isalnum((unsigned char)s[j]) || s[j] == '_' || s[j] == '.')) j++;
                // um ponto final nao faz parte do identificador
                while (j > i + 1 && s[j-1] == '.') j--;
                Token k; k.k = Tk::Id; k.s = s.substr(i, j - i);
                for (auto& ch : k.s) ch = (char)tolower((unsigned char)ch);
                t.push_back(k); i = j; continue;
            }
            if (c == '"') {
                size_t j = i + 1; std::string v;
                while (j < n && s[j] != '"') v += s[j++];
                Token k; k.k = Tk::Str; k.s = v; t.push_back(k); i = j < n ? j + 1 : j; continue;
            }
            static const char* two[] = {":=", "!=", "<=", ">=", "&&", "||", "^^", "**", nullptr};
            bool done = false;
            for (int q = 0; two[q]; q++) if (s.compare(i, 2, two[q]) == 0) {
                Token k; k.k = Tk::Op; k.s = two[q]; t.push_back(k); i += 2; done = true; break; }
            if (done) continue;
            Token k; k.k = Tk::Op; k.s = std::string(1, (char)c); t.push_back(k); i++;
        }
    }
};

class Parser {
public:
    explicit Parser(const std::string& src) : lx(src) {}
    // Lista separada por virgulas no nivel mais alto (ex.: "3, -4" ou "AnimElem = 2, >= 1")
    NP parse() {
        err.clear();
        NP r = top();
        if (err.empty() && p < lx.t.size()) fail("sobrou texto");
        return err.empty() ? std::move(r) : nullptr;
    }
    std::string err;
private:
    Lexer lx; size_t p = 0;
    const Token& cur() { static Token e; return p < lx.t.size() ? lx.t[p] : e; }
    bool isop(const char* o) { return cur().k == Tk::Op && cur().s == o; }
    bool isopAt(size_t q, const char* o) { return q < lx.t.size() && lx.t[q].k == Tk::Op && lx.t[q].s == o; }
    void fail(const char* m) { if (err.empty()) err = m; }
    bool eat(const char* o) { if (isop(o)) { p++; return true; } return false; }

    bool atItemEnd() { return cur().k == Tk::End || isop(",") || isop(")"); }
    NP emptyNode() { auto e = std::make_unique<Node>(); e->k = Node::Str; e->s = ""; return e; }
    NP top() {
        NP first = isop(",") ? emptyNode() : expr(0);
        if (!isop(",")) return first;
        auto l = std::make_unique<Node>(); l->k = Node::List; l->a.push_back(std::move(first));
        while (eat(",")) l->a.push_back(atItemEnd() ? emptyNode() : listItem());
        return l;
    }
    NP listItem() {
        static const char* cmp[] = {"<=", ">=", "<", ">", "=", "!=", nullptr};
        for (int q = 0; cmp[q]; q++) if (isop(cmp[q])) {
            auto n = std::make_unique<Node>(); n->k = Node::CmpTail; n->s = cmp[q]; p++;
            n->a.push_back(expr(8)); return n;
        }
        return expr(0);
    }
    static int prec(const std::string& o) {
        if (o == "||") return 1; if (o == "^^") return 2; if (o == "&&") return 3;
        if (o == "|") return 4; if (o == "^") return 5; if (o == "&") return 6;
        if (o == ":=") return 7;
        if (o == "=" || o == "!=") return 8;
        if (o == "<" || o == "<=" || o == ">" || o == ">=") return 9;
        if (o == "+" || o == "-") return 10;
        if (o == "*" || o == "/" || o == "%") return 11;
        if (o == "**") return 12;
        return -1;
    }
    bool intervalAhead() {
        if (isop("[")) return true;
        if (!isop("(")) return false;
        if (p + 1 < lx.t.size() && lx.t[p+1].k == Tk::Id && isRedir(lx.t[p+1].s)) return false;
        int depth = 0;
        for (size_t q = p; q < lx.t.size(); q++) {
            if (lx.t[q].k == Tk::Op) {
                if (lx.t[q].s == "(" || lx.t[q].s == "[") depth++;
                else if (lx.t[q].s == ")" || lx.t[q].s == "]") { depth--; if (depth == 0) return false; }
                else if (lx.t[q].s == "," && depth == 1) return true;
            }
        }
        return false;
    }
    NP interval() {
        auto n = std::make_unique<Node>(); n->k = Node::Interval;
        n->lo_incl = isop("["); p++;
        n->a.push_back(expr(0));
        if (!eat(",")) { fail("esperava , no intervalo"); return n; }
        n->a.push_back(expr(0));
        if (isop("]")) n->hi_incl = true; else if (isop(")")) n->hi_incl = false; else { fail("intervalo nao fechado"); return n; }
        p++; return n;
    }
    NP expr(int minp) {
        NP lhs = unary();
        while (err.empty()) {
            if (cur().k != Tk::Op) break;
            std::string o = cur().s; int pr = prec(o);
            if (pr < 0 || pr < minp) break;
            p++;
            NP rhs;
            if ((o == "=" || o == "!=") && intervalAhead()) rhs = interval();
            else rhs = (o == "**") ? expr(pr) : expr(pr + 1);
            auto b = std::make_unique<Node>(); b->k = Node::Bin; b->s = o;
            b->a.push_back(std::move(lhs)); b->a.push_back(std::move(rhs)); lhs = std::move(b);
            // "timemod = d, r && ..." e "animelem = n, >= m && ...": o segundo valor e do gatilho, nao do && que vem depois
            if (o == "=" && lhs->a[0]->k == Node::Call && (lhs->a[0]->s == "timemod" || lhs->a[0]->s == "animelem") && eat(",")) {
                auto l = std::make_unique<Node>(); l->k = Node::List; l->a.push_back(std::move(lhs));
                static const char* cmp[] = {"<=", ">=", "<", ">", "=", "!=", nullptr}; NP it;
                for (int q = 0; cmp[q] && !it; q++) if (isop(cmp[q])) { it = std::make_unique<Node>(); it->k = Node::CmpTail; it->s = cmp[q]; p++; it->a.push_back(expr(8)); }
                if (!it) it = expr(pr + 1);
                l->a.push_back(std::move(it)); lhs = std::move(l);
            }
        }
        return lhs;
    }
    NP unary() {
        if (isop("!") || isop("-") || isop("~") || isop("+")) {
            std::string o = cur().s; p++;
            auto n = std::make_unique<Node>(); n->k = Node::Un; n->s = o; n->a.push_back(unary()); return n;
        }
        return primary();
    }
    static bool isRedir(const std::string& s) {
        return s == "parent" || s == "root" || s == "helper" || s == "target" || s == "partner" || s == "enemy" ||
               s == "enemynear" || s == "playerid" || s == "p2" || s == "p1";
    }
    NP primary() {
        const Token t = cur();
        if (t.k == Tk::Num) { p++; auto n = std::make_unique<Node>(); n->k = Node::Num; n->val = t.isf ? Val::Flt(t.num) : Val::Int((int32_t)t.num); return n; }
        if (t.k == Tk::Str) { p++; auto n = std::make_unique<Node>(); n->k = Node::Str; n->s = t.s; return n; }
        if (t.k == Tk::Op && t.s == "(") {
            p++; auto e = top(); if (!eat(")")) fail("faltou )");
            if (e && e->k == Node::List && e->a.size() == 2 && e->a[0] && e->a[0]->k == Node::Call && isRedir(e->a[0]->s)) {
                auto r = std::make_unique<Node>(); r->k = Node::Redir; r->s = e->a[0]->s;
                for (auto& q : e->a[0]->a) r->a.push_back(std::move(q));
                r->a.push_back(std::move(e->a[1])); return r;
            }
            return e;
        }
        if (t.k == Tk::Id) {
            p++;
            // redirecionamento: parent, ...  /  helper(1000), ...  / enemy(0), ...
            size_t save = p; std::vector<NP> rargs; bool hadParen = false;
            if (isRedir(t.s)) {
                if (isop("(")) { hadParen = true; p++; if (!isop(")")) { rargs.push_back(expr(0)); while (eat(",")) rargs.push_back(expr(0)); } if (!eat(")")) fail("faltou )"); }
                if (isop(",")) {
                    p++; auto n = std::make_unique<Node>(); n->k = Node::Redir; n->s = t.s;
                    for (auto& a : rargs) n->a.push_back(std::move(a));
                    n->a.push_back(unary()); return n;
                }
                p = save; rargs.clear(); (void)hadParen;
            }
            auto n = std::make_unique<Node>(); n->k = Node::Call; n->s = t.s;
            if ((isop("-") || isop("+")) && (p + 1 >= lx.t.size() || isopAt(p + 1, ","))) { n->s += cur().s; p++; return n; }
            if (isop("(")) {
                p++;
                if (!isop(")")) { n->a.push_back(expr(0)); while (eat(",")) n->a.push_back(expr(0)); }
                if (!eat(")")) fail("faltou ) na chamada");
            } else if (cur().k == Tk::Id && (cur().s == "x" || cur().s == "y" || cur().s == "z")) {
                auto ax = std::make_unique<Node>(); ax->k = Node::Str; ax->s = cur().s; p++; n->a.push_back(std::move(ax));
            }
            return n;
        }
        fail("token inesperado"); return std::make_unique<Node>();
    }
};

} // namespace mgn

#pragma once
#include "game.hpp"
#include <list>
#include <unordered_map>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
namespace mgn {
struct GlesGfx : Gfx {
    int W = 1280, H = 720; GLuint prog = 0, vao = 0, vbo = 0; GLint uRect, uScreen, uAlpha, uFlip, uUvs, uUseTex, uColor, uPivot, uRotcs, uFxm, uFxa;
    struct Tex { GLuint id = 0; int w = 0, h = 0; bool ok = false; size_t bytes = 0; std::list<uint64_t>::iterator it; int ox = 0, oy = 0; }; // ox/oy: borda transparente cortada
    std::unordered_map<int, Tex> imgs; std::unordered_map<uint64_t, Tex> cache; std::list<uint64_t> lru; size_t used = 0, budget = 220u * 1024 * 1024;
    FILE* lg = nullptr;
    int width() override { return W; } int height() override { return H; }

    static GLuint compile(GLenum t, const char* s, FILE* lg) { GLuint sh = glCreateShader(t); glShaderSource(sh, 1, &s, NULL); glCompileShader(sh); GLint ok; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok); if (!ok) { char b[512]; glGetShaderInfoLog(sh, 512, NULL, b); if (lg) fprintf(lg, "shader: %s\n", b); } return sh; }
    void init(int w, int h, FILE* log) {
        W = w; H = h; lg = log;
        const char* vs = "#version 300 es\nlayout(location=0) in vec2 p; uniform vec4 rect; uniform vec2 screen; uniform float flip; uniform vec4 uvs; uniform vec2 pivot; uniform vec2 rotcs; out vec2 uv;\n"
            "void main(){ uv = uvs.xy + vec2(flip > 0.5 ? 1.0 - p.x : p.x, p.y) * uvs.zw; vec2 q = rect.xy + p * rect.zw; vec2 dd = q - pivot; q = pivot + vec2(dd.x * rotcs.x + dd.y * rotcs.y, -dd.x * rotcs.y + dd.y * rotcs.x); gl_Position = vec4(q.x / screen.x * 2.0 - 1.0, 1.0 - q.y / screen.y * 2.0, 0.0, 1.0); }\n";
        const char* fs = "#version 300 es\nprecision mediump float; in vec2 uv; uniform sampler2D tex; uniform vec4 color; uniform float useTex; uniform vec3 fxm; uniform vec3 fxa; out vec4 o;\n"
            "void main(){ vec4 c = useTex > 0.5 ? texture(tex, uv) : vec4(1.0); o = vec4(clamp(c.rgb * color.rgb * fxm + fxa * c.a, 0.0, 1.0), c.a * color.a); }\n";
        prog = glCreateProgram(); glAttachShader(prog, compile(GL_VERTEX_SHADER, vs, lg)); glAttachShader(prog, compile(GL_FRAGMENT_SHADER, fs, lg)); glLinkProgram(prog);
        uRect = glGetUniformLocation(prog, "rect"); uScreen = glGetUniformLocation(prog, "screen"); uFlip = glGetUniformLocation(prog, "flip"); uUvs = glGetUniformLocation(prog, "uvs");
        uUseTex = glGetUniformLocation(prog, "useTex"); uColor = glGetUniformLocation(prog, "color"); uPivot = glGetUniformLocation(prog, "pivot"); uRotcs = glGetUniformLocation(prog, "rotcs"); uFxm = glGetUniformLocation(prog, "fxm"); uFxa = glGetUniformLocation(prog, "fxa");
        glUseProgram(prog); glUniform2f(glGetUniformLocation(prog, "rotcs"), 1.0f, 0.0f); glUniform2f(glGetUniformLocation(prog, "pivot"), 0, 0); glUniform3f(glGetUniformLocation(prog, "fxm"), 1, 1, 1); glUniform3f(glGetUniformLocation(prog, "fxa"), 0, 0, 0);
        float q[] = {0, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0, 1};
        glGenVertexArrays(1, &vao); glBindVertexArray(vao); glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, sizeof(q), q, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 8, (void*)0); glEnableVertexAttribArray(0);
        glEnable(GL_BLEND);
    }
    void clear(float r, float g, float b) { glViewport(0, 0, W, H); glClearColor(r, g, b, 1); glClear(GL_COLOR_BUFFER_BIT); glUseProgram(prog); glUniform2f(uScreen, (float)W, (float)H); glBindVertexArray(vao); }
    Tex& tex(Sff& s, int k) {
        uint64_t key = ((uint64_t)(uintptr_t)&s * 1000003ull) ^ (uint64_t)k; auto it = cache.find(key);
        if (it != cache.end()) { lru.erase(it->second.it); lru.push_front(key); it->second.it = lru.begin(); return it->second; }
        u64 a0 = armGetSystemTick(); Tex t; std::vector<uint32_t> px; t.ok = s.decode(k, px, t.w, t.h);
        if (t.ok && (long)t.w * t.h > 300000) { // quadros grandes (ex.: ROUND/KO em tela cheia) sao quase todos transparentes: guarda so a parte visivel
            int x0 = t.w, y0 = t.h, x1 = -1, y1 = -1; for (int j = 0; j < t.h; j++) for (int i = 0; i < t.w; i++) if (px[(size_t)j * t.w + i] >> 24) { x0 = std::min(x0, i); x1 = std::max(x1, i); y0 = std::min(y0, j); y1 = std::max(y1, j); }
            if (x1 < 0) { x0 = y0 = x1 = y1 = 0; }
            int cw = x1 - x0 + 1, ch = y1 - y0 + 1; std::vector<uint32_t> c((size_t)cw * ch); for (int j = 0; j < ch; j++) memcpy(&c[(size_t)j * cw], &px[(size_t)(y0 + j) * t.w + x0], (size_t)cw * 4); px.swap(c); t.ox = x0; t.oy = y0; t.w = cw; t.h = ch;
        }
        if (t.ok && (long)t.w * t.h > 0) {
            t.bytes = (size_t)t.w * t.h * 4; while (used + t.bytes > budget && !lru.empty()) { uint64_t old = lru.back(); lru.pop_back(); auto o = cache.find(old); if (o != cache.end()) { glDeleteTextures(1, &o->second.id); used -= o->second.bytes; cache.erase(o); } }
            glGenTextures(1, &t.id); glBindTexture(GL_TEXTURE_2D, t.id); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, t.w, t.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
            GLint f = s.smooth ? GL_LINEAR : GL_NEAREST; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, f); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, f);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            used += t.bytes;
        }
        missTicks += armGetSystemTick() - a0; misses++;
        lru.push_front(key); t.it = lru.begin(); return cache[key] = t;
    }
    uint64_t missTicks = 0; int misses = 0; // para o log de desempenho
    bool ready(Sff& s, int k) override { return cache.count(((uint64_t)(uintptr_t)&s * 1000003ull) ^ (uint64_t)k) != 0; }
    void prewarm(Sff& s, int k) override { tex(s, k); }
    void blend(int trans) {
        // o alfa da tela fica sempre opaco: a mistura so pode mexer na cor
        glBlendEquationSeparate(trans == 2 ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD, GL_FUNC_ADD);
        if (trans == 3) glBlendFuncSeparate(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
        else glBlendFuncSeparate(GL_SRC_ALPHA, (trans == 1 || trans == 2) ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    }
    void sprite(Sff& s, int k, double x, double y, double sx, double sy, bool flipH, int trans, double alpha) override {
        if (trans >= 1000) { sprite(s, k, x, y, sx, sy, flipH, 3, 1.0 - (trans - 1000) / 256.0); sprite(s, k, x, y, sx, sy, flipH, 1, alpha); return; }
        Tex& t = tex(s, k); k &= 0xFFFFF; if (!t.ok || !t.id) return; const SprNode& sn = s.spr[k]; double w = t.w * sx, h = t.h * sy;
        int ax = sn.x - t.ox, ay = sn.y - t.oy; double left = flipH ? x - (t.w - ax) * sx : x - ax * sx, top = y - ay * sy;
        if (left > W || std::min(top, top + h) > H || left + w < 0 || std::max(top, top + h) < 0) return;
        blend(trans); glBindTexture(GL_TEXTURE_2D, t.id); 
        glUniform1f(uUseTex, 1.0f); glUniform4f(uColor, 1, 1, 1, (float)alpha);
        glUniform4f(uUvs, 0, 0, 1, 1); glUniform4f(uRect, (float)left, (float)top, (float)w, (float)h); glUniform1f(uFlip, flipH ? 1.0f : 0.0f);
        glUniform2f(uPivot, (float)x, (float)y); glUniform2f(uRotcs, (float)cos(rot), (float)sin(rot)); glUniform3f(uFxm, fxMul[0], fxMul[1], fxMul[2]); glUniform3f(uFxa, fxAdd[0], fxAdd[1], fxAdd[2]);
        bool clip = clipL > -1e8 || clipR < 1e8 || clipT > -1e8 || clipB < 1e8; if (clip) { int cl = (int)std::max(0.0, floor(clipL + 0.5)), cr = (int)std::min((double)W, floor(clipR + 0.5)), ct = (int)std::max(0.0, floor(clipT + 0.5)), cb = (int)std::min((double)H, floor(clipB + 0.5)); glEnable(GL_SCISSOR_TEST); glScissor(cl, H - cb, std::max(0, cr - cl), std::max(0, cb - ct)); }
        glDrawArrays(GL_TRIANGLES, 0, 6); if (clip) glDisable(GL_SCISSOR_TEST);
        glUniform2f(uRotcs, 1.0f, 0.0f); glUniform3f(uFxm, 1, 1, 1); glUniform3f(uFxa, 0, 0, 0);
    }
    void rect(double x, double y, double w, double h, float r, float g, float b, float a) override {
        blend(0); glUniform1f(uUseTex, 0.0f); glUniform4f(uColor, r, g, b, a);
        glUniform4f(uUvs, 0, 0, 1, 1); glUniform4f(uRect, (float)x, (float)y, (float)w, (float)h); glUniform1f(uFlip, 0.0f); glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    void flush() override {
        for (auto& kv : cache) if (kv.second.id) glDeleteTextures(1, &kv.second.id); cache.clear(); lru.clear(); used = 0;
        for (auto& kv : imgs) if (kv.second.id) glDeleteTextures(1, &kv.second.id); imgs.clear();
    }
    void image(int id, const uint32_t* px, int w, int h, double x, double y, double dw, double dh, float r, float g, float b, float a, double u0, double v0, double u1, double v1) override {
        auto it = imgs.find(id); if (it == imgs.end()) { Tex t; t.w = w; t.h = h; t.ok = true; glGenTextures(1, &t.id); glBindTexture(GL_TEXTURE_2D, t.id); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px); GLint f = id == 1 ? GL_LINEAR : GL_NEAREST; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, f); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, f);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); it = imgs.emplace(id, t).first; }
        blend(0); glBindTexture(GL_TEXTURE_2D, it->second.id);  glUniform1f(uUseTex, 1.0f); glUniform4f(uColor, r, g, b, a);
        glUniform4f(uUvs, (float)u0, (float)v0, (float)(u1 - u0), (float)(v1 - v0)); glUniform4f(uRect, (float)x, (float)y, (float)dw, (float)dh); glUniform1f(uFlip, 0.0f); glDrawArrays(GL_TRIANGLES, 0, 6);
    }
};
}

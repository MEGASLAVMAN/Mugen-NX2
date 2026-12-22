#pragma once
#include "game.hpp"
#include <list>
#include <unordered_map>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
namespace mgn {
struct GlesGfx : Gfx {
    int W = 1280, H = 720; GLuint prog = 0, vao = 0, vbo = 0; GLint uRect, uScreen, uAlpha, uFlip, uUvs;
    struct Tex { GLuint id = 0; int w = 0, h = 0; bool ok = false; size_t bytes = 0; std::list<uint64_t>::iterator it; };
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
        Tex t; std::vector<uint32_t> px; t.ok = s.decode(k, px, t.w, t.h);
        if (t.ok && (long)t.w * t.h > 0) {
            t.bytes = (size_t)t.w * t.h * 4; while (used + t.bytes > budget && !lru.empty()) { uint64_t old = lru.back(); lru.pop_back(); auto o = cache.find(old); if (o != cache.end()) { glDeleteTextures(1, &o->second.id); used -= o->second.bytes; cache.erase(o); } }
            glGenTextures(1, &t.id); glBindTexture(GL_TEXTURE_2D, t.id); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, t.w, t.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
            GLint f = s.smooth ? GL_LINEAR : GL_NEAREST; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, f); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, f);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            used += t.bytes;
        }
        lru.push_front(key); t.it = lru.begin(); return cache[key] = t;
    }
    void blend(int trans) {
        if (trans == 3) { glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA); }
        else if (trans == 1) { glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_SRC_ALPHA, GL_ONE); }
        else if (trans == 2) { glBlendEquation(GL_FUNC_REVERSE_SUBTRACT); glBlendFunc(GL_SRC_ALPHA, GL_ONE); }
        else { glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
    }
    void sprite(Sff& s, int k, double x, double y, double sx, double sy, bool flipH, int trans, double alpha) override {
        if (trans >= 1000) { sprite(s, k, x, y, sx, sy, flipH, 3, 1.0 - (trans - 1000) / 256.0); sprite(s, k, x, y, sx, sy, flipH, 1, alpha); return; }
        Tex& t = tex(s, k); k &= 0xFFFFF; if (!t.ok || !t.id) return; const SprNode& sn = s.spr[k]; double w = t.w * sx, h = t.h * sy;
        double left = flipH ? x - (t.w - sn.x) * sx : x - sn.x * sx, top = y - sn.y * sy;
        if (left > W || std::min(top, top + h) > H || left + w < 0 || std::max(top, top + h) < 0) return;
        blend(trans); glBindTexture(GL_TEXTURE_2D, t.id); glUniform1i(glGetUniformLocation(prog, "tex"), 0);
        glUniform1f(glGetUniformLocation(prog, "useTex"), 1.0f); glUniform4f(glGetUniformLocation(prog, "color"), 1, 1, 1, (float)alpha);
        glUniform4f(uUvs, 0, 0, 1, 1); glUniform4f(uRect, (float)left, (float)top, (float)w, (float)h); glUniform1f(uFlip, flipH ? 1.0f : 0.0f);
        glUniform2f(glGetUniformLocation(prog, "pivot"), (float)x, (float)y); glUniform2f(glGetUniformLocation(prog, "rotcs"), (float)cos(rot), (float)sin(rot)); glUniform3f(glGetUniformLocation(prog, "fxm"), fxMul[0], fxMul[1], fxMul[2]); glUniform3f(glGetUniformLocation(prog, "fxa"), fxAdd[0], fxAdd[1], fxAdd[2]);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glUniform2f(glGetUniformLocation(prog, "rotcs"), 1.0f, 0.0f); glUniform3f(glGetUniformLocation(prog, "fxm"), 1, 1, 1); glUniform3f(glGetUniformLocation(prog, "fxa"), 0, 0, 0);
    }
    void rect(double x, double y, double w, double h, float r, float g, float b, float a) override {
        blend(0); glUniform1f(glGetUniformLocation(prog, "useTex"), 0.0f); glUniform4f(glGetUniformLocation(prog, "color"), r, g, b, a);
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
        blend(0); glBindTexture(GL_TEXTURE_2D, it->second.id); glUniform1i(glGetUniformLocation(prog, "tex"), 0); glUniform1f(glGetUniformLocation(prog, "useTex"), 1.0f); glUniform4f(glGetUniformLocation(prog, "color"), r, g, b, a);
        glUniform4f(uUvs, (float)u0, (float)v0, (float)(u1 - u0), (float)(v1 - v0)); glUniform4f(uRect, (float)x, (float)y, (float)dw, (float)dh); glUniform1f(uFlip, 0.0f); glDrawArrays(GL_TRIANGLES, 0, 6);
    }
};
}

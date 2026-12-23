// Mugen-NX2 - motor MUGEN/Ikemen proprio para Switch 2 (C++ sobre EGL+GLES3)
#include <cmath>
#include <switch.h>
#include <EGL/egl.h>
#include "gfx_gles.hpp"
#include "ui.hpp"
using namespace mgn;

static EGLDisplay dpy; static EGLContext ctx; static EGLSurface surf;
static bool createWindow() {
    dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY); if (!eglInitialize(dpy, NULL, NULL)) return false; eglBindAPI(EGL_OPENGL_ES_API);
    const EGLint ca[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE};
    EGLConfig cfg; EGLint n; if (!eglChooseConfig(dpy, ca, &cfg, 1, &n) || !n) return false;
    surf = eglCreateWindowSurface(dpy, cfg, nwindowGetDefault(), NULL); if (surf == EGL_NO_SURFACE) return false;
    const EGLint cx[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE}; ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, cx); if (ctx == EGL_NO_CONTEXT) return false;
    eglMakeCurrent(dpy, surf, surf, ctx); eglSwapInterval(dpy, 1); return true;
}

static void readPad(PadState& pad, unsigned& down, unsigned& held, int& fight) {
    padUpdate(&pad); u64 d = padGetButtonsDown(&pad), h = padGetButtons(&pad);
    bool al = false, ar = false, au = false, ad = false;
    for (int i = 0; i < 2; i++) { HidAnalogStickState st = padGetStickPos(&pad, i); // os dois analogicos (L e R) valem como direcional
        if ((double)st.x * st.x + (double)st.y * st.y > 11000.0 * 11000.0) { double g = atan2((double)st.y, (double)st.x) * 180.0 / 3.14159265358979; // 8 direcoes iguais (45 graus cada)
            ar = ar || (g > -67.5 && g < 67.5); au = au || (g > 22.5 && g < 157.5); al = al || g > 112.5 || g < -112.5; ad = ad || (g > -157.5 && g < -22.5); } }
    bool l = (h & HidNpadButton_Left) || al, r = (h & HidNpadButton_Right) || ar, u = (h & HidNpadButton_Up) || au, dn = (h & HidNpadButton_Down) || ad;
    held = (l ? B_LEFT : 0) | (r ? B_RIGHT : 0) | (u ? B_UP : 0) | (dn ? B_DOWN : 0);
    static const PadState* who[2] = {nullptr, nullptr}; static unsigned prev[2] = {0, 0}; int n = (who[0] == &pad || !who[0]) ? 0 : 1; who[n] = &pad;
    down = held & ~prev[n]; prev[n] = held; // menus: o analogico tambem conta como um toque
    if (d & HidNpadButton_A) down |= B_OK; if (d & HidNpadButton_B) down |= B_BACK; if (d & HidNpadButton_Plus) down |= B_START; if (d & HidNpadButton_L) down |= B_L; if (d & HidNpadButton_R) down |= B_R;
    // luta no padrao MUGEN/Ikemen de controle: ataques nos botoes Y X (x y) e B A (a b); L = c, R = z; especiais ZR = x+y e ZL = a+b; Minus = start do MUGEN
    int m = held & (B_LEFT | B_RIGHT | B_UP | B_DOWN) ? 0 : 0; fight = 0;
    if (l) fight |= K_L; if (r) fight |= K_R; if (u) fight |= K_U; if (dn) fight |= K_D; (void)m;
    if (h & HidNpadButton_B) fight |= K_A; if (h & HidNpadButton_A) fight |= K_B; if (h & HidNpadButton_L) fight |= K_C;
    if (h & HidNpadButton_Y) fight |= K_X; if (h & HidNpadButton_X) fight |= K_Y; if (h & HidNpadButton_R) fight |= K_Z;
    if (h & HidNpadButton_ZR) fight |= P_ZR; // especial (ver padMap no ui.hpp)
    if (h & HidNpadButton_ZL) fight |= P_ZL; // especial 2
    if (h & HidNpadButton_Minus) fight |= K_S; // provocacao (s)
}

static Mixer g_mixer; static bool g_audioRun = true; static Thread g_athr; static bool g_audioOk = false;
static void audioThread(void*) {
    const int N = 960, NB = 4; alignas(0x1000) static int16_t bufs[NB][0x1000 / 2 * 2]; static AudioOutBuffer ab[NB];
    for (int i = 0; i < NB; i++) { memset(bufs[i], 0, sizeof(bufs[i])); ab[i].next = NULL; ab[i].buffer = bufs[i]; ab[i].buffer_size = 0x2000; ab[i].data_size = N * 4; ab[i].data_offset = 0; audoutAppendAudioOutBuffer(&ab[i]); }
    while (g_audioRun) {
        AudioOutBuffer* rel = NULL; u32 cnt = 0; if (R_FAILED(audoutWaitPlayFinish(&rel, &cnt, 100000000ULL)) || !rel) continue;
        // esvazia todos os buffers ja tocados; se sobrar algum para tras (apos um carregamento) o som passa a falhar
        for (int k = 0; rel && k < NB; k++) {
            g_mixer.mix((int16_t*)rel->buffer, N); rel->data_size = N * 4; audoutAppendAudioOutBuffer(rel);
            rel = NULL; cnt = 0; if (R_FAILED(audoutGetReleasedAudioOutBuffer(&rel, &cnt)) || !cnt) break;
        }
    }
}
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    FILE* lg = fopen("sdmc:/switch/Mugen-NX2/log.txt", "w"); if (lg) setvbuf(lg, NULL, _IOLBF, 0);
    padConfigureInput(2, HidNpadStyleSet_NpadStandard);
    PadState pad1, pad2; padInitialize(&pad1, HidNpadIdType_No1, HidNpadIdType_Handheld); padInitialize(&pad2, HidNpadIdType_No2);
    if (!createWindow()) { if (lg) fprintf(lg, "janela falhou\n"); return 1; }
    if (lg) fprintf(lg, "GL: %s | %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
    GlesGfx gfx; gfx.init(1280, 720, lg);
    if (R_SUCCEEDED(audoutInitialize()) && R_SUCCEEDED(audoutStartAudioOut())) { g_mixer.outRate = audoutGetSampleRate(); if (g_mixer.outRate < 8000) g_mixer.outRate = 48000; g_audioOk = R_SUCCEEDED(threadCreate(&g_athr, audioThread, NULL, NULL, 0x40000, 0x2B, -2)) && R_SUCCEEDED(threadStart(&g_athr)); }
    if (lg) fprintf(lg, "audio: %d (%d Hz)\n", (int)g_audioOk, g_mixer.outRate);
    static App app; app.mixer = g_audioOk ? &g_mixer : nullptr; // idioma inicial = o do console (options.cfg tem prioridade)
    if (R_SUCCEEDED(setInitialize())) { u64 code = 0; if (R_SUCCEEDED(setGetSystemLanguage(&code))) gOpts().lang = memcmp(&code, "pt", 2) != 0; setExit(); }
    app.init("sdmc:/switch/Mugen-NX2/", lg);
    // vibracao (ForceFeedback dos personagens): portatil/jogador 1 e jogador 2
    HidVibrationDeviceHandle vib[3][2]; bool vibOk[3];
    vibOk[0] = R_SUCCEEDED(hidInitializeVibrationDevices(vib[0], 2, HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld));
    vibOk[1] = R_SUCCEEDED(hidInitializeVibrationDevices(vib[1], 2, HidNpadIdType_No1, HidNpadStyleTag_NpadJoyDual));
    vibOk[2] = R_SUCCEEDED(hidInitializeVibrationDevices(vib[2], 2, HidNpadIdType_No2, HidNpadStyleTag_NpadJoyDual));
    int lastTick = -1; float lastAmp[3] = {0, 0, 0};
    auto rumble = [&](int d, float a) { if (!vibOk[d] || a == lastAmp[d]) return; lastAmp[d] = a; HidVibrationValue v[2]; for (int i = 0; i < 2; i++) { v[i].amp_low = a; v[i].freq_low = 160.0f; v[i].amp_high = a; v[i].freq_high = 320.0f; } hidSendVibrationValues(vib[d], v, 2); };
    u64 t0 = armGetSystemTick(); int frames = 0, slow = 0; u64 worst = 0, sumWork = 0;
    while (appletMainLoop() && !app.quit) {
        Input in; padUpdate(&pad2); in.pad2 = padIsNpadActive(&pad2, HidNpadIdType_No2) || (padGetStyleSet(&pad2) != 0);
        readPad(pad1, in.down[0], in.held[0], in.fight[0]);
        if (in.pad2) readPad(pad2, in.down[1], in.held[1], in.fight[1]);
        u64 w0 = armGetSystemTick();
        if (app.update(in)) gfx.flush();
        gfx.clear(0.0f, 0.0f, 0.0f); app.render(gfx);
        { u64 d = armGetSystemTick() - w0; sumWork += d; worst = std::max(worst, d); if (d > armGetSystemTickFreq() / 60) slow++; }
        eglSwapBuffers(dpy, surf);
        { float a0 = 0, a1 = 0; // so vibra enquanto a luta anda (pausa e menus desligam)
          if (app.game && app.game->w.tick != lastTick) { lastTick = app.game->w.tick; if (app.game->w.rumbleT[0] > 0) a0 = app.game->w.rumbleA[0]; if (app.game->w.rumbleT[1] > 0) a1 = app.game->w.rumbleA[1]; }
          rumble(0, a0); rumble(1, a0); rumble(2, a1); }
        if (++frames == 600) { u64 t1 = armGetSystemTick(); if (lg) { double hz = armGetSystemTickFreq(); fprintf(lg, "600 quadros em %.2fs | trabalho medio %.1fms pior %.1fms | lentos %d | decodificados %d em %.0fms\n", (t1 - t0) / hz, sumWork * 1000.0 / hz / 600, worst * 1000.0 / hz, slow, gfx.misses, gfx.missTicks * 1000.0 / hz); fflush(lg); gfx.misses = 0; gfx.missTicks = 0; } t0 = t1; frames = 0; slow = 0; worst = sumWork = 0; }
    }
    rumble(0, 0); rumble(1, 0); rumble(2, 0);
    g_audioRun = false; if (g_audioOk) { threadWaitForExit(&g_athr); threadClose(&g_athr); audoutStopAudioOut(); audoutExit(); }
    return 0;
}

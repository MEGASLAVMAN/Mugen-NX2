// Sons: leitura de .snd do MUGEN (WAV PCM) + mixer simples (independente de plataforma)
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.inc" // OGG Vorbis (nothings/stb, dominio publico / MIT)
#undef L // o stb_vorbis deixa estas macros soltas
#undef C
#undef R
namespace mgn {
struct Clip { std::vector<int16_t> pcm; int ch = 1, rate = 22050; size_t frames() const { return ch ? pcm.size() / ch : 0; } };
struct SndBank {
    struct Ent { uint32_t ofs = 0, len = 0; };
    std::string path; std::map<std::pair<int,int>, Ent> ents; std::map<std::pair<int,int>, std::shared_ptr<Clip>> cache;
    static uint32_t u32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
    bool open(const std::string& p) {
        path = p; ents.clear(); cache.clear(); FILE* f = fopen(p.c_str(), "rb"); if (!f) return false;
        uint8_t h[24]; if (fread(h, 1, 24, f) != 24 || memcmp(h, "ElecbyteSnd", 11) != 0) { fclose(f); return false; }
        uint32_t n = u32(h + 16), o = u32(h + 20);
        for (uint32_t i = 0; i < n && o; i++) {
            uint8_t s[16]; if (fseek(f, o, SEEK_SET) || fread(s, 1, 16, f) != 16) break;
            uint32_t nx = u32(s), ln = u32(s + 4), g = u32(s + 8), no = u32(s + 12);
            if (ln) ents[{(int)g, (int)no}] = {o + 16, ln};
            if (nx <= o) break; o = nx;
        }
        fclose(f); return true;
    }
    std::shared_ptr<Clip> get(int g, int n) {
        auto k = std::make_pair(g, n); auto c = cache.find(k); if (c != cache.end()) return c->second;
        auto e = ents.find(k); if (e == ents.end()) return nullptr;
        std::shared_ptr<Clip> clip; FILE* f = fopen(path.c_str(), "rb");
        if (f) { std::vector<uint8_t> d(e->second.len); fseek(f, e->second.ofs, SEEK_SET); if (fread(d.data(), 1, d.size(), f) == d.size()) clip = decode(d); fclose(f); }
        cache[k] = clip; return clip;
    }
    static std::shared_ptr<Clip> decode(const std::vector<uint8_t>& d) {
        if (d.size() < 44 || memcmp(d.data(), "RIFF", 4) != 0) return nullptr;
        size_t p = 12; int fmt = 0, ch = 1, rate = 22050, bits = 16; const uint8_t* data = nullptr; size_t dl = 0;
        while (p + 8 <= d.size()) {
            uint32_t sz = u32(&d[p + 4]); const uint8_t* b = &d[p + 8];
            if (!memcmp(&d[p], "fmt ", 4) && p + 8 + 16 <= d.size()) { fmt = b[0] | (b[1] << 8); ch = b[2] | (b[3] << 8); rate = u32(b + 4); bits = b[14] | (b[15] << 8); }
            else if (!memcmp(&d[p], "data", 4)) { data = b; dl = std::min<size_t>(sz, d.size() - p - 8); break; }
            p += 8 + sz + (sz & 1);
        }
        if (!data || fmt != 1 || (ch != 1 && ch != 2) || (bits != 8 && bits != 16) || rate < 1000) return nullptr;
        auto c = std::make_shared<Clip>(); c->ch = ch; c->rate = rate;
        if (bits == 16) { size_t n = dl / 2; c->pcm.resize(n); for (size_t i = 0; i < n; i++) c->pcm[i] = (int16_t)(data[2 * i] | (data[2 * i + 1] << 8)); }
        else { c->pcm.resize(dl); for (size_t i = 0; i < dl; i++) c->pcm[i] = (int16_t)((data[i] - 128) << 8); }
        return c;
    }
};
struct Mixer {
    struct Voice { std::shared_ptr<Clip> c; double pos = 0; float vol = 1; int chan = -1; };
    // musica de fundo (MP3 ou OGG em streaming, em loop)
    stb_vorbis* ogg = nullptr; // aberto sobre mdat quando a musica e OGG
    void closeOgg() { if (ogg) { stb_vorbis_close(ogg); ogg = nullptr; } }
    std::vector<uint8_t> mdat; size_t mpos = 0; mp3dec_t mdec; bool mon = false; int mrate = 44100; std::vector<int16_t> mq; size_t mqi = 0; double mfrac = 0; float mvol = 0.55f;
    bool mloop = true;
    void playMusic(const std::string& path, bool loop = true) {
        std::vector<uint8_t> d; FILE* f = fopen(path.c_str(), "rb"); if (!f) return; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
        if (n > 0) { d.resize(n); if (fread(d.data(), 1, n, f) != (size_t)n) d.clear(); } fclose(f); if (d.empty()) return;
        std::lock_guard<std::mutex> l(m); closeOgg(); mdat.swap(d); mpos = 0; mp3dec_init(&mdec); mq.clear(); mqi = 0; mfrac = 0; mon = true; mloop = loop;
        if (mdat.size() > 4 && !memcmp(mdat.data(), "OggS", 4)) { int err = 0; ogg = stb_vorbis_open_memory(mdat.data(), (int)mdat.size(), &err, nullptr); if (ogg) mrate = (int)stb_vorbis_get_info(ogg).sample_rate; else mon = false; }
    }
    void stopMusic() { std::lock_guard<std::mutex> l(m); closeOgg(); mon = false; mdat.clear(); mq.clear(); mqi = 0; }
    bool musicFill() { // decodifica mais um quadro para mq (estereo, taxa original)
        if (ogg) { short pcm[2048]; int s = stb_vorbis_get_samples_short_interleaved(ogg, 2, pcm, 2048);
            if (s <= 0 && mloop) { stb_vorbis_seek_start(ogg); s = stb_vorbis_get_samples_short_interleaved(ogg, 2, pcm, 2048); }
            if (s <= 0) return false; if (mqi > 65536) { mq.erase(mq.begin(), mq.begin() + mqi); mqi = 0; } mq.insert(mq.end(), pcm, pcm + s * 2); return true; }
        for (int tries = 0; tries < 8; tries++) {
            if (mpos >= mdat.size()) { if (!mloop) return false; mpos = 0; mp3dec_init(&mdec); }
            mp3dec_frame_info_t info; short pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
            int s = mp3dec_decode_frame(&mdec, mdat.data() + mpos, (int)(mdat.size() - mpos), pcm, &info);
            if (info.frame_bytes <= 0) { mpos = mdat.size(); continue; } mpos += info.frame_bytes;
            if (s <= 0) continue; mrate = info.hz; if (mqi > 65536) { mq.erase(mq.begin(), mq.begin() + mqi); mqi = 0; }
            for (int i = 0; i < s; i++) { int16_t l = pcm[i * info.channels], r = info.channels > 1 ? pcm[i * info.channels + 1] : l; mq.push_back(l); mq.push_back(r); }
            return true;
        }
        return false;
    }
    std::vector<Voice> v; std::mutex m; int outRate = 48000; float master = 0.7f; float lim = 1.0f;
    void play(const std::shared_ptr<Clip>& c, float vol = 1, int chan = -1) {
        if (!c || c->frames() < 2) return; std::lock_guard<std::mutex> l(m);
        if (chan >= 0) for (size_t i = 0; i < v.size();) { if (v[i].chan == chan) v.erase(v.begin() + i); else i++; } // mesmo canal: corta a voz anterior
        if (v.size() >= 32) v.erase(v.begin()); Voice x; x.c = c; x.vol = vol; x.chan = chan; v.push_back(x);
    }
    void stop(int chan) { std::lock_guard<std::mutex> l(m); for (size_t i = 0; i < v.size();) { bool hit = chan >= 0 ? v[i].chan == chan : (v[i].chan >= 0 && v[i].chan / 1000 == -chan - 1); if (hit) v.erase(v.begin() + i); else i++; } }
    std::vector<Voice> held;
    void pauseSfx() { std::lock_guard<std::mutex> l(m); for (auto& x : v) held.push_back(x); v.clear(); }
    void resumeSfx() { std::lock_guard<std::mutex> l(m); for (auto& x : held) v.push_back(x); held.clear(); }
    void stopSfx() { std::lock_guard<std::mutex> l(m); held.clear(); v.clear(); } // para vozes/efeitos, mantem a musica
    void stopAll() { std::lock_guard<std::mutex> l(m); held.clear(); v.clear(); closeOgg(); mon = false; mdat.clear(); mq.clear(); mqi = 0; }
    // gera n quadros estereo intercalados (int16)
    void mix(int16_t* out, int n) {
        std::vector<int> acc(n * 2, 0); std::lock_guard<std::mutex> l(m);
        for (auto& x : v) {
            const Clip& c = *x.c; double step = (double)c.rate / outRate; size_t F = c.frames(); int gain = (int)(x.vol * master * 256);
            for (int i = 0; i < n; i++) {
                size_t i0 = (size_t)x.pos; if (i0 + 1 >= F) { x.pos = F; break; } float fr = (float)(x.pos - i0);
                int l0, r0, l1, r1;
                if (c.ch == 1) { l0 = r0 = c.pcm[i0]; l1 = r1 = c.pcm[i0 + 1]; } else { l0 = c.pcm[2 * i0]; r0 = c.pcm[2 * i0 + 1]; l1 = c.pcm[2 * i0 + 2]; r1 = c.pcm[2 * i0 + 3]; }
                acc[2 * i] += (int)((l0 + (l1 - l0) * fr) * gain) >> 8; acc[2 * i + 1] += (int)((r0 + (r1 - r0) * fr) * gain) >> 8; x.pos += step;
            }
        }
        if (mon && !mdat.empty()) { double step = (double)mrate / outRate; int g = (int)(mvol * master * 256);
            for (int i = 0; i < n; i++) {
                while ((mq.size() - mqi) / 2 < 3) if (!musicFill()) break; if ((mq.size() - mqi) / 2 < 3) break;
                step = (double)mrate / outRate; const int16_t* q = &mq[mqi]; float fr = (float)mfrac;
                acc[2 * i] += (int)((q[0] + (q[2] - q[0]) * fr) * g) >> 8; acc[2 * i + 1] += (int)((q[1] + (q[3] - q[1]) * fr) * g) >> 8;
                mfrac += step; while (mfrac >= 1) { mfrac -= 1; mqi += 2; if ((mq.size() - mqi) / 2 < 3) { if (!musicFill()) break; } } } }
        for (size_t i = v.size(); i-- > 0;) if (v[i].pos + 1 >= v[i].c->frames()) v.erase(v.begin() + i);
        // limitador: varios sons juntos passavam do maximo e o corte seco virava chiado
        int peak = 0; for (int i = 0; i < n * 2; i++) peak = std::max(peak, std::abs(acc[i]));
        float want = peak > 32000 ? 32000.0f / peak : 1.0f, from = lim;
        lim = want < lim ? want : std::min(want, lim + 0.02f); // baixa na hora, volta aos poucos
        for (int i = 0; i < n * 2; i++) { int k = i / 2; float g = k < 64 ? from + (lim - from) * k / 64.0f : lim;
            out[i] = (int16_t)std::max(-32768, std::min(32767, (int)(acc[i] * g))); }
    }
};
}

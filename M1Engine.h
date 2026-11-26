// M-1010 - sound engine: AI-style oscillators (multisound) -> VDF -> VDA, MGs, EGs, combis, effects, sequencer
#pragma once
#include "M1Types.h"
#include "M1Waves.h"
#include "M1Effects.h"
#include <atomic>
#include <functional>

namespace m1
{
inline double egTime (int v) { const double x = clampv (v, 0, 99) / 99.0; return 0.001 + 15.0 * x * x * x; }
inline double mgHz (int v)   { const double x = clampv (v, 0, 99) / 99.0; return 0.03 * std::pow (600.0, x); }   // 0.03..18 Hz
inline double cutoffHz (double c) { return 20.0 * std::pow (2.0, clampv (c, -40.0, 140.0) / 99.0 * 10.0); }

// ------------------------------------------------------------------ envelope
struct Env
{
    // generic multi-segment: start -> (AT) a -> (DT) bp -> (ST) sl -> sustain -> (RT) rl
    double start = 0, aL = 1, bpL = 1, slL = 1, rlL = 0;
    double at = 0.001, dt = 0.1, st = 0.1, rt = 0.1;
    int stage = 0; double level = 0, from = 0, t = 0;
    bool done() const { return stage >= 5; }
    void trigger() { stage = 0; level = start; from = start; t = 0; }
    void release() { if (stage < 4) { stage = 4; from = level; t = 0; } }
    double next (double dtSec)
    {
        auto seg = [&] (double to, double dur, int nextStage)
        {
            t += dtSec;
            if (t >= dur) { level = to; from = to; t = 0; stage = nextStage; }
            else level = from + (to - from) * (t / dur);
        };
        switch (stage)
        {
            case 0: seg (aL, at, 1); break;
            case 1: seg (bpL, dt, 2); break;
            case 2: seg (slL, st, 3); break;
            case 3: level = slL; break;
            case 4: seg (rlL, rt, 5); break;
            default: level = rlL; break;
        }
        return level;
    }
};

struct Lfo
{
    double ph = 0; double delayLeft = 0, fade = 1;
    float next (int wave, double hz, double dt)
    {
        if (delayLeft > 0) { delayLeft -= dt; fade = 0; }
        else fade = std::min (1.0, fade + dt * 2.0);
        ph += hz * dt; ph -= std::floor (ph);
        float v;
        switch (wave)
        {
            case 1:  v = (float) (2 * ph - 1); break;
            case 2:  v = (float) (1 - 2 * ph); break;
            case 3:  v = ph < 0.5 ? 1.0f : -1.0f; break;
            default: v = (float) (ph < 0.5 ? 4 * ph - 1 : 3 - 4 * ph); break;
        }
        return v * (float) fade;
    }
};

struct Svf   // 12 dB low-pass, non-resonant (the M1 VDF has no resonance)
{
    float z1 = 0, z2 = 0;
    float g = 0.5f, a1 = 0, k = 1.4142f;
    void setF (double f, double sr) { f = clampv (f, 10.0, sr * 0.45); g = (float) std::tan (kPi * f / sr); a1 = 1.0f / (1.0f + g * (g + k)); }
    float lp (float x) { float v1 = a1 * (z1 + g * (x - z2)), v2 = z2 + g * v1; z1 = 2 * v1 - z1; z2 = 2 * v2 - z2; return v2; }
    float bp (float x) { float v1 = a1 * (z1 + g * (x - z2)), v2 = z2 + g * v1; z1 = 2 * v1 - z1; z2 = 2 * v2 - z2; return v1; }
};

struct ChannelState { float bend = 0, mod = 0, modNeg = 0, after = 0; bool sustain = false; };

// ------------------------------------------------------------------ voice (one oscillator slot)
struct Voice
{
    bool active = false, released = false, held = false;
    int ch = 0, note = 60, key = 60, part = -1, oscIdx = 0, vel = 100; uint64_t age = 0;
    const Program* prog = nullptr;
    float partLevel = 1, partPan = 0; double partTune = 0;   // semitones
    // drum
    bool drum = false; int drumSound = 0; double drumPos = 0, drumRate = 1; float drumGain = 1, drumPan = 0, drumDecayMul = 1; double drumT = 0;
    // oscillator
    double phase = 0, phase2 = 0, modPh = 0, t = 0;
    Env pitchEG, fEG, aEG; Lfo vib, flfo;
    Svf filt, nz; uint32_t rng = 1;
    float lastL = 0, lastR = 0;
    float killFade = 0; bool killing = false;
};

// ------------------------------------------------------------------ sequencer
struct SeqEvent { int tick; uint8_t st, d1, d2; };
struct SeqTrack { std::vector<SeqEvent> ev; int ch = 0; int mute = 0; };
struct Sequencer
{
    static constexpr int ppq = 96;
    SeqTrack tracks[8];
    int tempo = 120, bars = 4, quant = 2, recTrack = 0, hostSync = 1; // quant: 0 off,1 1/8,2 1/16,3 1/32
    bool playing = false, recording = false; double pos = 0;   // ticks
    int lengthTicks() const { return std::max (1, bars) * 4 * ppq; }
    Sequencer() { for (int i = 0; i < 8; ++i) tracks[i].ch = i + 1; }
    void clearTrack (int t) { tracks[clampv (t, 0, 7)].ev.clear(); }
    int lastOn[128] {};
    void record (uint8_t st, uint8_t d1, uint8_t d2)
    {
        auto& tr = tracks[clampv (recTrack, 0, 7)];
        int tk = (int) pos;
        const bool isOn = (st & 0xF0) == 0x90 && d2 > 0;
        const bool isOff = (st & 0xF0) == 0x80 || ((st & 0xF0) == 0x90 && d2 == 0);
        if (isOn && quant > 0) { int q = ppq / (quant == 1 ? 2 : quant == 2 ? 4 : 8); tk = ((tk + q / 2) / q) * q; }
        tk %= lengthTicks();
        if (isOn) lastOn[d1 & 127] = tk;
        if (isOff)
        {
            st = 0x80; d2 = 0;
            const int on = lastOn[d1 & 127];
            const int L = lengthTicks(), dist = ((tk - on) % L + L) % L;
            if (dist < 6 || dist > L - 48) tk = (on + 6) % L;   // keep note-off after its quantised note-on
        }
        tr.ev.push_back ({ tk, (uint8_t) (st & 0xF0), d1, d2 });
        std::stable_sort (tr.ev.begin(), tr.ev.end(), [] (const SeqEvent& a, const SeqEvent& b) { return a.tick < b.tick; });
    }
    // collect events in [from, to) ticks (handles loop wrap); fn(tickOffsetFromStart, ch(1..16), st, d1, d2)
    template <typename F> void collect (double from, double to, F&& fn) const
    {
        const int L = lengthTicks();
        auto scan = [&] (double a, double b, double base)
        {
            for (int t = 0; t < 8; ++t)
            {
                if (tracks[t].mute) continue;
                for (auto& e : tracks[t].ev)
                    if (e.tick >= a && e.tick < b) fn (base + (e.tick - a), tracks[t].ch, e.st, e.d1, e.d2);
            }
        };
        if (to <= L) scan (from, to, 0.0);
        else { scan (from, L, 0.0); scan (0, to - L, L - from); }
    }
};

// ------------------------------------------------------------------ engine
class Engine
{
public:
    enum Mode { PROG = 0, COMBI = 1 };
    Program progs[2][kNumPrograms];     // [0] internal, [1] card
    Combi combis[2][kNumCombis];
    Global global;
    Sequencer seq;
    std::atomic<int> mode { PROG };
    std::atomic<int> curProg { 0 }, curCombi { 0 }, progBank { 0 }, combiBank { 0 };
    float masterVol = 0.8f;

    Engine()
    {
        WaveBank::get();
        for (int i = 0; i < kNumKits; ++i) global.kits[i] = defaultKit (i);
    }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        fx.prepare (sr);
        allNotesOff (true);
    }

    Program& currentProgram() { return progs[progBank.load()][clampv (curProg.load(), 0, kNumPrograms - 1)]; }
    Combi&   currentCombi()   { return combis[combiBank.load()][clampv (curCombi.load(), 0, kNumCombis - 1)]; }
    const Program& programRef (int idx) const { return progs[idx >= 100 ? 1 : 0][clampv (idx % 100, 0, 99)]; }

    void setMode (int m) { if (m != mode.load()) { allNotesOff (false); mode = m; fx.reset(); } }
    void selectProgram (int bank, int i) { allNotesOff (false); progBank = clampv (bank, 0, 1); curProg = clampv (i, 0, 99); fx.reset(); }
    void selectCombi (int bank, int i)   { allNotesOff (false); combiBank = clampv (bank, 0, 1); curCombi = clampv (i, 0, 99); fx.reset(); }

    int maxOsc() const { return global.polyMode == 2 ? 64 : global.polyMode == 1 ? 32 : 16; }

    // --------------------------------------------------------------- MIDI
    void handleMidi (const uint8_t* d, int len)
    {
        if (len < 1) return;
        const int st = d[0] & 0xF0, ch = d[0] & 0x0F;
        const int d1 = len > 1 ? d[1] : 0, d2 = len > 2 ? d[2] : 0;
        switch (st)
        {
            case 0x90: if (d2 > 0) noteOn (ch, d1, d2); else noteOff (ch, d1); break;
            case 0x80: noteOff (ch, d1); break;
            case 0xE0: chs[ch].bend = (float) (((d2 << 7) | d1) - 8192) / 8192.0f; break;
            case 0xD0: chs[ch].after = d1 / 127.0f; break;
            case 0xA0: chs[ch].after = std::max (chs[ch].after, d2 / 127.0f); break;
            case 0xB0:
                if (d1 == 1) chs[ch].mod = d2 / 127.0f;
                else if (d1 == 2) chs[ch].modNeg = d2 / 127.0f;
                else if (d1 == 64) { chs[ch].sustain = d2 >= 64; if (! chs[ch].sustain) releaseSustained (ch); }
                else if (d1 == 120 || d1 == 123) allNotesOff (d1 == 120);
                break;
            case 0xC0: if (mode == PROG) selectProgram (progBank, d1 % 100); else selectCombi (combiBank, d1 % 100); break;
            default: break;
        }
    }

    void noteOn (int ch, int note, int vel)
    {
        if (mode == PROG)
        {
            if (! global.omni && ch != global.midiCh) return;
            startProgramNote (currentProgram(), ch, note, vel, -1, 1.0f, 0.0f, 0.0);
        }
        else
        {
            const Combi& c = currentCombi();
            for (int t = 0; t < kNumTimbres; ++t)
            {
                const Timbre& tb = c.t[t];
                if (! tb.on) continue;
                const int tch = tb.midiCh == 0 ? global.midiCh : tb.midiCh - 1;
                if (ch != tch && ! (global.omni && tb.midiCh == 0)) continue;
                if (note < tb.keyLo || note > tb.keyHi || vel < tb.velLo || vel > tb.velHi) continue;
                startProgramNote (programRef (tb.prog), ch, note, vel, t, tb.level / 99.0f, tb.pan / 50.0f, tb.transpose + tb.detune / 100.0);
            }
        }
    }

    void noteOff (int ch, int note)
    {
        for (auto& v : voices)
            if (v.active && ! v.released && v.ch == ch && v.key == note)
            {
                if (chs[ch].sustain) { v.held = true; continue; }
                releaseVoice (v);
            }
    }

    void allNotesOff (bool hard)
    {
        for (auto& v : voices) { if (hard) v.active = false; else if (v.active) { v.killing = true; v.killFade = 1.0f; } }
        for (auto& c : chs) c = ChannelState();
    }

    int activeVoices() const { int n = 0; for (auto& v : voices) n += v.active ? 1 : 0; return n; }

    // --------------------------------------------------------------- render
    void render (float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i) { outL[i] = 0; outR[i] = 0; }
        if (sr <= 0) return;
        const int blk = 16;
        for (int s0 = 0; s0 < n; s0 += blk)
        {
            const int m = std::min (blk, n - s0);
            for (auto& v : voices) if (v.active) renderVoice (v, outL + s0, outR + s0, m);
        }
        // effects (program or combi)
        const FxParams& fp = (mode == PROG) ? currentProgram().fx : currentCombi().fx;
        fx.set (fp);
        for (int i = 0; i < n; ++i)
        {
            float l = outL[i], r = outR[i];
            fx.process (l, r);
            l *= masterVol; r *= masterVol;
            // gentle safety limiter
            outL[i] = std::tanh (l * 0.9f) / 0.9f; outR[i] = std::tanh (r * 0.9f) / 0.9f;
            if (! std::isfinite (outL[i])) outL[i] = 0;
            if (! std::isfinite (outR[i])) outR[i] = 0;
        }
    }

private:
    double sr = 0;
    Voice voices[64];
    ChannelState chs[16];
    FxChain fx;
    uint64_t ageCounter = 0;

    void releaseSustained (int ch) { for (auto& v : voices) if (v.active && v.held && v.ch == ch) { v.held = false; releaseVoice (v); } }
    void releaseVoice (Voice& v)
    {
        if (v.drum) return;   // drums are one-shot
        v.released = true; v.aEG.release(); v.fEG.release(); v.pitchEG.release();
    }

    Voice* allocVoice()
    {
        const int lim = maxOsc();
        Voice* best = nullptr;
        for (int i = 0; i < lim; ++i) if (! voices[i].active) return &voices[i];
        // steal: prefer released, then oldest
        for (int i = 0; i < lim; ++i) { auto& v = voices[i]; if (v.released && (! best || v.age < best->age)) best = &v; }
        if (! best) for (int i = 0; i < lim; ++i) { auto& v = voices[i]; if (! best || v.age < best->age) best = &v; }
        return best;
    }

    static void setupFiltEG (Env& e, const FiltEG& g)
    {
        e.start = g.il / 99.0; e.aL = g.al / 99.0; e.bpL = g.bp / 99.0; e.slL = g.sl / 99.0; e.rlL = g.rl / 99.0;
        e.at = egTime (g.at); e.dt = egTime (g.dt); e.st = egTime (g.st); e.rt = egTime (g.rt);
    }
    static void setupAmpEG (Env& e, const AmpEG& g, double kbdScale)
    {
        e.start = 0; e.aL = 1.0; e.bpL = g.bp / 99.0; e.slL = g.sl / 99.0; e.rlL = 0;
        e.at = egTime (g.at) * kbdScale; e.dt = egTime (g.dt) * kbdScale; e.st = egTime (g.st) * kbdScale; e.rt = egTime (g.rt);
    }

    void startProgramNote (const Program& p, int ch, int note, int vel, int part, float lvl, float pan, double tune)
    {
        const int key = note;
        const int playNote = note + global.transpose;
        if (p.oscMode == 2)   // DRUMS
        {
            const DrumKit& kit = global.kits[clampv (p.osc[0].ms, 0, kNumKits - 1)];
            for (auto& di : kit.inst)
            {
                if (di.sound < 0 || di.key != note) continue;
                // retrigger same drum sound on same channel: choke previous (hi-hat behaviour included)
                for (auto& v : voices)
                    if (v.active && v.drum && v.ch == ch && (v.drumSound == di.sound || (isHat (di.sound) && isHat (v.drumSound)))) { v.killing = true; v.killFade = 1.0f; }
                Voice* v = allocVoice(); if (! v) return;
                initVoice (*v, p, 0, ch, key, playNote, vel, part, lvl, pan, tune);
                v->drum = true; v->drumSound = di.sound; v->drumPos = 0;
                v->drumRate = WaveBank::drumRate / sr * std::pow (2.0, di.tune / 12.0 + tune / 12.0 + global.masterTune / 1200.0);
                v->drumGain = di.level / 99.0f; v->drumPan = di.pan / 50.0f;
                v->drumDecayMul = (float) (0.15 + 0.85 * di.decay / 99.0); v->drumT = 0;
            }
            return;
        }
        const int nOsc = p.oscMode == 1 ? 2 : 1;
        for (int o = 0; o < nOsc; ++o)
        {
            Voice* v = allocVoice(); if (! v) return;
            initVoice (*v, p, o, ch, key, playNote, vel, part, lvl, pan, tune);
        }
    }
    static bool isHat (int s) { return s >= 9 && s <= 11; }

    void initVoice (Voice& v, const Program& p, int o, int ch, int key, int note, int vel, int part, float lvl, float pan, double tune)
    {
        v = Voice();
        v.active = true; v.prog = &p; v.oscIdx = o; v.ch = ch; v.key = key; v.note = note; v.vel = vel; v.part = part;
        v.partLevel = lvl; v.partPan = pan; v.partTune = tune; v.age = ++ageCounter;
        v.rng = (uint32_t) (1234567 + ageCounter * 7919);
        const OscParams& op = p.osc[o];
        v.pitchEG.start = p.pSL / 99.0; v.pitchEG.aL = 0; v.pitchEG.bpL = 0; v.pitchEG.slL = 0; v.pitchEG.rlL = p.pRL / 99.0;
        v.pitchEG.at = egTime (p.pAT); v.pitchEG.dt = 0.001; v.pitchEG.st = 0.001; v.pitchEG.rt = egTime (p.pRT);
        setupFiltEG (v.fEG, op.fEG);
        const double kbdScale = std::pow (2.0, -(op.vdaKbd / 99.0) * (note - 60) / 24.0 * 0.0);   // level tracking handled below
        setupAmpEG (v.aEG, op.aEG, kbdScale);
        v.pitchEG.trigger(); v.fEG.trigger(); v.aEG.trigger();
        v.vib.delayLeft = egTime (p.vDelay) * 0.4; v.vib.fade = 0; v.flfo.delayLeft = egTime (p.fDelay) * 0.4;
        if (! p.vSync) v.vib.ph = (ageCounter * 0.137) - std::floor (ageCounter * 0.137);
        v.phase = 0; v.phase2 = 0.37; v.modPh = 0;
    }

    float rnd (Voice& v) { v.rng = v.rng * 1664525u + 1013904223u; return (float) ((int32_t) v.rng) / 2147483648.0f; }

    void renderVoice (Voice& v, float* L, float* R, int n)
    {
        const Program& p = *v.prog;
        const OscParams& op = p.osc[v.oscIdx];
        const ChannelState& cs = chs[v.ch];
        const double dt = n / sr;
        const float velN = v.vel / 127.0f;

        // ---- control rate
        const double pe = v.pitchEG.next (dt);
        const double aEnv = v.aEG.next (dt);
        const double fEnv = v.fEG.next (dt);
        const float vibL = v.vib.next (p.vWave, mgHz (p.vFreq), dt);
        const float fL = v.flfo.next (p.fWave, mgHz (p.fFreq), dt);

        if (! v.drum && v.aEG.done()) { v.active = false; return; }

        const double vibDepth = (p.vInt / 99.0) * 0.5 + cs.mod * (p.jsVib / 99.0) * 1.0 + cs.after * (p.atVib / 99.0) * 1.0;  // semitones
        double semis = (v.note - 60) + 12.0 * op.octave + v.partTune + global.masterTune / 100.0
                     + pe * (op.pegInt / 99.0) * 12.0 + vibL * vibDepth + cs.bend * p.bendRange + cs.after * p.atPitch;
        if (v.oscIdx == 1) semis += p.interval + p.detune / 100.0;
        const double freq = 261.6256 * std::pow (2.0, semis / 12.0);

        double cut = op.cutoff + (op.vdfKbd / 99.0) * (v.note - 60) * 99.0 / 120.0 * 1.0
                   + fEnv * (op.vdfEgInt / 99.0) * 99.0
                   + (op.vdfVel / 99.0) * (velN - 0.6) * 60.0
                   + fL * (p.fInt / 99.0) * 30.0
                   - cs.modNeg * (p.jsVdf / 99.0) * 60.0
                   + cs.after * (p.atVdf / 99.0) * 40.0;
        v.filt.setF (cutoffHz (cut), sr);

        float amp = (float) (aEnv * aEnv);
        const float velAmp = 1.0f - (op.vdaVel / 99.0f) * (1.0f - velN * velN);
        float kbdAmp = (float) std::pow (2.0, (op.vdaKbd / 99.0) * (v.note - 60) / 24.0);
        float gain = amp * velAmp * kbdAmp * (op.level / 99.0f) * v.partLevel * (1.0f + cs.after * (p.atVda / 99.0f) * 0.5f) * 0.32f;
        float pan = clampv (op.pan / 50.0f + v.partPan, -1.0f, 1.0f);
        if (v.drum) pan = clampv (pan + v.drumPan, -1.0f, 1.0f);
        const float gl = std::cos ((pan + 1) * 0.25f * (float) kPi), gr = std::sin ((pan + 1) * 0.25f * (float) kPi);

        if (v.drum) { renderDrum (v, L, R, n, gain * v.drumGain * 2.2f, gl, gr); return; }

        const auto& rec = msTable()[(size_t) clampv (op.ms, 0, numMultisounds() - 1)];
        const WaveSet& ws = WaveBank::get().ms (op.ms);
        const int maxH = (int) (0.45 * sr / std::max (1.0, freq));
        int lvl = 0; while (lvl < kMipLevels - 1 && mipHarm (lvl) > maxH) ++lvl;
        const float* ta = ws.a[lvl].data(); const float* tb = ws.b[lvl].data();
        const double inc = freq / sr;
        const double inc2 = inc * std::pow (2.0, rec.ens / 1200.0);
        const float morph = rec.morph > 0 ? (float) std::exp (-v.t / rec.morph) : 1.0f;
        const float oneShotEnv = rec.oneShot > 0 ? (float) std::exp (-v.t / (rec.oneShot * std::pow (2.0, -(v.note - 60) / 36.0))) : 1.0f;
        const float trEnv = rec.tr != TR_NONE ? (float) (rec.trDec > 0 ? std::exp (-v.t / rec.trDec) : 0.0) : 0.0f;
        const float trAtk = (rec.tr == TR_BOW || rec.tr == TR_BREATH || rec.tr == TR_CHIFF) ? (float) std::min (1.0, v.t / 0.01) : 1.0f;
        v.nz.setF (std::min (sr * 0.4, std::max (200.0, freq * (rec.trTone > 0 ? rec.trTone : 2.0))), sr);
        // FM params
        const double fmIndex = rec.kind == 1 ? (rec.fmI1 + (rec.fmI0 - rec.fmI1) * std::exp (-v.t / std::max (0.001f, rec.fmTau))) * (0.5 + 0.7 * velN) : 0.0;
        const auto& sn = sineTable();
        float g0 = v.lastL, g1 = gain * oneShotEnv * rec.gain;   // ramp gain over block for smoothness
        float killStep = v.killing ? 1.0f / std::max (1, (int) (0.004 * sr)) : 0.0f;

        for (int i = 0; i < n; ++i)
        {
            float s = 0;
            if (rec.kind == 0)
            {
                float a = tableRead (ta, v.phase), b = tableRead (tb, v.phase);
                s = b + (a - b) * morph;
                if (rec.ens > 0) { float a2 = tableRead (ta, v.phase2), b2 = tableRead (tb, v.phase2); s = 0.6f * (s + b2 + (a2 - b2) * morph); v.phase2 += inc2; if (v.phase2 >= 1) v.phase2 -= 1; }
            }
            else if (rec.kind == 1)
            {
                double mph = v.modPh; double m = sn[(size_t) ((int) (mph * kTblSize) & kTblMask)];
                double ph = v.phase + fmIndex * m / (2 * kPi);
                ph -= std::floor (ph);
                s = tableRead (sn.data(), ph);
                v.modPh += inc * rec.fmRatio; if (v.modPh >= 1) v.modPh -= std::floor (v.modPh);
            }
            v.phase += inc; if (v.phase >= 1) v.phase -= 1;
            if (rec.tr != TR_NONE || rec.breath > 0)
            {
                float nzv = rnd (v);
                float bpv = v.nz.bp (nzv);
                s += (rec.trLvl * trEnv * trAtk + rec.breath) * bpv * 2.0f;
            }
            const float gg = g0 + (g1 - g0) * (float) (i + 1) / (float) n;
            float y = v.filt.lp (s) * gg;
            if (v.killing) { v.killFade -= killStep; if (v.killFade <= 0) { v.active = false; v.killFade = 0; } y *= v.killFade; }
            L[i] += y * gl; R[i] += y * gr;
        }
        v.lastL = g1;
        v.t += dt;
        if (rec.oneShot > 0 && oneShotEnv < 0.0005f) v.active = false;
        if (rec.kind == 2 && rec.breath <= 0 && trEnv < 0.0005f && v.t > 0.05) v.active = false;
    }

    void renderDrum (Voice& v, float* L, float* R, int n, float gain, float gl, float gr)
    {
        const auto& buf = WaveBank::get().drum (v.drumSound);
        const double dur = buf.size() / WaveBank::drumRate;
        float killStep = v.killing ? 1.0f / std::max (1, (int) (0.003 * sr)) : 0.0f;
        for (int i = 0; i < n; ++i)
        {
            int idx = (int) v.drumPos; if (idx + 1 >= (int) buf.size()) { v.active = false; return; }
            float fr = (float) (v.drumPos - idx);
            float s = buf[(size_t) idx] + fr * (buf[(size_t) idx + 1] - buf[(size_t) idx]);
            double tt = v.drumPos / WaveBank::drumRate;
            if (v.drumDecayMul < 0.999f) s *= (float) std::exp (-tt / (dur * v.drumDecayMul * 0.4));
            float y = v.filt.lp (s) * gain;
            if (v.killing) { v.killFade -= killStep; if (v.killFade <= 0) { v.active = false; return; } y *= v.killFade; }
            L[i] += y * gl; R[i] += y * gr;
            v.drumPos += v.drumRate;
        }
    }
};
} // namespace m1

// M-1010 - dual multi-effect processor (M1-style types, serial or parallel)
#pragma once
#include "M1Types.h"
#include <cmath>
#include <vector>

namespace m1
{
class DelayLine
{
public:
    void init (int maxSamples) { buf.assign ((size_t) std::max (4, maxSamples), 0.0f); w = 0; }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }
    float tap (float d) const   // d in samples (>=1), fractional
    {
        const int n = (int) buf.size();
        d = clampv (d, 1.0f, (float) (n - 2));
        float rp = (float) w - d; while (rp < 0) rp += (float) n;
        int i0 = (int) rp; float fr = rp - (float) i0; int i1 = i0 + 1; if (i1 >= n) i1 -= n;
        return buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
    }
private:
    std::vector<float> buf; int w = 0;
};

struct OnePole { float z = 0; float lp (float x, float a) { z += a * (x - z); return z; } };

class Effect
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const int maxD = (int) (sr * 1.6);
        dl.init (maxD); dr.init (maxD); pre.init ((int) (sr * 0.25));
        for (auto& f : fdn) f.init ((int) (sr * 0.25));
        mod1.init ((int) (sr * 0.06)); mod2.init ((int) (sr * 0.06)); mod3.init ((int) (sr * 0.06));
        reset();
    }
    void reset()
    {
        dl.clear(); dr.clear(); pre.clear();
        for (auto& f : fdn) f.clear();
        mod1.clear(); mod2.clear(); mod3.clear();
        for (auto& d : damp) d.z = 0;
        for (auto& a : ap) a = 0;
        fbL = fbR = 0; lfo = 0; rotSpeed = 0; cDecay = cSize = -1;
        lp1.z = lp2.z = hp1.z = hp2.z = 0;
    }
    void set (int t, const int* p, int bal)
    {
        if (t != type) { type = t; reset(); }
        for (int i = 0; i < 3; ++i) prm[i] = clampv (p[i], 0, 99) / 99.0f;
        mix = clampv (bal, 0, 99) / 99.0f;
    }
    int getType() const { return type; }

    void process (float& l, float& r)
    {
        if (type <= 0 || sr <= 0) return;
        float wl = l, wr = r;
        run (wl, wr);
        if (type >= 24 && type <= 27) { l = l * (1 - mix) + wl * mix; r = r * (1 - mix) + wr * mix; return; } // insert-like
        l = l * (1 - mix) + wl * mix; r = r * (1 - mix) + wr * mix;
    }

private:
    double sr = 0; int type = 0; float prm[3] { 0.5f, 0.5f, 0.5f }; float mix = 0.25f;
    DelayLine dl, dr, pre, mod1, mod2, mod3, fdn[8];
    OnePole damp[8], lp1, lp2, hp1, hp2;
    float ap[12] {}; float cG[8] {}; float cDecay = -1, cSize = -1; float fbL = 0, fbR = 0; double lfo = 0; float rotSpeed = 0;

    float ms (float m) const { return (float) (m * 0.001 * sr); }

    void reverb (float& l, float& r, float decaySec, float dampAmt, float preMs, float size, float erMix)
    {
        static const float base[8] { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };
        float in = 0.5f * (l + r);
        pre.push (in);
        float x = pre.tap (std::max (1.0f, ms (preMs)));
        float o[8];
        for (int i = 0; i < 8; ++i) o[i] = fdn[i].tap (ms (base[i] * size));
        // Hadamard-ish mixing (fast 8-point)
        float h[8];
        for (int i = 0; i < 8; ++i) h[i] = o[i];
        for (int s = 1; s < 8; s <<= 1)
            for (int i = 0; i < 8; i += 2 * s)
                for (int j = i; j < i + s; ++j) { float a = h[j], b = h[j + s]; h[j] = a + b; h[j + s] = a - b; }
        const float norm = 0.35355339f;
        if (decaySec != cDecay || size != cSize)
        {
            cDecay = decaySec; cSize = size;
            for (int i = 0; i < 8; ++i) cG[i] = (float) std::pow (10.0, -3.0 * (base[i] * size * 0.001) / std::max (0.1f, decaySec));
        }
        for (int i = 0; i < 8; ++i)
        {
            const float g = cG[i];
            float v = damp[i].lp (h[i] * norm * g, 1.0f - dampAmt * 0.85f);
            fdn[i].push (v + x * ((i & 1) ? 0.5f : -0.5f));
        }
        float el = 0, er = 0;
        if (erMix > 0) { el = pre.tap (ms (preMs + 7)) * 0.6f + pre.tap (ms (preMs + 19)) * 0.4f; er = pre.tap (ms (preMs + 11)) * 0.6f + pre.tap (ms (preMs + 23)) * 0.4f; }
        l = (o[0] + o[2] + o[4] + o[6]) * 0.5f + el * erMix;
        r = (o[1] + o[3] + o[5] + o[7]) * 0.5f + er * erMix;
    }

    void early (float& l, float& r, int variant, float sizeP)
    {
        static const float tapsT[3][6] { { 8, 17, 26, 39, 51, 68 }, { 12, 23, 41, 57, 78, 102 }, { 5, 9, 13, 20, 29, 43 } };
        static const float tapsG[6] { 0.9f, 0.75f, 0.6f, 0.45f, 0.35f, 0.25f };
        float in = 0.5f * (l + r); pre.push (in);
        float sc = 0.5f + sizeP * 1.5f, ol = 0, orr = 0;
        for (int i = 0; i < 6; ++i) { float v = pre.tap (ms (tapsT[variant][i] * sc)) * tapsG[i]; if (i & 1) orr += v; else ol += v; }
        l = ol; r = orr;
    }

    float lfoTri (double ph) const { double f = ph - std::floor (ph); return (float) (f < 0.5 ? 4 * f - 1 : 3 - 4 * f); }

    void chorus (float& l, float& r, float rateHz, float depthMs, float delayMs, int voices, float phaseOff, bool hiOnly)
    {
        lfo += rateHz / sr; if (lfo > 1) lfo -= 1;
        float inL = l, inR = r, lowL = 0, lowR = 0;
        if (hiOnly) { lowL = lp1.lp (l, 0.05f); lowR = lp2.lp (r, 0.05f); inL -= lowL; inR -= lowR; }
        dl.push (inL); dr.push (inR);
        float a = dl.tap (ms (delayMs + depthMs * (0.5f + 0.5f * lfoTri (lfo))));
        float b = dr.tap (ms (delayMs + depthMs * (0.5f + 0.5f * lfoTri (lfo + phaseOff))));
        if (voices > 2)
        {
            float c = dl.tap (ms (delayMs * 1.3f + depthMs * (0.5f + 0.5f * lfoTri (lfo * 1.0 + 0.33))));
            float d = dr.tap (ms (delayMs * 1.1f + depthMs * (0.5f + 0.5f * lfoTri (lfo + 0.66))));
            a = 0.6f * (a + c); b = 0.6f * (b + d);
        }
        l = a + (hiOnly ? lowL : 0); r = b + (hiOnly ? lowR : 0);
    }

    void run (float& l, float& r)
    {
        const float p0 = prm[0], p1 = prm[1], p2 = prm[2];
        switch (type)
        {
            case 1:  reverb (l, r, 0.8f + p0 * 5.0f, p1, p2 * 120, 1.0f, 0.3f); break;   // Hall
            case 2:  reverb (l, r, 1.0f + p0 * 5.0f, p1, p2 * 120, 1.1f, 0.5f); break;   // Ensemble hall
            case 3:  reverb (l, r, 1.5f + p0 * 7.0f, p1, p2 * 150, 1.3f, 0.3f); break;   // Concert hall
            case 4:  reverb (l, r, 0.3f + p0 * 1.5f, p1, p2 * 60, 0.45f, 0.6f); break;   // Room
            case 5:  reverb (l, r, 0.5f + p0 * 2.5f, p1, p2 * 80, 0.7f, 0.5f); break;    // Large room
            case 6:  reverb (l, r, 0.6f + p0 * 3.0f, p1 * 0.6f, p2 * 80, 0.85f, 0.7f); break; // Live stage
            case 7:  reverb (l, r, 0.8f + p0 * 4.0f, p1 * 0.5f, p2 * 80, 0.6f, 0.0f); break;  // Wet plate
            case 8:  reverb (l, r, 0.5f + p0 * 2.5f, 0.2f + p1 * 0.6f, p2 * 60, 0.55f, 0.0f); break; // Dry plate
            case 9:  reverb (l, r, 0.6f + p0 * 3.0f, p1 * 0.4f, p2 * 40, 0.3f, 0.2f); break;  // Spring
            case 10: case 11: case 12: early (l, r, type - 10, p0); break;
            case 13: case 14: case 15:   // stereo / ping-pong / dual delay
            {
                float tl = 10 + p0 * 990, tr = (type == 15 ? 10 + p2 * 990 : tl), fb = p1 * 0.9f;
                float yl = dl.tap (ms (tl)), yr = dr.tap (ms (type == 13 ? tl * 1.0f : tr));
                if (type == 14) { dl.push (0.5f * (l + r) + yr * fb); dr.push (yl * fb); }
                else            { dl.push (l + yl * fb); dr.push (r + yr * fb); }
                l = yl; r = yr; break;
            }
            case 16: case 17: case 18:   // multi-tap delays
            {
                static const float tp[3][4] { { 0.25f, 0.5f, 0.75f, 1.0f }, { 0.33f, 0.5f, 0.66f, 1.0f }, { 0.125f, 0.375f, 0.625f, 1.0f } };
                const int v = type - 16; float T = 40 + p0 * 1100, fb = p1 * 0.8f;
                float in = 0.5f * (l + r), y = dl.tap (ms (T));
                dl.push (in + y * fb);
                float a = dl.tap (ms (T * tp[v][0])), b = dl.tap (ms (T * tp[v][1])), c = dl.tap (ms (T * tp[v][2]));
                l = 0.8f * a + 0.5f * c + 0.4f * y; r = 0.8f * b + 0.4f * c + 0.5f * y; break;
            }
            case 19: chorus (l, r, 0.1f + p0 * 4.0f, 0.5f + p1 * 8.0f, 6 + p2 * 20, 2, 0.5f, false); break;
            case 20: chorus (l, r, 0.1f + p0 * 4.0f, 0.5f + p1 * 8.0f, 6 + p2 * 20, 2, 0.25f, false); break;
            case 21: chorus (l, r, 0.1f + p0 * 4.0f, 0.5f + p1 * 8.0f, 6 + p2 * 20, 2, 0.5f, true); break;
            case 22: chorus (l, r, 0.2f + p0 * 2.0f, 1.0f + p1 * 10.0f, 10 + p2 * 15, 4, 0.5f, false); break;
            case 23:   // flanger
            {
                lfo += (0.05f + p0 * 3.0f) / sr; if (lfo > 1) lfo -= 1;
                float d = ms (0.6f + (0.5f + 0.5f * lfoTri (lfo)) * (0.5f + p1 * 7.0f));
                float yl = dl.tap (d), yr = dr.tap (ms (0.6f + (0.5f + 0.5f * lfoTri (lfo + 0.25)) * (0.5f + p1 * 7.0f)));
                float fb = (p2 - 0.5f) * 1.8f;
                dl.push (l + yl * fb); dr.push (r + yr * fb);
                l = 0.7f * (l + yl); r = 0.7f * (r + yr); break;
            }
            case 24: case 25:   // exciter / enhancer
            {
                float a = 0.02f + 0.3f * (1 - p1);
                float hl = l - lp1.lp (l, a), hr = r - lp2.lp (r, a);
                float g = 1 + p0 * 8;
                if (type == 24) { l += std::tanh (hl * g) * 0.4f; r += std::tanh (hr * g) * 0.4f; }
                else { dr.push (hr); l += hl * p0 * 1.5f; r += dr.tap (ms (1 + p2 * 12)) * p0 * 1.5f; }
                break;
            }
            case 26: case 27:   // distortion / overdrive
            {
                float g = type == 26 ? 2 + p0 * 60 : 1 + p0 * 12;
                auto sh = [&] (float x) { return type == 26 ? std::tanh (x * g) : (x * g) / (1 + std::fabs (x * g * 0.7f)) + 0.08f * x * x * g; };
                float a = 0.03f + p1 * 0.6f;
                l = lp1.lp (sh (l), a) * (0.35f + 0.5f * (1 - p2)); r = lp2.lp (sh (r), a) * (0.35f + 0.5f * (1 - p2));
                l -= hp1.lp (l, 0.002f); r -= hp2.lp (r, 0.002f);
                break;
            }
            case 28: case 29:   // phaser
            {
                lfo += (0.05f + p0 * 4.0f) / sr; if (lfo > 1) lfo -= 1;
                const int stages = type == 28 ? 4 : 6;
                float m = 0.5f + 0.5f * lfoTri (lfo);
                float fc = 200.0f * std::pow (2.0f, m * (1 + p1 * 5.0f));
                float c = (float) ((std::tan (kPiF() * fc / sr) - 1) / (std::tan (kPiF() * fc / sr) + 1));
                auto run1 = [&] (float x, float& fbv, int off)
                {
                    float y = x + fbv * p2 * 0.9f;
                    for (int s = 0; s < stages; ++s) { float o = c * y + ap[off + s]; ap[off + s] = y - c * o; y = o; }
                    fbv = y; return 0.6f * (x + y);
                };
                l = run1 (l, fbL, 0); r = run1 (r, fbR, 6); break;
            }
            case 30:   // rotary speaker (p0 < .5 slow, >= .5 fast; p1 depth)
            {
                float target = p0 < 0.5f ? 0.8f : 6.5f;
                rotSpeed += (target - rotSpeed) * (float) (1.5 / sr);
                lfo += rotSpeed / sr; if (lfo > 1) lfo -= 1;
                float in = 0.5f * (l + r);
                float lo = lp1.lp (in, 0.04f), hi = in - lo;
                mod1.push (hi); mod2.push (lo);
                float s1 = (float) std::sin (2 * kPi * lfo), s2 = (float) std::sin (2 * kPi * lfo * 0.85 + 1.0);
                float dpt = 0.3f + p1;
                float hL = mod1.tap (ms (2.0f + dpt * (1 + s1))), hR = mod1.tap (ms (2.0f + dpt * (1 - s1)));
                float lL = mod2.tap (ms (3.0f + dpt * (1 + s2))), lR = mod2.tap (ms (3.0f + dpt * (1 - s2)));
                l = hL * (1 + 0.4f * s1) + lL * (1 + 0.2f * s2); r = hR * (1 - 0.4f * s1) + lR * (1 - 0.2f * s2);
                break;
            }
            default: break;
        }
    }
    static float kPiF() { return 3.14159265f; }
};

class FxChain
{
public:
    void prepare (double sr) { a.prepare (sr); b.prepare (sr); }
    void reset() { a.reset(); b.reset(); }
    void set (const FxParams& p) { a.set (p.type1, p.p1, p.bal1); b.set (p.type2, p.p2, p.bal2); parallel = p.parallel != 0; }
    void process (float& l, float& r)
    {
        if (! parallel) { a.process (l, r); b.process (l, r); return; }
        float l2 = l, r2 = r; a.process (l, r); b.process (l2, r2);
        l = 0.5f * (l + l2); r = 0.5f * (r + r2);
    }
private:
    Effect a, b; bool parallel = false;
};
} // namespace m1

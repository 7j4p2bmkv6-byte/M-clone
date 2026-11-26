// M-1010 - multisound approximations (band-limited wavetables + transient models) and drum sounds.
// The M1 used 4 MB of PCM samples. These are synthesised approximations with the same names/roles.
#pragma once
#include "M1Types.h"
#include <cmath>
#include <memory>

namespace m1
{
constexpr double kPi = 3.14159265358979323846;
constexpr int kTblSize = 2048;
constexpr int kTblMask = kTblSize - 1;
constexpr int kMipLevels = 8;                 // max harmonics 128,64,...,1
inline int mipHarm (int lvl) { return 128 >> lvl; }

enum SpecId { SP_SINE, SP_SAW, SP_SQR, SP_PULSE, SP_TRI, SP_POW, SP_FORMANT, SP_ORGAN, SP_TINE, SP_CLAV,
              SP_BRIGHT, SP_DIGI, SP_HOLLOW, SP_STRING, SP_BRASS, SP_REED };
enum TrType { TR_NONE, TR_HAMMER, TR_PLUCK, TR_BREATH, TR_PICK, TR_SLAP, TR_CHIFF, TR_HIT, TR_BOW };

struct MSRecipe
{
    const char* name;
    int kind;                 // 0 = wavetable (A->B morph), 1 = FM, 2 = transient-only/noise
    int specA; float pA; int specB; float pB; float morph;   // morph time constant (s), 0 = static A
    int tr; float trLvl, trDec, trTone;                       // transient type, level, decay (s), tone (x note freq)
    float breath;             // sustained noise level
    float ens;                // ensemble detune cents (0 = off)
    float fmRatio, fmI0, fmI1, fmTau;
    float oneShot;            // >0 : natural decay time (s), sound dies by itself
    float gain;
};

// name, kind, specA,pA, specB,pB, morph, tr,lvl,dec,tone, breath, ens, fmR,I0,I1,tau, oneShot, gain
inline const std::vector<MSRecipe>& msTable()
{
    static const std::vector<MSRecipe> t {
        { "A.Piano",    0, SP_BRIGHT,0.75f, SP_POW,2.2f, 0.9f, TR_HAMMER,0.35f,0.03f,6.f, 0, 3, 0,0,0,0, 9.0f, 1.0f },
        { "E.Piano1",   1, SP_SINE,0, SP_SINE,0, 0, TR_HAMMER,0.15f,0.02f,9.f, 0, 0, 1.0f,2.6f,0.25f,0.35f, 6.0f, 1.0f },
        { "E.Piano2",   1, SP_SINE,0, SP_SINE,0, 0, TR_HAMMER,0.20f,0.015f,12.f,0, 0, 14.0f,1.4f,0.0f,0.12f, 5.0f, 1.0f },
        { "Guitar1",    0, SP_BRIGHT,0.9f, SP_POW,1.9f, 0.5f, TR_PLUCK,0.4f,0.02f,5.f, 0, 0, 0,0,0,0, 4.0f, 1.0f },
        { "Guitar2",    0, SP_STRING,1.f, SP_POW,1.6f, 0.7f, TR_PICK,0.5f,0.015f,8.f, 0, 2, 0,0,0,0, 5.0f, 1.0f },
        { "E.Guitar",   0, SP_SAW,0, SP_POW,1.5f, 1.2f, TR_PICK,0.3f,0.01f,6.f, 0, 0, 0,0,0,0, 6.0f, 0.9f },
        { "Sitar1",     0, SP_DIGI,7.f, SP_STRING,2.f, 0.8f, TR_PLUCK,0.5f,0.03f,4.f, 0, 6, 0,0,0,0, 5.0f, 0.9f },
        { "Sitar2",     0, SP_BRIGHT,0.5f, SP_DIGI,9.f, 1.0f, TR_PLUCK,0.4f,0.03f,3.f, 0, 9, 0,0,0,0, 5.0f, 0.9f },
        { "Strings",    0, SP_STRING,0, SP_STRING,0, 0, TR_BOW,0.05f,0.12f,3.f, 0.02f, 9, 0,0,0,0, 0, 0.9f },
        { "Pizzicato",  0, SP_STRING,0, SP_POW,2.5f, 0.15f, TR_PLUCK,0.5f,0.01f,2.f, 0, 4, 0,0,0,0, 0.7f, 1.0f },
        { "Koto Trem",  0, SP_BRIGHT,1.1f, SP_POW,1.8f, 0.4f, TR_PLUCK,0.3f,0.02f,5.f, 0, 0, 0,0,0,0, 3.0f, 1.0f },
        { "A.Bass",     0, SP_POW,1.6f, SP_POW,2.6f, 0.6f, TR_PLUCK,0.25f,0.02f,3.f, 0, 0, 0,0,0,0, 4.0f, 1.2f },
        { "Pick Bass",  0, SP_SAW,0, SP_POW,2.0f, 0.4f, TR_PICK,0.45f,0.012f,7.f, 0, 0, 0,0,0,0, 5.0f, 1.1f },
        { "E.Bass",     0, SP_POW,1.3f, SP_POW,2.2f, 0.7f, TR_PLUCK,0.2f,0.015f,4.f, 0, 0, 0,0,0,0, 6.0f, 1.2f },
        { "Fretless",   0, SP_POW,1.7f, SP_POW,2.4f, 1.2f, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 6.0f, 1.2f },
        { "Slap Bass",  0, SP_BRIGHT,0.6f, SP_POW,2.0f, 0.25f, TR_SLAP,0.7f,0.015f,10.f, 0, 0, 0,0,0,0, 4.0f, 1.1f },
        { "SynthBass1", 0, SP_SAW,0, SP_SAW,0, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 1.0f },
        { "SynthBass2", 0, SP_SQR,0, SP_PULSE,0.3f, 0.4f, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 1.0f },
        { "Brass1",     0, SP_BRASS,0, SP_BRASS,1.f, 0.3f, TR_BREATH,0.12f,0.06f,3.f, 0.01f, 5, 0,0,0,0, 0, 0.9f },
        { "Brass2",     0, SP_SAW,0, SP_BRASS,0.5f, 0.2f, TR_BREATH,0.1f,0.05f,3.f, 0.01f, 8, 0,0,0,0, 0, 0.9f },
        { "Trumpet",    0, SP_BRASS,1.5f, SP_BRASS,1.5f, 0, TR_BREATH,0.15f,0.05f,4.f, 0.015f, 0, 0,0,0,0, 0, 0.9f },
        { "Mute TP",    0, SP_FORMANT,4.f, SP_FORMANT,4.f, 0, TR_BREATH,0.1f,0.04f,5.f, 0.01f, 0, 0,0,0,0, 0, 1.0f },
        { "Tuba",       0, SP_POW,1.4f, SP_POW,1.6f, 0, TR_BREATH,0.1f,0.08f,2.f, 0.01f, 0, 0,0,0,0, 0, 1.1f },
        { "Tenor Sax",  0, SP_REED,1.f, SP_REED,1.f, 0, TR_BREATH,0.2f,0.06f,3.f, 0.04f, 0, 0,0,0,0, 0, 0.9f },
        { "Flute",      0, SP_POW,3.0f, SP_POW,3.2f, 0, TR_CHIFF,0.25f,0.08f,2.f, 0.07f, 0, 0,0,0,0, 0, 1.0f },
        { "Pan Flute",  0, SP_HOLLOW,3.f, SP_SINE,0, 0.5f, TR_CHIFF,0.45f,0.12f,1.5f, 0.12f, 0, 0,0,0,0, 0, 1.0f },
        { "Bottle",     0, SP_SINE,0, SP_SINE,0, 0, TR_CHIFF,0.5f,0.1f,1.2f, 0.15f, 0, 0,0,0,0, 0, 1.0f },
        { "Double Reed",0, SP_REED,2.f, SP_REED,2.f, 0, TR_BREATH,0.12f,0.04f,4.f, 0.02f, 0, 0,0,0,0, 0, 0.9f },
        { "Clarinet",   0, SP_HOLLOW,1.2f, SP_HOLLOW,1.5f, 0, TR_BREATH,0.1f,0.05f,3.f, 0.02f, 0, 0,0,0,0, 0, 1.0f },
        { "Organ1",     0, SP_ORGAN,0, SP_ORGAN,0, 0, TR_HIT,0.08f,0.006f,12.f, 0, 0, 0,0,0,0, 0, 0.8f },
        { "Organ2",     0, SP_ORGAN,1.f, SP_ORGAN,1.f, 0, TR_HIT,0.12f,0.008f,10.f, 0, 0, 0,0,0,0, 0, 0.8f },
        { "Magic Organ",0, SP_ORGAN,2.f, SP_ORGAN,2.f, 0, TR_NONE,0,0,0, 0, 6, 0,0,0,0, 0, 0.8f },
        { "Clav",       0, SP_CLAV,0, SP_POW,1.6f, 0.5f, TR_PICK,0.3f,0.008f,9.f, 0, 0, 0,0,0,0, 3.0f, 0.9f },
        { "Harpsichord",0, SP_CLAV,1.f, SP_BRIGHT,0.9f, 1.2f, TR_PICK,0.35f,0.01f,12.f, 0, 2, 0,0,0,0, 4.0f, 0.8f },
        { "Choir",      0, SP_FORMANT,0, SP_FORMANT,0, 0, TR_BREATH,0.05f,0.2f,3.f, 0.03f, 10, 0,0,0,0, 0, 1.0f },
        { "Voices",     0, SP_FORMANT,1.f, SP_FORMANT,2.f, 1.5f, TR_BREATH,0.06f,0.2f,3.f, 0.03f, 7, 0,0,0,0, 0, 1.0f },
        { "Voice Wave", 0, SP_FORMANT,3.f, SP_FORMANT,3.f, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 1.0f },
        { "Vibes",      1, SP_SINE,0, SP_SINE,0, 0, TR_HIT,0.2f,0.01f,8.f, 0, 0, 4.0f,1.2f,0.0f,0.15f, 3.5f, 1.0f },
        { "Marimba",    1, SP_SINE,0, SP_SINE,0, 0, TR_HIT,0.3f,0.008f,6.f, 0, 0, 4.0f,0.9f,0.0f,0.05f, 0.9f, 1.1f },
        { "Kalimba",    1, SP_SINE,0, SP_SINE,0, 0, TR_HIT,0.35f,0.006f,9.f, 0, 0, 5.4f,1.4f,0.0f,0.03f, 1.2f, 1.1f },
        { "Bell",       1, SP_SINE,0, SP_SINE,0, 0, TR_HIT,0.15f,0.01f,10.f, 0, 0, 3.5f,3.0f,0.6f,1.2f, 7.0f, 0.8f },
        { "Tubular",    1, SP_SINE,0, SP_SINE,0, 0, TR_HIT,0.25f,0.01f,6.f, 0, 0, 2.76f,2.5f,0.4f,0.8f, 8.0f, 0.8f },
        { "Bell Ring",  1, SP_SINE,0, SP_SINE,0, 0, TR_NONE,0,0,0, 0, 0, 1.41f,4.0f,1.5f,2.0f, 9.0f, 0.7f },
        { "Syn Mallet", 1, SP_SINE,0, SP_SINE,0, 0, TR_HIT,0.2f,0.005f,7.f, 0, 0, 2.0f,2.0f,0.0f,0.08f, 1.5f, 1.0f },
        { "Wind Bells", 1, SP_SINE,0, SP_SINE,0, 0, TR_NONE,0,0,0, 0, 0, 7.13f,2.5f,0.8f,1.5f, 6.0f, 0.6f },
        { "Glocken",    1, SP_SINE,0, SP_SINE,0, 0, TR_HIT,0.2f,0.004f,12.f, 0, 0, 3.0f,1.0f,0.1f,0.3f, 3.0f, 0.8f },
        { "Square",     0, SP_SQR,0, SP_SQR,0, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 0.8f },
        { "Saw",        0, SP_SAW,0, SP_SAW,0, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 0.8f },
        { "Pulse 25%",  0, SP_PULSE,0.25f, SP_PULSE,0.25f, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 0.8f },
        { "Pulse 10%",  0, SP_PULSE,0.10f, SP_PULSE,0.10f, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 0.9f },
        { "Triangle",   0, SP_TRI,0, SP_TRI,0, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 1.0f },
        { "Sine",       0, SP_SINE,0, SP_SINE,0, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 1.0f },
        { "Digital 1",  0, SP_DIGI,1.f, SP_DIGI,1.f, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 0.8f },
        { "Digital 2",  0, SP_DIGI,2.f, SP_DIGI,2.f, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 0.8f },
        { "Digital 3",  0, SP_DIGI,3.f, SP_DIGI,3.f, 0, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 0.8f },
        { "Digital 4",  0, SP_DIGI,4.f, SP_DIGI,5.f, 2.f, TR_NONE,0,0,0, 0, 0, 0,0,0,0, 0, 0.8f },
        { "Digital 5",  0, SP_DIGI,6.f, SP_DIGI,8.f, 3.f, TR_NONE,0,0,0, 0, 4, 0,0,0,0, 0, 0.8f },
        { "Pan Wave",   0, SP_HOLLOW,2.f, SP_HOLLOW,2.f, 0, TR_CHIFF,0.2f,0.06f,2.f, 0.04f, 0, 0,0,0,0, 0, 0.9f },
        { "Ping Wave",  1, SP_SINE,0, SP_SINE,0, 0, TR_NONE,0,0,0, 0, 0, 2.0f,1.5f,0.2f,0.05f, 0, 0.9f },
        { "Lore",       0, SP_FORMANT,5.f, SP_DIGI,11.f, 4.f, TR_BREATH,0.05f,0.3f,2.f, 0.02f, 12, 0,0,0,0, 0, 0.8f },
        { "Pluck",      2, SP_SINE,0, SP_SINE,0, 0, TR_PLUCK,1.0f,0.04f,3.f, 0, 0, 0,0,0,0, 0.2f, 1.0f },
        { "Hammer",     2, SP_SINE,0, SP_SINE,0, 0, TR_HAMMER,1.0f,0.03f,2.f, 0, 0, 0,0,0,0, 0.15f, 1.0f },
        { "Metal Hit",  1, SP_SINE,0, SP_SINE,0, 0, TR_HIT,0.3f,0.02f,5.f, 0, 0, 1.73f,6.0f,1.0f,0.2f, 1.2f, 0.7f },
        { "Breath",     2, SP_SINE,0, SP_SINE,0, 0, TR_BREATH,0.3f,0.3f,1.5f, 0.6f, 0, 0,0,0,0, 0, 1.0f },
        { "Finger Snap",2, SP_SINE,0, SP_SINE,0, 0, TR_SLAP,1.0f,0.02f,8.f, 0, 0, 0,0,0,0, 0.12f, 1.0f },
        { "Orch Hit",   0, SP_BRASS,0.5f, SP_STRING,0, 0.2f, TR_HIT,0.4f,0.05f,3.f, 0, 12, 0,0,0,0, 0.6f, 1.0f },
        { "Noise",      2, SP_SINE,0, SP_SINE,0, 0, TR_BREATH,0.0f,0.1f,3.f, 0.9f, 0, 0,0,0,0, 0, 1.0f },
    };
    return t;
}
inline int numMultisounds() { return (int) msTable().size(); }

// ----------------------------------------------------------------- spectra
inline double gaussLog (double f, double centre, double widthOct)
{
    double d = std::log2 (std::max (f, 1.0) / centre) / widthOct;
    return std::exp (-d * d);
}

inline double specAmp (int id, int n, double p, double refF)
{
    const double f = n * refF;
    switch (id)
    {
        case SP_SINE:    return n == 1 ? 1.0 : 0.0;
        case SP_SAW:     return 1.0 / n;
        case SP_SQR:     return (n & 1) ? 1.0 / n : 0.0;
        case SP_PULSE:   return std::fabs (std::sin (kPi * n * p)) * 2.0 / n;
        case SP_TRI:     return (n & 1) ? 1.0 / (n * (double) n) : 0.0;
        case SP_POW:     return 1.0 / std::pow ((double) n, p);
        case SP_BRIGHT:  return 1.0 / std::pow ((double) n, p) * (1.0 + 0.6 * gaussLog (f, 2500, 1.2));
        case SP_STRING:  return (1.0 / n) * (0.4 + gaussLog (f, 450, 0.8) + 0.7 * gaussLog (f, 1200 + p * 300, 0.7) + 0.5 * gaussLog (f, 3000, 0.6)) * (f > 7000 ? 0.3 : 1.0);
        case SP_BRASS:   return (1.0 / std::pow ((double) n, 0.9)) * (0.3 + gaussLog (f, 1100 + p * 300, 1.0) + 0.5 * gaussLog (f, 2600, 0.8));
        case SP_REED:    return (1.0 / n) * (0.3 + gaussLog (f, 600 * p, 0.6) + 0.8 * gaussLog (f, 1800, 0.7) + 0.4 * gaussLog (f, 3200, 0.5));
        case SP_HOLLOW:  return (n & 1) ? 1.0 / std::pow ((double) n, p) : 0.15 / std::pow ((double) n, p + 0.5);
        case SP_CLAV:    { double a = std::fabs (std::sin (kPi * n * (p > 0 ? 0.12 : 0.2))) / std::pow ((double) n, 0.7); return a * (1.0 + gaussLog (f, 2000, 1.0)); }
        case SP_ORGAN:
        {
            // drawbar-ish registrations: 16',8',5 1/3',4',2 2/3',2',1 3/5',1 1/3',1'
            static const int harm[] { 1, 2, 3, 4, 6, 8, 10, 12, 16 };
            static const double reg[3][9] { { 0.8, 0.8, 0.8, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 },     // 888000000 (treated relative to 16')
                                            { 0.8, 0.8, 0.6, 0.6, 0.4, 0.5, 0.0, 0.3, 0.4 },
                                            { 0.0, 0.8, 0.0, 0.8, 0.0, 0.6, 0.3, 0.0, 0.5 } };
            const int r = (int) p;
            for (int i = 0; i < 9; ++i) if (harm[i] == n) return reg[r][i];
            return 0.0;
        }
        case SP_FORMANT:
        {
            static const double fm[6][3] { { 750, 1150, 2800 }, { 450, 800, 2700 }, { 350, 1900, 2600 }, { 600, 1000, 2400 },
                                           { 900, 1500, 2700 }, { 500, 1400, 2400 } };
            const int v = clampv ((int) p, 0, 5);
            return (1.0 / std::sqrt ((double) n)) * (0.05 + gaussLog (f, fm[v][0], 0.35) + 0.7 * gaussLog (f, fm[v][1], 0.3) + 0.35 * gaussLog (f, fm[v][2], 0.25)) * (f > 5000 ? 0.2 : 1.0);
        }
        case SP_DIGI:
        {
            uint32_t s = (uint32_t) (p * 7919 + n * 104729);
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            double r = (s % 1000) / 1000.0;
            return (r * r) / std::pow ((double) n, 0.5) * (n < 48 ? 1.0 : 0.3);
        }
        default: return 0.0;
    }
}

// ----------------------------------------------------------------- tables
struct WaveSet
{
    std::vector<float> a[kMipLevels];
    std::vector<float> b[kMipLevels];
};

inline const std::vector<float>& sineTable()
{
    static std::vector<float> t = [] { std::vector<float> v (kTblSize + 1); for (int i = 0; i <= kTblSize; ++i) v[(size_t) i] = (float) std::sin (2.0 * kPi * i / kTblSize); return v; }();
    return t;
}

inline float tableRead (const float* t, double phase)   // phase 0..1
{
    double x = phase * kTblSize;
    int i = (int) x; float fr = (float) (x - i);
    i &= kTblMask;
    return t[i] + fr * (t[i + 1] - t[i]);
}

inline void buildTable (std::vector<float>& out, int specId, double p, int maxHarm)
{
    out.assign (kTblSize + 1, 0.0f);
    const auto& sn = sineTable();
    std::vector<double> acc ((size_t) kTblSize, 0.0);
    for (int n = 1; n <= maxHarm; ++n)
    {
        double a = specAmp (specId, n, p, 261.63);
        if (a == 0.0) continue;
        // pseudo-random but fixed phase per harmonic for organic tones; zero phase for basic waves
        int ph = (specId == SP_SAW || specId == SP_SQR || specId == SP_PULSE || specId == SP_TRI || specId == SP_SINE) ? 0 : (int) ((n * 2654435761u) & kTblMask);
        for (int i = 0; i < kTblSize; ++i) acc[(size_t) i] += a * sn[(size_t) ((n * i + ph) & kTblMask)];
    }
    double peak = 1e-9;
    for (double v : acc) peak = std::max (peak, std::fabs (v));
    for (int i = 0; i < kTblSize; ++i) out[(size_t) i] = (float) (acc[(size_t) i] / peak);
    out[kTblSize] = out[0];
}

class WaveBank
{
public:
    static WaveBank& get() { static WaveBank w; return w; }
    const WaveSet& ms (int i) const { return sets[(size_t) clampv (i, 0, (int) sets.size() - 1)]; }
    const std::vector<float>& drum (int i) const { return drums[(size_t) clampv (i, 0, (int) drums.size() - 1)]; }
    static constexpr double drumRate = 44100.0;

private:
    WaveBank()
    {
        const auto& t = msTable();
        sets.resize (t.size());
        for (size_t k = 0; k < t.size(); ++k)
        {
            for (int l = 0; l < kMipLevels; ++l)
            {
                buildTable (sets[k].a[l], t[k].specA, t[k].pA, mipHarm (l));
                if (t[k].morph > 0.0f) buildTable (sets[k].b[l], t[k].specB, t[k].pB, mipHarm (l));
                else sets[k].b[l] = sets[k].a[l];
            }
        }
        buildDrums();
    }

    std::vector<WaveSet> sets;
    std::vector<std::vector<float>> drums;

    struct Rng { uint32_t s = 22222; float next() { s = s * 1664525u + 1013904223u; return (float) ((int32_t) s) / 2147483648.0f; } };

    static float bp (float x, float& z1, float& z2, float f, float q, double sr)
    {   // simple SVF band-pass
        float g = (float) std::tan (kPi * std::min (f, (float) sr * 0.45f) / sr), k = 1.0f / q;
        float a1 = 1.0f / (1.0f + g * (g + k)), v1 = a1 * (z1 + g * (x - z2)), v2 = z2 + g * v1;
        z1 = 2 * v1 - z1; z2 = 2 * v2 - z2; return v1;
    }
    static float hp (float x, float& z1, float& z2, float f, double sr)
    {
        float g = (float) std::tan (kPi * f / sr), k = 1.4142f;
        float a1 = 1.0f / (1.0f + g * (g + k)), v1 = a1 * (z1 + g * (x - z2)), v2 = z2 + g * v1;
        z1 = 2 * v1 - z1; z2 = 2 * v2 - z2; return x - k * v1 - v2;
    }

    void buildDrums()
    {
        const double sr = drumRate;
        Rng r;
        auto make = [&] (double secs) { return std::vector<float> ((size_t) (secs * sr), 0.0f); };
        auto metal = [&] (std::vector<float>& v, double decay, float hpF, float lvl)
        {
            static const double fr[] { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
            double ph[6] {}; float z1 = 0, z2 = 0, y1 = 0, y2 = 0;
            for (size_t i = 0; i < v.size(); ++i)
            {
                double s = 0; for (int k = 0; k < 6; ++k) { ph[k] += fr[k] * 1.7 / sr; s += (std::fmod (ph[k], 1.0) < 0.5 ? 1 : -1); }
                float x = (float) s / 6.0f + 0.4f * r.next();
                x = hp (x, z1, z2, hpF, sr); x = hp (x, y1, y2, hpF * 0.8f, sr);
                v[i] = lvl * x * (float) std::exp (-(double) i / sr / decay);
            }
        };
        auto tom = [&] (double f0, double f1, double dec)
        {
            auto v = make (dec * 5); double ph = 0;
            for (size_t i = 0; i < v.size(); ++i)
            {
                double t = i / sr, f = f1 + (f0 - f1) * std::exp (-t / 0.05);
                ph += f / sr;
                v[i] = (float) (std::sin (2 * kPi * ph) * std::exp (-t / dec) + 0.15 * r.next() * std::exp (-t / 0.01));
            }
            return v;
        };
        // 0 Kick 1
        { auto v = make (0.6); double ph = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr, f = 48 + 110 * std::exp (-t / 0.035); ph += f / sr; v[i] = (float) (std::tanh (1.6 * std::sin (2 * kPi * ph)) * std::exp (-t / 0.22)); } drums.push_back (v); }
        // 1 Kick 2 (tight, clicky)
        { auto v = make (0.4); double ph = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr, f = 55 + 180 * std::exp (-t / 0.02); ph += f / sr; v[i] = (float) (std::sin (2 * kPi * ph) * std::exp (-t / 0.14) + 0.4 * r.next() * std::exp (-t / 0.002)); } drums.push_back (v); }
        // 2 Snare 1, 3 Snare 2
        for (int s = 0; s < 2; ++s)
        {
            auto v = make (0.5); double p1 = 0, p2 = 0; float z1 = 0, z2 = 0;
            for (size_t i = 0; i < v.size(); ++i)
            {
                double t = i / sr; p1 += (s ? 230 : 185) / sr; p2 += (s ? 400 : 330) / sr;
                float tone = (float) ((std::sin (2 * kPi * p1) + 0.6 * std::sin (2 * kPi * p2)) * std::exp (-t / 0.06));
                float nz = bp (r.next(), z1, z2, s ? 5000.f : 3500.f, 0.7f, sr) * (float) std::exp (-t / (s ? 0.12 : 0.16));
                v[i] = 0.5f * tone + 1.3f * nz;
            }
            drums.push_back (v);
        }
        // 4 Rim Shot
        { auto v = make (0.15); float z1 = 0, z2 = 0; double ph = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr; ph += 1700 / sr; v[i] = (float) ((0.8 * std::sin (2 * kPi * ph) + 2.0 * bp (r.next(), z1, z2, 2500.f, 2.f, sr)) * std::exp (-t / 0.018)); } drums.push_back (v); }
        // 5 Side Stick
        { auto v = make (0.12); float z1 = 0, z2 = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr; v[i] = (float) (3.0 * bp (r.next(), z1, z2, 1800.f, 6.f, sr) * std::exp (-t / 0.012)); } drums.push_back (v); }
        // 6..8 toms
        drums.push_back (tom (260, 190, 0.18)); drums.push_back (tom (190, 135, 0.22)); drums.push_back (tom (130, 92, 0.28));
        // 9 Closed HH, 10 Open HH, 11 Pedal HH
        { auto v = make (0.12); metal (v, 0.03, 7000, 1.2f); drums.push_back (v); }
        { auto v = make (0.9);  metal (v, 0.28, 6500, 1.0f); drums.push_back (v); }
        { auto v = make (0.15); metal (v, 0.05, 5500, 1.0f); drums.push_back (v); }
        // 12 Crash, 13 Ride
        { auto v = make (2.5); metal (v, 0.9, 4000, 1.0f); float z1 = 0, z2 = 0; for (size_t i = 0; i < v.size(); ++i) v[i] += 0.5f * hp (r.next(), z1, z2, 3000, sr) * (float) std::exp (-(double) i / sr / 0.7); drums.push_back (v); }
        { auto v = make (2.0); metal (v, 0.7, 3000, 0.6f); double ph = 0; for (size_t i = 0; i < v.size(); ++i) { ph += 3150 / sr; v[i] += 0.25f * (float) (std::sin (2 * kPi * ph) * std::exp (-(double) i / sr / 0.9)); } drums.push_back (v); }
        // 14 Hand Clap
        { auto v = make (0.35); float z1 = 0, z2 = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr; double env = 0; for (int b = 0; b < 3; ++b) { double tb = t - b * 0.011; if (tb >= 0) env = std::max (env, std::exp (-tb / 0.006)); } double tl = t - 0.033; if (tl >= 0) env = std::max (env, std::exp (-tl / 0.09)); v[i] = (float) (2.5 * bp (r.next(), z1, z2, 1200.f, 1.5f, sr) * env); } drums.push_back (v); }
        // 15 Cowbell
        { auto v = make (0.4); double a = 0, b = 0; float z1 = 0, z2 = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr; a += 545 / sr; b += 815 / sr; float x = (float) ((std::fmod (a, 1.0) < 0.5 ? 1 : -1) + (std::fmod (b, 1.0) < 0.5 ? 1 : -1)); v[i] = bp (x, z1, z2, 900.f, 2.f, sr) * (float) (0.8 * std::exp (-t / 0.09)); } drums.push_back (v); }
        // 16 Tambourine
        { auto v = make (0.4); metal (v, 0.12, 8000, 1.0f); drums.push_back (v); }
        // 17 Shaker
        { auto v = make (0.18); float z1 = 0, z2 = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr; double env = (1 - std::exp (-t / 0.02)) * std::exp (-t / 0.05); v[i] = (float) (2.0 * hp (r.next(), z1, z2, 6000, sr) * env); } drums.push_back (v); }
        // 18 Conga Hi, 19 Conga Lo, 20 Timbale
        drums.push_back (tom (360, 330, 0.12)); drums.push_back (tom (250, 220, 0.16));
        { auto v = tom (520, 480, 0.25); double ph = 0; for (size_t i = 0; i < v.size(); ++i) { ph += 1290 / sr; v[i] += 0.3f * (float) (std::sin (2 * kPi * ph) * std::exp (-(double) i / sr / 0.15)); } drums.push_back (v); }
        // 21 Agogo
        { auto v = make (0.4); double ph = 0, p2 = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr; ph += 920 / sr; p2 += 2480 / sr; v[i] = (float) ((std::sin (2 * kPi * ph) + 0.4 * std::sin (2 * kPi * p2)) * std::exp (-t / 0.1)); } drums.push_back (v); }
        // 22 Claves
        { auto v = make (0.15); double ph = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr; ph += 2500 / sr; v[i] = (float) (std::sin (2 * kPi * ph) * std::exp (-t / 0.03)); } drums.push_back (v); }
        // 23 Finger Snap
        { auto v = make (0.12); float z1 = 0, z2 = 0; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr; v[i] = (float) (3.0 * bp (r.next(), z1, z2, 2800.f, 3.f, sr) * std::exp (-t / 0.015)); } drums.push_back (v); }

        static const float trim[] { 1.0f, 1.0f, 0.8f, 0.8f, 0.6f, 0.6f, 0.85f, 0.85f, 0.85f, 0.4f, 0.4f, 0.4f, 0.45f, 0.4f, 0.7f, 0.5f, 0.4f, 0.4f, 0.7f, 0.7f, 0.7f, 0.5f, 0.5f, 0.6f };
        for (size_t di = 0; di < drums.size(); ++di)
        {
            auto& d = drums[di];
            float pk = 1e-6f;
            for (float x : d) pk = std::max (pk, std::fabs (x));
            for (auto& x : d) x *= 0.9f * trim[di] / pk;
            const size_t fade = std::min<size_t> (d.size(), 256);   // de-click tail
            for (size_t i = 0; i < fade; ++i) d[d.size() - 1 - i] *= (float) i / (float) fade;
        }
    }
};
} // namespace m1

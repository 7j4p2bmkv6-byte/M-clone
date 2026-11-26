// M-1010 Music Workstation - data model (M1-style programs, combinations, drum kits, global)
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

namespace m1
{
constexpr int kNumPrograms = 100;
constexpr int kNumCombis   = 100;
constexpr int kNumTimbres  = 8;
constexpr int kNumKits     = 4;
constexpr int kKitSlots    = 30;
constexpr int kNameLen     = 10;

template <typename T> static inline T clampv (T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline void setName (char* dst, const std::string& s)
{
    std::memset (dst, ' ', kNameLen); dst[kNameLen] = 0;
    for (int i = 0; i < kNameLen && i < (int) s.size(); ++i)
    {
        char c = s[(size_t) i];
        dst[i] = (c >= 32 && c < 127) ? c : ' ';
    }
}
inline std::string getName (const char* src)
{
    std::string s (src, (size_t) kNameLen);
    while (! s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

// ------------------------------------------------------------------ envelopes
// VDF EG: levels -99..+99, times 0..99 (M1 style: IL, AT, AL, DT, BP, ST, SL, RT, RL)
struct FiltEG { int il = 0, at = 0, al = 99, dt = 40, bp = 60, st = 50, sl = 40, rt = 30, rl = 0; };
// VDA EG: levels 0..99, times 0..99 (AT, DT, BP, ST, SL, RT)
struct AmpEG  { int at = 0, dt = 50, bp = 90, st = 60, sl = 80, rt = 30; };

struct OscParams
{
    int ms       = 0;    // multisound index (or drum kit 0..3 in DRUMS mode)
    int level    = 99;   // 0..99
    int octave   = 0;    // -1 = 16', 0 = 8', +1 = 4'
    int pegInt   = 0;    // pitch EG intensity -99..99
    int pan      = 0;    // -50 (A) .. +50 (B)
    // VDF
    int cutoff   = 99;   // 0..99
    int vdfEgInt = 0;    // 0..99
    int vdfKbd   = 0;    // -99..99
    int vdfVel   = 0;    // -99..99
    FiltEG fEG;
    // VDA
    int vdaKbd   = 0;    // -99..99 (level vs key)
    int vdaVel   = 40;   // 0..99
    AmpEG aEG;
};

struct FxParams
{
    int type1 = 1, type2 = 0;   // see fxTypeNames()
    int p1[3] { 50, 40, 20 };   // 0..99 each, meaning depends on type
    int p2[3] { 50, 40, 20 };
    int bal1 = 25, bal2 = 25;   // dry/wet 0..99
    int parallel = 0;           // 0 = serial (FX1 -> FX2), 1 = parallel
};

struct Program
{
    char name[kNameLen + 1] {};
    int oscMode = 0;            // 0 SINGLE, 1 DOUBLE, 2 DRUMS
    OscParams osc[2];
    int interval = 0;           // osc2 interval -12..12 semitones
    int detune   = 0;           // osc2 detune -50..50 cents
    // pitch EG
    int pSL = 0, pAT = 0, pRT = 0, pRL = 0;  // levels -99..99, times 0..99
    // vibrato MG
    int vWave = 0, vFreq = 55, vDelay = 30, vInt = 0, vSync = 0;
    // VDF MG
    int fWave = 0, fFreq = 40, fDelay = 0, fInt = 0;
    // controllers
    int bendRange = 2;          // 0..12
    int jsVdf = 30;             // joystick -Y cutoff sweep 0..99
    int jsVib = 30;             // joystick +Y / mod wheel vibrato 0..99
    int atPitch = 0;            // aftertouch -12..12 semitones
    int atVdf = 0, atVib = 0, atVda = 0;  // 0..99
    FxParams fx;

    Program() { setName (name, "Init Prog"); }
};

struct Timbre
{
    int on = 0;
    int prog = 0;               // 0..99 internal, 100..199 card
    int level = 99;             // 0..99
    int pan = 0;                // -50..50 offset
    int transpose = 0;          // -24..24
    int detune = 0;             // -50..50 cents
    int keyLo = 0, keyHi = 127;
    int velLo = 1, velHi = 127;
    int midiCh = 0;             // 0 = global channel, 1..16 = channel
};

struct Combi
{
    char name[kNameLen + 1] {};
    int type = 0;               // 0 SINGLE, 1 LAYER, 2 SPLIT, 3 VEL-SW, 4 MULTI
    Timbre t[kNumTimbres];
    FxParams fx;
    Combi() { setName (name, "Init Combi"); t[0].on = 1; }
};

struct DrumInst { int key = 0, sound = -1, tune = 0, level = 90, pan = 0, decay = 99; };
struct DrumKit  { DrumInst inst[kKitSlots]; };

struct Global
{
    int masterTune = 0;         // -50..50 cents
    int transpose  = 0;         // -12..12
    int midiCh     = 0;         // 0..15 global channel
    int omni       = 1;         // 1 = program mode listens to all channels
    int polyMode   = 0;         // 0 = 16 osc (authentic), 1 = 32, 2 = 64
    DrumKit kits[kNumKits];
};

// ------------------------------------------------------------------ name tables
inline const std::vector<std::string>& oscModeNames()  { static std::vector<std::string> v { "SINGLE", "DOUBLE", "DRUMS" }; return v; }
inline const std::vector<std::string>& combiTypeNames() { static std::vector<std::string> v { "SINGLE", "LAYER", "SPLIT", "VEL-SW", "MULTI" }; return v; }
inline const std::vector<std::string>& mgWaveNames()   { static std::vector<std::string> v { "TRI", "SAW+", "SAW-", "SQR" }; return v; }

inline const std::vector<std::string>& fxTypeNames()
{
    static std::vector<std::string> v {
        "No Effect", "Hall", "Ensemble Hall", "Concert Hall", "Room", "Large Room", "Live Stage",
        "Wet Plate", "Dry Plate", "Spring Reverb", "Early Reflect 1", "Early Reflect 2", "Early Reflect 3",
        "Stereo Delay", "Ping-Pong Delay", "Dual Delay", "Multi-Tap Dly 1", "Multi-Tap Dly 2", "Multi-Tap Dly 3",
        "Chorus", "Quadrature Chor", "Harmonic Chorus", "Symphonic Ens", "Flanger", "Exciter", "Enhancer",
        "Distortion", "Overdrive", "Phaser 1", "Phaser 2", "Rotary Speaker" };
    return v;
}
inline int numFxTypes() { return (int) fxTypeNames().size(); }

inline const std::vector<std::string>& drumSoundNames()
{
    static std::vector<std::string> v {
        "Kick 1", "Kick 2", "Snare 1", "Snare 2", "Rim Shot", "Side Stick", "Tom Hi", "Tom Mid", "Tom Lo",
        "Closed HH", "Open HH", "Pedal HH", "Crash", "Ride", "Hand Clap", "Cowbell", "Tambourine", "Shaker",
        "Conga Hi", "Conga Lo", "Timbale", "Agogo", "Claves", "Finger Snap" };
    return v;
}
inline int numDrumSounds() { return (int) drumSoundNames().size(); }

inline std::string noteName (int n)
{
    static const char* nm[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    n = clampv (n, 0, 127);
    return std::string (nm[n % 12]) + std::to_string (n / 12 - 1);
}

inline DrumKit defaultKit (int variant)
{
    DrumKit k;
    // key, sound, tune, level, pan
    const int map[][5] {
        { 36, 0, 0, 95, 0 }, { 35, 1, 0, 95, 0 }, { 38, 2, 0, 88, 0 }, { 40, 3, 0, 88, 0 }, { 37, 5, 0, 80, 0 },
        { 39, 14, 0, 85, 5 }, { 42, 9, 0, 70, 15 }, { 44, 11, 0, 65, 15 }, { 46, 10, 0, 70, 15 }, { 41, 8, 0, 85, -20 },
        { 43, 8, 3, 85, -12 }, { 45, 7, 0, 85, -5 }, { 47, 7, 3, 85, 3 }, { 48, 6, 0, 85, 12 }, { 50, 6, 3, 85, 20 },
        { 49, 12, 0, 75, -15 }, { 51, 13, 0, 70, 18 }, { 57, 12, 2, 75, 18 }, { 56, 15, 0, 70, 10 }, { 54, 16, 0, 65, -10 },
        { 70, 17, 0, 60, 10 }, { 62, 18, 0, 80, 10 }, { 63, 18, 2, 80, 12 }, { 64, 19, 0, 80, -10 }, { 65, 20, 0, 80, -15 },
        { 67, 21, 0, 70, 20 }, { 68, 21, -5, 70, 20 }, { 75, 22, 0, 75, -5 }, { 60, 23, 0, 70, 0 }, { 52, 4, 0, 80, 0 } };
    for (int i = 0; i < kKitSlots; ++i)
    {
        auto& d = k.inst[i];
        d.key = map[i][0]; d.sound = map[i][1]; d.tune = map[i][2]; d.level = map[i][3]; d.pan = map[i][4]; d.decay = 99;
        if (variant == 1) { if (d.sound == 0) d.sound = 1; if (d.sound == 2) d.sound = 3; d.tune += (d.sound >= 6 && d.sound <= 8) ? -2 : 0; }
        if (variant == 2) { d.tune -= 3; d.decay = 70; }
        if (variant == 3) { d.tune += 3; if (d.sound == 14) d.level = 99; }
    }
    return k;
}
} // namespace m1

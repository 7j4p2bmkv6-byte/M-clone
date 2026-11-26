// M-1010 - factory bank: original programs and combinations in the style/categories of the M1 preset bank
#pragma once
#include "M1Types.h"
#include "M1Waves.h"

namespace m1
{
inline int msIndex (const char* name)
{
    const auto& t = msTable();
    for (int i = 0; i < (int) t.size(); ++i) if (std::string (t[(size_t) i].name) == name) return i;
    return 0;
}

namespace fac
{
inline void pad (OscParams& o, int at = 45, int rt = 50) { o.aEG = { at, 60, 99, 70, 90, rt }; o.vdaVel = 25; }
inline void sustain (OscParams& o, int rt = 25)        { o.aEG = { 0, 40, 99, 50, 99, rt }; }
inline void decay (OscParams& o, int dt = 60, int sl = 0, int rt = 35) { o.aEG = { 0, dt, 70, dt + 10, sl, rt }; o.vdaVel = 55; }
inline void filt (OscParams& o, int cut, int egInt, int at, int dt, int sl, int vel = 30, int kbd = 30)
{
    o.cutoff = cut; o.vdfEgInt = egInt; o.vdfVel = vel; o.vdfKbd = kbd;
    o.fEG = { 0, at, 99, dt, 60, dt + 10, sl, 40, 0 };
}
inline void fx (Program& p, int t1, int a, int b, int c, int bal1, int t2 = 0, int d = 50, int e = 40, int f = 20, int bal2 = 25)
{
    p.fx.type1 = t1; p.fx.p1[0] = a; p.fx.p1[1] = b; p.fx.p1[2] = c; p.fx.bal1 = bal1;
    p.fx.type2 = t2; p.fx.p2[0] = d; p.fx.p2[1] = e; p.fx.p2[2] = f; p.fx.bal2 = bal2;
}
inline Program single (const char* name, const char* ms)
{
    Program p; setName (p.name, name); p.oscMode = 0; p.osc[0].ms = msIndex (ms); p.osc[1].ms = p.osc[0].ms; return p;
}
inline Program dbl (const char* name, const char* ms1, const char* ms2, int detune = 6)
{
    Program p = single (name, ms1); p.oscMode = 1; p.osc[1].ms = msIndex (ms2); p.detune = detune;
    p.osc[0].pan = -15; p.osc[1].pan = 15; return p;
}
inline Program drums (const char* name, int kit)
{
    Program p; setName (p.name, name); p.oscMode = 2; p.osc[0].ms = kit;
    p.osc[0].aEG = { 0, 0, 99, 0, 99, 20 }; p.osc[0].vdaVel = 60; p.osc[0].cutoff = 99;
    fx (p, 4, 30, 40, 10, 15); return p;
}
} // namespace fac

inline void loadFactory (Program* P, Combi* C)
{
    using namespace fac;
    for (int i = 0; i < kNumPrograms; ++i) { P[i] = Program(); setName (P[i].name, "Init " + std::to_string (i)); fac::sustain (P[i].osc[0]); }
    for (int i = 0; i < kNumCombis; ++i)   { C[i] = Combi();   setName (C[i].name, "Init " + std::to_string (i)); }
    int n = 0;
    auto add = [&] (const Program& p) { if (n < kNumPrograms) P[n++] = p; };

    { auto p = dbl ("Cosmos Pad", "Lore", "Strings", 8); pad (p.osc[0], 55, 60); pad (p.osc[1], 40, 60); filt (p.osc[0], 55, 35, 60, 70, 40); filt (p.osc[1], 70, 20, 40, 60, 50);
      p.vInt = 8; p.osc[1].octave = 0; fx (p, 2, 70, 30, 30, 40, 19, 25, 40, 30, 30); add (p); }                                     // 00
    { auto p = dbl ("HousePiano", "A.Piano", "A.Piano", 0); p.interval = 12; p.osc[1].level = 70; decay (p.osc[0], 70, 0, 30); decay (p.osc[1], 60, 0, 30);
      filt (p.osc[0], 80, 25, 0, 50, 30, 40); filt (p.osc[1], 75, 25, 0, 45, 30, 40); fx (p, 5, 35, 40, 10, 22, 19, 20, 30, 20, 18); add (p); } // 01
    { auto p = single ("HouseOrgan", "Organ2"); p.osc[0].aEG = { 0, 38, 30, 45, 0, 12 }; filt (p.osc[0], 80, 20, 0, 30, 20, 20);
      fx (p, 4, 30, 40, 10, 20, 0); add (p); }                                                                                       // 02
    { auto p = dbl ("Strings A", "Strings", "Strings", 10); pad (p.osc[0], 40, 45); pad (p.osc[1], 42, 45); filt (p.osc[0], 70, 20, 50, 60, 50); filt (p.osc[1], 65, 20, 50, 60, 50);
      p.vInt = 6; p.vDelay = 50; fx (p, 3, 60, 40, 30, 35, 22, 30, 40, 20, 25); add (p); }                                             // 03
    { auto p = dbl ("BrassSect", "Brass1", "Brass2", 7); sustain (p.osc[0], 20); sustain (p.osc[1], 20); p.osc[0].aEG.at = 12; p.osc[1].aEG.at = 15;
      filt (p.osc[0], 50, 45, 25, 50, 40, 45); filt (p.osc[1], 50, 45, 25, 50, 40, 45); p.pSL = -20; p.pAT = 20; p.osc[0].pegInt = 15; p.osc[1].pegInt = 15;
      fx (p, 1, 45, 40, 20, 25); add (p); }                                                                                          // 04
    { auto p = single ("Fretless", "Fretless"); sustain (p.osc[0], 20); filt (p.osc[0], 50, 30, 5, 55, 30, 40, 10); p.vInt = 10; p.vDelay = 55;
      p.osc[0].octave = -1; fx (p, 19, 20, 30, 20, 25, 4, 25, 40, 10, 12); add (p); }                                               // 05
    { auto p = single ("Slap Bass", "Slap Bass"); decay (p.osc[0], 65, 20, 20); filt (p.osc[0], 65, 30, 0, 40, 30, 50); p.osc[0].octave = -1; fx (p, 25, 40, 40, 30, 40); add (p); } // 06
    { auto p = dbl ("SynthBass", "SynthBass1", "SynthBass2", 5); p.osc[0].octave = -1; p.osc[1].octave = -1; decay (p.osc[0], 55, 50, 15); decay (p.osc[1], 55, 50, 15);
      filt (p.osc[0], 30, 60, 0, 35, 25, 50, 20); filt (p.osc[1], 30, 55, 0, 35, 25, 50, 20); p.osc[0].pan = 0; p.osc[1].pan = 0; fx (p, 27, 20, 50, 40, 15); add (p); } // 07
    { auto p = single ("E.Piano DX", "E.Piano1"); decay (p.osc[0], 72, 0, 35); filt (p.osc[0], 90, 0, 0, 40, 50, 20); fx (p, 19, 30, 35, 20, 35, 4, 35, 40, 10, 15); add (p); } // 08
    { auto p = single ("Vibraphone", "Vibes"); decay (p.osc[0], 75, 0, 50); p.osc[0].cutoff = 90; fx (p, 30, 60, 40, 0, 0, 1, 50, 40, 20, 25); p.fx.type1 = 0; p.vInt = 0; p.fWave = 0; add (p); } // 09
    { auto p = single ("Kalimba", "Kalimba"); decay (p.osc[0], 60, 0, 40); p.osc[0].cutoff = 95; fx (p, 14, 40, 35, 20, 22, 4, 30, 40, 10, 18); add (p); } // 10
    { auto p = single ("Pan Flute", "Pan Flute"); sustain (p.osc[0], 25); p.osc[0].aEG.at = 8; p.vInt = 10; p.vDelay = 45; filt (p.osc[0], 70, 15, 10, 50, 40, 30); fx (p, 1, 55, 40, 20, 35); add (p); } // 11
    { auto p = dbl ("Choir Ahh", "Choir", "Voices", 8); pad (p.osc[0], 40, 50); pad (p.osc[1], 50, 55); p.vInt = 6; fx (p, 3, 70, 40, 20, 40, 22, 20, 30, 20, 20); add (p); } // 12
    { auto p = dbl ("Bell Pad", "Bell", "Strings", 6); decay (p.osc[0], 80, 20, 60); pad (p.osc[1], 50, 60); p.osc[0].level = 80; fx (p, 2, 70, 40, 30, 40, 13, 40, 40, 30, 20); add (p); } // 13
    { auto p = single ("Lore Wave", "Lore"); pad (p.osc[0], 30, 50); filt (p.osc[0], 45, 50, 60, 80, 30, 20); p.fInt = 25; p.fFreq = 25; fx (p, 1, 60, 40, 20, 35, 20, 25, 50, 30, 30); add (p); } // 14
    { auto p = single ("Pick Bass", "Pick Bass"); decay (p.osc[0], 65, 30, 15); p.osc[0].octave = -1; filt (p.osc[0], 55, 35, 0, 40, 30, 50); fx (p, 4, 20, 40, 10, 10); add (p); } // 15
    { auto p = single ("Nylon Gtr", "Guitar1"); decay (p.osc[0], 70, 0, 30); filt (p.osc[0], 70, 25, 0, 45, 30, 45); fx (p, 4, 40, 40, 10, 25); add (p); } // 16
    { auto p = dbl ("SitarDrone", "Sitar1", "Sitar2", 3); decay (p.osc[0], 80, 20, 40); decay (p.osc[1], 80, 20, 40); fx (p, 7, 50, 30, 10, 30); add (p); } // 17
    { auto p = single ("Flute", "Flute"); sustain (p.osc[0], 20); p.osc[0].aEG.at = 10; p.vInt = 12; p.vDelay = 55; fx (p, 5, 45, 40, 20, 25); add (p); } // 18
    { auto p = single ("Tenor Sax", "Tenor Sax"); sustain (p.osc[0], 18); p.osc[0].aEG.at = 6; filt (p.osc[0], 55, 40, 10, 50, 50, 50); p.vInt = 10; p.vDelay = 50; p.pSL = -15; p.pAT = 15; p.osc[0].pegInt = 12; fx (p, 6, 40, 40, 20, 22); add (p); } // 19
    { auto p = single ("Trumpet", "Trumpet"); sustain (p.osc[0], 18); p.osc[0].aEG.at = 8; filt (p.osc[0], 55, 40, 15, 50, 55, 50); p.vInt = 10; p.vDelay = 60; fx (p, 1, 45, 40, 20, 25); add (p); } // 20
    { auto p = single ("Harpsi", "Harpsichord"); decay (p.osc[0], 70, 0, 20); p.osc[0].vdaVel = 10; fx (p, 4, 40, 30, 10, 20); add (p); } // 21
    { auto p = single ("Clavinet", "Clav"); decay (p.osc[0], 55, 0, 10); filt (p.osc[0], 70, 30, 0, 30, 30, 60); fx (p, 28, 30, 40, 30, 30); add (p); } // 22
    { auto p = single ("Marimba", "Marimba"); decay (p.osc[0], 50, 0, 30); fx (p, 4, 40, 40, 10, 22); add (p); } // 23
    { auto p = single ("Tubular", "Tubular"); decay (p.osc[0], 85, 0, 60); fx (p, 3, 70, 40, 20, 35); add (p); } // 24
    { auto p = dbl ("Glass Pad", "Digital 3", "Bell Ring", 9); pad (p.osc[0], 30, 55); decay (p.osc[1], 85, 30, 60); p.osc[1].level = 70; filt (p.osc[0], 60, 30, 40, 70, 40); fx (p, 2, 70, 30, 30, 40, 20, 20, 40, 30, 25); add (p); } // 25
    { auto p = single ("Square Ld", "Square"); sustain (p.osc[0], 15); filt (p.osc[0], 60, 30, 0, 40, 50, 30); p.vInt = 12; p.vDelay = 50; p.bendRange = 12; fx (p, 14, 35, 35, 20, 22); add (p); } // 26
    { auto p = dbl ("Saw Lead", "Saw", "Saw", 12); sustain (p.osc[0], 15); sustain (p.osc[1], 15); filt (p.osc[0], 55, 40, 0, 45, 50, 40); filt (p.osc[1], 55, 40, 0, 45, 50, 40); p.vInt = 10; p.vDelay = 50; fx (p, 13, 40, 30, 20, 20, 1, 40, 40, 20, 18); add (p); } // 27
    { auto p = single ("Pulse Pad", "Pulse 25%"); pad (p.osc[0], 35, 45); p.fInt = 30; p.fFreq = 30; filt (p.osc[0], 45, 20, 30, 60, 40); fx (p, 20, 30, 50, 30, 40, 1, 50, 40, 20, 25); add (p); } // 28
    { auto p = single ("Orch Hit", "Orch Hit"); decay (p.osc[0], 50, 0, 30); fx (p, 3, 55, 40, 20, 35); add (p); } // 29
    { auto p = dbl ("BreathPad", "Breath", "Voice Wave", 5); pad (p.osc[0], 60, 60); pad (p.osc[1], 50, 60); p.osc[0].level = 55; fx (p, 1, 70, 40, 30, 45, 22, 20, 40, 20, 20); add (p); } // 30
    { auto p = single ("Wind Bells", "Wind Bells"); decay (p.osc[0], 85, 0, 70); fx (p, 2, 75, 30, 30, 45, 14, 50, 40, 20, 25); add (p); } // 31
    { auto p = single ("Magic Orgn", "Magic Organ"); sustain (p.osc[0], 15); fx (p, 30, 70, 50, 0, 70, 4, 30, 40, 10, 15); add (p); } // 32
    { auto p = single ("Koto", "Koto Trem"); decay (p.osc[0], 70, 0, 35); fx (p, 7, 50, 30, 10, 25); add (p); } // 33
    { auto p = single ("Pizz Str", "Pizzicato"); decay (p.osc[0], 45, 0, 25); fx (p, 3, 55, 40, 20, 30); add (p); } // 34
    { auto p = dbl ("Fat Bass", "SynthBass2", "Saw", 10); p.osc[0].octave = -1; p.osc[1].octave = -1; decay (p.osc[0], 60, 60, 15); decay (p.osc[1], 60, 60, 15);
      filt (p.osc[0], 25, 55, 0, 40, 30, 50, 20); filt (p.osc[1], 25, 55, 0, 40, 30, 50, 20); p.osc[0].pan = 0; p.osc[1].pan = 0; p.fx.type1 = 0; add (p); } // 35
    add (drums ("Drums Std", 0));    // 36
    add (drums ("Drums Tight", 1));  // 37
    { auto p = drums ("Drums Room", 2); fx (p, 5, 40, 40, 10, 30); add (p); } // 38
    add (drums ("Percussion", 3));   // 39
    { auto p = dbl ("E.Pno+Vib", "E.Piano2", "Vibes", 4); decay (p.osc[0], 70, 0, 35); decay (p.osc[1], 70, 0, 40); p.osc[1].level = 60; fx (p, 19, 30, 35, 20, 30, 1, 50, 40, 20, 22); add (p); } // 40
    { auto p = dbl ("Pno+Str", "A.Piano", "Strings", 6); decay (p.osc[0], 70, 0, 35); pad (p.osc[1], 40, 45); p.osc[1].level = 70; fx (p, 3, 60, 40, 20, 30); add (p); } // 41
    { auto p = single ("Tuba", "Tuba"); sustain (p.osc[0], 15); p.osc[0].octave = -1; p.osc[0].aEG.at = 10; fx (p, 4, 30, 40, 10, 15); add (p); } // 42
    { auto p = single ("Clarinet", "Clarinet"); sustain (p.osc[0], 18); p.osc[0].aEG.at = 8; p.vInt = 8; p.vDelay = 55; fx (p, 5, 40, 40, 20, 22); add (p); } // 43
    { auto p = single ("Bottle Blw", "Bottle"); sustain (p.osc[0], 25); p.osc[0].aEG.at = 12; fx (p, 1, 55, 40, 20, 30); add (p); } // 44
    { auto p = single ("Syn Mallet", "Syn Mallet"); decay (p.osc[0], 55, 0, 30); fx (p, 14, 40, 40, 20, 25, 4, 30, 40, 10, 15); add (p); } // 45
    { auto p = single ("Ping Synth", "Ping Wave"); decay (p.osc[0], 50, 40, 25); filt (p.osc[0], 55, 40, 0, 40, 30, 40); fx (p, 13, 35, 40, 20, 25); add (p); } // 46
    { auto p = dbl ("Digi Bell", "Digital 1", "Glocken", 5); decay (p.osc[0], 75, 30, 50); decay (p.osc[1], 75, 0, 50); fx (p, 2, 60, 40, 30, 35); add (p); } // 47
    { auto p = single ("Mute Trpt", "Mute TP"); sustain (p.osc[0], 15); p.osc[0].aEG.at = 6; p.vInt = 8; p.vDelay = 55; fx (p, 4, 40, 40, 10, 20); add (p); } // 48
    { auto p = single ("E.Guitar", "E.Guitar"); decay (p.osc[0], 80, 50, 25); fx (p, 27, 50, 40, 40, 70, 13, 30, 30, 20, 18); add (p); } // 49

    // ---- combinations
    int c = 0;
    auto timbre = [] (Combi& m, int t, int prog, int lvl = 99, int lo = 0, int hi = 127, int vlo = 1, int vhi = 127, int tr = 0, int ch = 0, int pan = 0)
    {
        auto& x = m.t[t]; x.on = 1; x.prog = prog; x.level = lvl; x.keyLo = lo; x.keyHi = hi; x.velLo = vlo; x.velHi = vhi; x.transpose = tr; x.midiCh = ch; x.pan = pan;
    };
    auto cfx = [] (Combi& m, int t1, int a, int b, int cc, int bal1, int t2 = 0, int d = 50, int e = 40, int f = 20, int bal2 = 25)
    {
        m.fx.type1 = t1; m.fx.p1[0] = a; m.fx.p1[1] = b; m.fx.p1[2] = cc; m.fx.bal1 = bal1;
        m.fx.type2 = t2; m.fx.p2[0] = d; m.fx.p2[1] = e; m.fx.p2[2] = f; m.fx.bal2 = bal2;
    };
    auto newC = [&] (const char* name, int type) -> Combi& { Combi& m = C[c++]; m = Combi(); m.t[0].on = 0; setName (m.name, name); m.type = type; return m; };

    { auto& m = newC ("Piano+Str", 1); timbre (m, 0, 1); timbre (m, 1, 3, 70); cfx (m, 3, 60, 40, 20, 30); }
    { auto& m = newC ("Bass/Piano", 2); timbre (m, 0, 15, 99, 0, 53); timbre (m, 1, 1, 90, 54, 127); cfx (m, 5, 40, 40, 10, 22); }
    { auto& m = newC ("Choir+Bell", 1); timbre (m, 0, 12, 90); timbre (m, 1, 13, 70); cfx (m, 3, 70, 40, 20, 40, 22, 20, 30, 20, 20); }
    { auto& m = newC ("Brass+Str", 1); timbre (m, 0, 4, 90); timbre (m, 1, 3, 75); cfx (m, 1, 55, 40, 20, 30); }
    { auto& m = newC ("EP/Vib VSw", 3); timbre (m, 0, 8, 99, 0, 127, 1, 90); timbre (m, 1, 9, 99, 0, 127, 91, 127); cfx (m, 19, 30, 35, 20, 30, 1, 50, 40, 20, 22); }
    { auto& m = newC ("Multi Song", 4); timbre (m, 0, 1, 90, 0, 127, 1, 127, 0, 1); timbre (m, 1, 7, 95, 0, 127, 1, 127, 0, 2); timbre (m, 2, 3, 75, 0, 127, 1, 127, 0, 3);
      timbre (m, 3, 4, 80, 0, 127, 1, 127, 0, 4); timbre (m, 4, 2, 80, 0, 127, 1, 127, 0, 5); timbre (m, 5, 0, 70, 0, 127, 1, 127, 0, 6); timbre (m, 6, 26, 75, 0, 127, 1, 127, 0, 7);
      timbre (m, 7, 36, 99, 0, 127, 1, 127, 0, 10); cfx (m, 5, 40, 40, 10, 18); }
    { auto& m = newC ("Fretls/Pad", 2); timbre (m, 0, 5, 99, 0, 52); timbre (m, 1, 0, 80, 53, 127); cfx (m, 2, 65, 40, 30, 35); }
    { auto& m = newC ("Pan+Choir", 1); timbre (m, 0, 11, 90); timbre (m, 1, 12, 60); cfx (m, 3, 70, 40, 20, 40); }
    { auto& m = newC ("Lore+Bells", 1); timbre (m, 0, 14, 85); timbre (m, 1, 31, 70, 0, 127, 1, 127, 12); cfx (m, 2, 75, 30, 30, 45, 14, 50, 40, 20, 20); }
    { auto& m = newC ("Sax/Piano", 2); timbre (m, 0, 1, 90, 0, 59); timbre (m, 1, 19, 95, 60, 127); cfx (m, 6, 40, 40, 20, 25); }
    { auto& m = newC ("Big Strngs", 1); timbre (m, 0, 3, 90); timbre (m, 1, 3, 80, 0, 127, 1, 127, -12); timbre (m, 2, 34, 50); cfx (m, 3, 70, 40, 30, 40, 22, 30, 40, 20, 25); }
    { auto& m = newC ("Orgn/Bass", 2); timbre (m, 0, 35, 99, 0, 47); timbre (m, 1, 2, 90, 48, 127); cfx (m, 4, 30, 40, 10, 18); }
    { auto& m = newC ("Glass+Pno", 1); timbre (m, 0, 25, 75); timbre (m, 1, 1, 90); cfx (m, 2, 65, 40, 30, 35); }
    { auto& m = newC ("Mallet Trio", 1); timbre (m, 0, 10, 90); timbre (m, 1, 23, 75, 0, 127, 1, 127, -12); timbre (m, 2, 45, 60, 0, 127, 1, 127, 12); cfx (m, 14, 40, 35, 20, 22, 4, 30, 40, 10, 18); }
    { auto& m = newC ("Drums/Bass", 2); timbre (m, 0, 36, 99, 0, 59); timbre (m, 1, 7, 95, 60, 127, 1, 127, -24); cfx (m, 4, 30, 40, 10, 15); }
    { auto& m = newC ("Cosmos+Pno", 1); timbre (m, 0, 0, 80); timbre (m, 1, 1, 90); cfx (m, 2, 70, 30, 30, 40); }
    { auto& m = newC ("Sitar Pad", 1); timbre (m, 0, 17, 85); timbre (m, 1, 30, 70); cfx (m, 7, 55, 30, 10, 35); }
    { auto& m = newC ("Lead Stack", 1); timbre (m, 0, 27, 90); timbre (m, 1, 26, 70, 0, 127, 1, 127, 12); cfx (m, 13, 40, 30, 20, 22, 1, 40, 40, 20, 18); }
    { auto& m = newC ("Pizz+Flute", 1); timbre (m, 0, 34, 90); timbre (m, 1, 18, 70, 0, 127, 1, 127, 12); cfx (m, 3, 60, 40, 20, 30); }
    { auto& m = newC ("HouseStack", 1); timbre (m, 0, 1, 95); timbre (m, 1, 2, 70); cfx (m, 5, 35, 40, 10, 20, 19, 20, 30, 20, 15); }
}
} // namespace m1

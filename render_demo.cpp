// Renders a demo of the factory sounds: g++ -O2 -std=c++17 -I../Source render_demo.cpp
#include "m1/M1Engine.h"
#include "m1/M1Factory.h"
#include <cstdio>
using namespace m1;
static std::vector<float> L, R;
static Engine e;
static void run (double secs) { int n = (int) (secs * 44100); float l[256], r[256]; for (int i = 0; i < n; i += 256) { int m = std::min (256, n - i); e.render (l, r, m); for (int k = 0; k < m; ++k) { L.push_back (l[k]); R.push_back (r[k]); } } }
struct Ev { double t; int ch, note, vel; double dur; };
static void play (std::vector<Ev> ev, double total)
{
    std::vector<std::pair<double, Ev>> q;   // (time, event) with vel 0 = off
    for (auto& x : ev) { q.push_back ({ x.t, x }); Ev o = x; o.vel = 0; q.push_back ({ x.t + x.dur, o }); }
    std::stable_sort (q.begin(), q.end(), [] (auto& a, auto& b) { return a.first < b.first; });
    double now = 0;
    for (auto& [t, x] : q) { if (t > now) { run (t - now); now = t; } if (x.vel) e.noteOn (x.ch, x.note, x.vel); else e.noteOff (x.ch, x.note); }
    if (total > now) run (total - now);
}
static void prog (int p, std::vector<Ev> ev, double total) { e.setMode (Engine::PROG); e.selectProgram (0, p); play (ev, total); run (0.3); }
static std::vector<Ev> chord (double t, std::initializer_list<int> ns, double d, int v = 100) { std::vector<Ev> r; for (int n : ns) r.push_back ({ t, 0, n, v, d }); return r; }
static void cat (std::vector<Ev>& a, const std::vector<Ev>& b) { a.insert (a.end(), b.begin(), b.end()); }
int main()
{
    e.prepare (44100); loadFactory (e.progs[0], e.combis[0]);
    const double b = 60.0 / 122;   // beat
    // 1. House groove: Multi Song combi (piano ch1, bass ch2, organ ch5, drums ch10)
    {
        e.setMode (Engine::COMBI); e.selectCombi (0, 5);
        std::vector<Ev> ev;
        const int chords[4][3] { { 69, 72, 76 }, { 67, 71, 74 }, { 65, 69, 72 }, { 67, 71, 74 } };
        const int bass[4] { 45, 43, 41, 43 };
        for (int bar = 0; bar < 8; ++bar)
        {
            double t0 = bar * 4 * b; int c = bar % 4;
            for (int k = 0; k < 4; ++k) { ev.push_back ({ t0 + k * b, 9, 36, 115, 0.1 }); ev.push_back ({ t0 + k * b + b / 2, 9, 46, 80, 0.1 }); if (bar >= 2) ev.push_back ({ t0 + k * b + b / 4, 9, 42, 60, 0.05 }); }
            if (bar >= 1) { ev.push_back ({ t0 + b, 9, 39, 100, 0.1 }); ev.push_back ({ t0 + 3 * b, 9, 39, 100, 0.1 }); }
            for (double off : { 0.5, 1.5, 2.25, 3.0 }) for (int n : chords[c]) ev.push_back ({ t0 + off * b, 0, n, 105, b * 0.35 });
            for (double off : { 0.0, 0.75, 1.5, 2.5, 3.5 }) ev.push_back ({ t0 + off * b, 1, bass[c], 110, b * 0.4 });
            if (bar >= 4) for (int n : chords[c]) ev.push_back ({ t0, 5, n - 12, 70, 4 * b * 0.95 });
        }
        play (ev, 8 * 4 * b + 1.5);
    }
    // 2. Showcase of programs
    prog (0,  chord (0, { 48, 55, 60, 64, 67 }, 3.5, 90), 5.0);             // Cosmos Pad
    { std::vector<Ev> v; int mel[] { 72, 74, 76, 79, 76, 74, 72, 67 }; for (int i = 0; i < 8; ++i) v.push_back ({ i * 0.3, 0, mel[i], 100, 0.28 }); prog (11, v, 3.2); }  // Pan Flute
    prog (12, chord (0, { 53, 57, 60, 65 }, 3.0, 90), 4.5);                  // Choir
    { std::vector<Ev> v; for (int i = 0; i < 8; ++i) v.push_back ({ i * 0.22, 0, 60 + (i * 7) % 24, 100, 0.5 }); prog (10, v, 3.0); }  // Kalimba
    prog (13, chord (0, { 60, 64, 67, 71 }, 3.0, 100), 4.5);                 // Bell pad
    { std::vector<Ev> v; int bl[] { 36, 36, 48, 36, 39, 41, 43, 46 }; for (int i = 0; i < 16; ++i) v.push_back ({ i * 0.2, 0, bl[i % 8], 110, 0.17 }); prog (6, v, 3.6); }  // Slap
    { std::vector<Ev> v = chord (0, { 60, 64, 67 }, 0.9); cat (v, chord (1.0, { 62, 65, 69 }, 0.9)); cat (v, chord (2.0, { 59, 62, 67 }, 1.5)); prog (4, v, 4.0); }  // Brass
    { std::vector<Ev> v; int m[] { 64, 67, 69, 71, 74, 71, 69, 67 }; for (int i = 0; i < 8; ++i) v.push_back ({ i * 0.35, 0, m[i], 95, 0.33 }); prog (19, v, 3.4); }  // Sax
    prog (3, chord (0, { 43, 50, 59, 62, 67 }, 3.0, 85), 4.5);               // Strings
    { std::vector<Ev> v = chord (0, { 57, 60, 64 }, 1.4, 90); cat (v, chord (1.5, { 55, 59, 62 }, 1.8, 90)); prog (8, v, 4.0); }  // E.Piano
    { std::vector<Ev> v; for (int i = 0; i < 12; ++i) v.push_back ({ i * 0.18, 0, 48 + (i % 3) * 5 + (i / 6) * 12, 100, 0.16 }); prog (22, v, 2.8); }  // Clav
    prog (25, chord (0, { 62, 66, 69, 73 }, 3.0, 90), 5.0);                   // Glass
    { std::vector<Ev> v; int m[] { 60, 63, 65, 67, 70, 72 }; for (int i = 0; i < 12; ++i) v.push_back ({ i * 0.16, 0, m[i % 6] + (i >= 6 ? 12 : 0), 100, 0.14 }); prog (27, v, 2.8); }  // Saw lead
    prog (29, chord (0, { 48, 55, 60, 64 }, 0.4, 120), 2.0);                  // Orch hit
    // 3. combis
    e.setMode (Engine::COMBI); e.selectCombi (0, 0); play (chord (0, { 48, 60, 64, 67, 72 }, 3.0, 95), 4.5);
    e.selectCombi (0, 8); play (chord (0, { 50, 57, 62, 65, 69 }, 3.5, 95), 5.5);
    e.selectCombi (0, 13); { std::vector<Ev> v; int m[] { 72, 76, 79, 84, 79, 76 }; for (int i = 0; i < 12; ++i) v.push_back ({ i * 0.2, 0, m[i % 6] - (i / 6) * 5, 100, 0.4 }); play (v, 4.0); }
    run (1.0);
    FILE* f = std::fopen ("demo.raw", "wb");
    float pk = 0; for (size_t i = 0; i < L.size(); ++i) pk = std::max (pk, std::max (std::fabs (L[i]), std::fabs (R[i])));
    for (size_t i = 0; i < L.size(); ++i) { float s[2] { L[i] * 0.9f / pk, R[i] * 0.9f / pk }; std::fwrite (s, 4, 2, f); }
    std::fclose (f); std::printf ("%.1f s, peak %.2f\n", L.size() / 44100.0, pk);
}

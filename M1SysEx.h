// M-1010 - Korg M1 style System Exclusive import / export
// Header: F0 42 3n 19 <func> ... F7, data packed Korg 7-bit style (1 MSB byte + 7 data bytes, LSB-first bit order).
// Functions handled: 40 program param dump, 4C all programs, 49 combi param dump, 4D all combis, 50 all data.
// NOTE: the byte map inside each record is the M-1010's best reading of the M1 layout; it is checked for
// round-trip safety, and record alignment is detected from the program/combi names, so foreign files load
// safely even where an individual parameter position is off.
#pragma once
#include "M1Types.h"
#include <functional>

namespace m1
{
constexpr int kProgBytes  = 143;
constexpr int kCombiBytes = 124;

namespace sysex
{
inline std::vector<uint8_t> decode7 (const uint8_t* in, size_t n)
{
    std::vector<uint8_t> out; out.reserve (n);
    for (size_t i = 0; i < n; i += 8)
    {
        const uint8_t msb = in[i];
        for (size_t j = 1; j < 8 && i + j < n; ++j)
            out.push_back ((uint8_t) ((in[i + j] & 0x7F) | (((msb >> (j - 1)) & 1) << 7)));
    }
    return out;
}
inline std::vector<uint8_t> encode7 (const std::vector<uint8_t>& in)
{
    std::vector<uint8_t> out;
    for (size_t i = 0; i < in.size(); i += 7)
    {
        uint8_t msb = 0; std::vector<uint8_t> grp;
        for (size_t j = 0; j < 7 && i + j < in.size(); ++j) { msb |= (uint8_t) (((in[i + j] >> 7) & 1) << j); grp.push_back (in[i + j] & 0x7F); }
        out.push_back (msb); out.insert (out.end(), grp.begin(), grp.end());
    }
    return out;
}

// --------------------------------------------------------------- record maps
struct Codec
{
    std::vector<uint8_t>* buf; size_t pos; bool writing;
    void f (int& v, int lo, int hi)
    {
        if (pos >= buf->size()) { ++pos; return; }
        if (writing) (*buf)[pos] = (uint8_t) (int8_t) clampv (v, lo, hi);
        else { int x = lo < 0 ? (int) (int8_t) (*buf)[pos] : (int) (*buf)[pos]; v = clampv (x, lo, hi); }
        ++pos;
    }
    void name (char* nm)
    {
        for (int i = 0; i < kNameLen; ++i, ++pos)
        {
            if (pos >= buf->size()) continue;
            if (writing) (*buf)[pos] = (uint8_t) nm[i];
            else { char c = (char) (*buf)[pos]; nm[i] = (c >= 32 && c < 127) ? c : ' '; }
        }
        nm[kNameLen] = 0;
    }
};

inline void fxMap (Codec& c, FxParams& x)
{
    const int nt = numFxTypes() - 1;
    c.f (x.type1, 0, nt); c.f (x.type2, 0, nt);
    for (int i = 0; i < 3; ++i) c.f (x.p1[i], 0, 99);
    for (int i = 0; i < 3; ++i) c.f (x.p2[i], 0, 99);
    c.f (x.bal1, 0, 99); c.f (x.bal2, 0, 99); c.f (x.parallel, 0, 1);
}

inline void fEGMap (Codec& c, FiltEG& e)
{
    c.f (e.il, -99, 99); c.f (e.at, 0, 99); c.f (e.al, -99, 99); c.f (e.dt, 0, 99); c.f (e.bp, -99, 99);
    c.f (e.st, 0, 99); c.f (e.sl, -99, 99); c.f (e.rt, 0, 99); c.f (e.rl, -99, 99);
}
inline void aEGMap (Codec& c, AmpEG& e) { c.f (e.at, 0, 99); c.f (e.dt, 0, 99); c.f (e.bp, 0, 99); c.f (e.st, 0, 99); c.f (e.sl, 0, 99); c.f (e.rt, 0, 99); }

inline void programMap (Codec& c, Program& p)
{
    const int nms = numMultisounds() - 1;
    c.name (p.name);
    c.f (p.oscMode, 0, 2);
    for (int o = 0; o < 2; ++o) { c.f (p.osc[o].ms, 0, nms); c.f (p.osc[o].level, 0, 99); c.f (p.osc[o].octave, -1, 1); }
    c.f (p.interval, -12, 12); c.f (p.detune, -50, 50);
    c.f (p.pSL, -99, 99); c.f (p.pAT, 0, 99); c.f (p.pRT, 0, 99); c.f (p.pRL, -99, 99);
    c.f (p.osc[0].pegInt, -99, 99); c.f (p.osc[1].pegInt, -99, 99);
    c.f (p.vWave, 0, 3); c.f (p.vFreq, 0, 99); c.f (p.vDelay, 0, 99); c.f (p.vInt, 0, 99); c.f (p.vSync, 0, 1);
    for (int o = 0; o < 2; ++o)
    {
        auto& q = p.osc[o];
        c.f (q.cutoff, 0, 99); c.f (q.vdfKbd, -99, 99); c.f (q.vdfEgInt, 0, 99); c.f (q.vdfVel, -99, 99); fEGMap (c, q.fEG);
    }
    for (int o = 0; o < 2; ++o) { auto& q = p.osc[o]; aEGMap (c, q.aEG); c.f (q.vdaKbd, -99, 99); c.f (q.vdaVel, 0, 99); }
    c.f (p.fWave, 0, 3); c.f (p.fFreq, 0, 99); c.f (p.fDelay, 0, 99); c.f (p.fInt, 0, 99);
    c.f (p.bendRange, 0, 12); c.f (p.jsVdf, 0, 99); c.f (p.jsVib, 0, 99);
    c.f (p.atPitch, -12, 12); c.f (p.atVdf, 0, 99); c.f (p.atVib, 0, 99); c.f (p.atVda, 0, 99);
    fxMap (c, p.fx);
    c.f (p.osc[0].pan, -50, 50); c.f (p.osc[1].pan, -50, 50);
    if (p.oscMode == 2) p.osc[0].ms = clampv (p.osc[0].ms, 0, kNumKits - 1);
}

inline void combiMap (Codec& c, Combi& m)
{
    c.name (m.name);
    c.f (m.type, 0, 4);
    fxMap (c, m.fx);
    for (auto& t : m.t)
    {
        c.f (t.on, 0, 1); c.f (t.prog, 0, 199); c.f (t.level, 0, 99); c.f (t.pan, -50, 50);
        c.f (t.transpose, -24, 24); c.f (t.detune, -50, 50);
        c.f (t.keyLo, 0, 127); c.f (t.keyHi, 0, 127); c.f (t.velLo, 1, 127); c.f (t.velHi, 1, 127); c.f (t.midiCh, 0, 16);
    }
}

inline std::vector<uint8_t> packProgram (const Program& p) { std::vector<uint8_t> b (kProgBytes, 0); Program q = p; Codec c { &b, 0, true }; programMap (c, q); return b; }
inline Program unpackProgram (const uint8_t* d) { std::vector<uint8_t> b (d, d + kProgBytes); Program p; Codec c { &b, 0, false }; programMap (c, p); return p; }
inline std::vector<uint8_t> packCombi (const Combi& m) { std::vector<uint8_t> b (kCombiBytes, 0); Combi q = m; Codec c { &b, 0, true }; combiMap (c, q); return b; }
inline Combi unpackCombi (const uint8_t* d) { std::vector<uint8_t> b (d, d + kCombiBytes); Combi m; Codec c { &b, 0, false }; combiMap (c, m); return m; }

// --------------------------------------------------------------- messages
inline std::vector<uint8_t> message (uint8_t func, const std::vector<uint8_t>& raw, bool bankByte, int ch = 0)
{
    std::vector<uint8_t> m { 0xF0, 0x42, (uint8_t) (0x30 | (ch & 15)), 0x19, func };
    if (bankByte) m.push_back (0x00);
    auto e = encode7 (raw); m.insert (m.end(), e.begin(), e.end()); m.push_back (0xF7);
    return m;
}
inline std::vector<uint8_t> exportProgram (const Program& p) { return message (0x40, packProgram (p), false); }
inline std::vector<uint8_t> exportCombi (const Combi& c)     { return message (0x49, packCombi (c), false); }
inline std::vector<uint8_t> exportAllPrograms (const Program* ps)
{
    std::vector<uint8_t> raw; for (int i = 0; i < kNumPrograms; ++i) { auto b = packProgram (ps[i]); raw.insert (raw.end(), b.begin(), b.end()); }
    return message (0x4C, raw, true);
}
inline std::vector<uint8_t> exportAllCombis (const Combi* cs)
{
    std::vector<uint8_t> raw; for (int i = 0; i < kNumCombis; ++i) { auto b = packCombi (cs[i]); raw.insert (raw.end(), b.begin(), b.end()); }
    return message (0x4D, raw, true);
}

inline bool plausibleName (const uint8_t* d)
{
    int letters = 0;
    for (int i = 0; i < kNameLen; ++i)
    {
        uint8_t c = d[i]; if (c < 32 || c > 126) return false;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) ++letters;
    }
    return letters >= 2;
}
// best offset for a run of `count` records of `stride` bytes; returns score (number of plausible names)
inline int bestOffset (const std::vector<uint8_t>& d, int stride, int count, int& offOut, int maxOff = 400)
{
    int best = -1; offOut = 0;
    for (int o = 0; o <= maxOff && o + kNameLen <= (int) d.size(); ++o)
    {
        int sc = 0;
        for (int k = 0; k < count; ++k) { size_t at = (size_t) (o + k * stride); if (at + (size_t) stride > d.size()) break; sc += plausibleName (&d[at]) ? 1 : 0; }
        if (sc > best) { best = sc; offOut = o; }
    }
    return best;
}

struct ImportResult
{
    std::vector<Program> programs; std::vector<Combi> combis;
    int messages = 0, ignored = 0; std::string log;
};

inline ImportResult parse (const std::vector<uint8_t>& file)
{
    ImportResult r;
    size_t i = 0;
    while (i < file.size())
    {
        if (file[i] != 0xF0) { ++i; continue; }
        size_t j = i + 1; while (j < file.size() && file[j] != 0xF7) ++j;
        if (j >= file.size()) { r.log += "Truncated message ignored. "; break; }
        const uint8_t* m = &file[i]; const size_t len = j - i + 1; i = j + 1;
        if (len < 7 || m[1] != 0x42 || (m[2] & 0xF0) != 0x30 || m[3] != 0x19) { ++r.ignored; continue; }
        ++r.messages;
        const uint8_t func = m[4];
        const uint8_t* body = m + 5; const size_t blen = len - 6;
        auto tryDecode = [&] (int stride, int count, std::vector<uint8_t>& best, int& bestOff) -> int
        {
            int bestScore = -1;
            for (int skip = 0; skip <= 1; ++skip)
            {
                if ((size_t) skip >= blen) continue;
                auto d = decode7 (body + skip, blen - (size_t) skip);
                int off = 0; int sc = bestOffset (d, stride, count, off, count == 1 ? 2 : 400);
                if (sc > bestScore) { bestScore = sc; best = d; bestOff = off; }
            }
            return bestScore;
        };
        auto takePrograms = [&] (const std::vector<uint8_t>& d, int off, int count)
        {
            int n = 0;
            for (int k = 0; k < count; ++k) { size_t at = (size_t) (off + k * kProgBytes); if (at + kProgBytes > d.size()) break; r.programs.push_back (unpackProgram (&d[at])); ++n; }
            return n;
        };
        auto takeCombis = [&] (const std::vector<uint8_t>& d, int off, int count)
        {
            int n = 0;
            for (int k = 0; k < count; ++k) { size_t at = (size_t) (off + k * kCombiBytes); if (at + kCombiBytes > d.size()) break; r.combis.push_back (unpackCombi (&d[at])); ++n; }
            return n;
        };
        std::vector<uint8_t> d; int off = 0;
        switch (func)
        {
            case 0x40: tryDecode (kProgBytes, 1, d, off); r.log += "Program x" + std::to_string (takePrograms (d, off, 1)) + ". "; break;
            case 0x49: tryDecode (kCombiBytes, 1, d, off); r.log += "Combi x" + std::to_string (takeCombis (d, off, 1)) + ". "; break;
            case 0x4C: tryDecode (kProgBytes, 100, d, off); r.log += "All programs x" + std::to_string (takePrograms (d, off, 100)) + ". "; break;
            case 0x4D: tryDecode (kCombiBytes, 100, d, off); r.log += "All combis x" + std::to_string (takeCombis (d, off, 100)) + ". "; break;
            case 0x50:
            {
                auto dd = decode7 (body + 1, blen - 1);
                int po = 0, co = 0;
                const int ps = bestOffset (dd, kProgBytes, 100, po, (int) dd.size());
                // combis: search outside the program block
                std::vector<uint8_t> rest (dd);
                for (int k = 0; k < 100 * kProgBytes && po + k < (int) rest.size(); ++k) rest[(size_t) (po + k)] = 0;
                const int cs = bestOffset (rest, kCombiBytes, 100, co, (int) rest.size());
                int np = ps > 20 ? takePrograms (dd, po, 100) : 0, nc = cs > 20 ? takeCombis (dd, co, 100) : 0;
                r.log += "All data: programs x" + std::to_string (np) + ", combis x" + std::to_string (nc) + ". ";
                break;
            }
            default: ++r.ignored; --r.messages; break;
        }
    }
    if (r.programs.empty() && r.combis.empty()) r.log += "No M1 program or combination data found.";
    return r;
}
} // namespace sysex
} // namespace m1

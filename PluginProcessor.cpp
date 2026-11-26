#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <type_traits>

#if M1010_HAS_LIBRARY
 #include "BinaryData.h"
#endif

static_assert (std::is_trivially_copyable<m1::Program>::value, "Program must be POD");
static_assert (std::is_trivially_copyable<m1::Combi>::value, "Combi must be POD");
static_assert (std::is_trivially_copyable<m1::Global>::value, "Global must be POD");

namespace
{
    struct PendingEvent { int sample; uint8_t b[3]; int len; bool fromSeq; };
    constexpr juce::uint32 kStateMagic = 0x4D31304B;   // "M10K"
    constexpr int kStateVersion = 1;
}

M1010AudioProcessor::M1010AudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    m1::loadFactory (engine.progs[0], engine.combis[0]);
    for (int i = 0; i < m1::kNumPrograms; ++i) m1::setName (engine.progs[1][i].name, "Card " + std::to_string (i));
    for (int i = 0; i < m1::kNumCombis; ++i)   m1::setName (engine.combis[1][i].name, "Card " + std::to_string (i));
    engine.seq.tracks[7].ch = 10;
    engine.selectProgram (0, 1);
}

bool M1010AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void M1010AudioProcessor::prepareToPlay (double sampleRate, int)
{
    const juce::ScopedLock sl (dataLock);
    engine.prepare (sampleRate);
}

void M1010AudioProcessor::applyJoystick()
{
    const float x = joyX.load(), y = joyY.load();
    const int ch = engine.global.midiCh;
    if (x != lastJoyX)
    {
        const int v = juce::jlimit (0, 16383, 8192 + (int) (x * 8191.0f));
        const uint8_t m[3] { (uint8_t) (0xE0 | ch), (uint8_t) (v & 0x7F), (uint8_t) ((v >> 7) & 0x7F) };
        engine.handleMidi (m, 3); lastJoyX = x;
    }
    if (y != lastJoyY)
    {
        const uint8_t up[3]   { (uint8_t) (0xB0 | ch), 1, (uint8_t) juce::jlimit (0, 127, (int) (std::max (0.0f, y) * 127.0f)) };
        const uint8_t down[3] { (uint8_t) (0xB0 | ch), 2, (uint8_t) juce::jlimit (0, 127, (int) (std::max (0.0f, -y) * 127.0f)) };
        engine.handleMidi (up, 3); engine.handleMidi (down, 3); lastJoyY = y;
    }
}

void M1010AudioProcessor::renderSegment (juce::AudioBuffer<float>& buffer, int start, int len)
{
    if (len <= 0) return;
    float* l = buffer.getWritePointer (0, start);
    if (buffer.getNumChannels() > 1)
    {
        float* r = buffer.getWritePointer (1, start);
        engine.render (l, r, len);
    }
    else
    {
        juce::HeapBlock<float> tmp ((size_t) len);
        engine.render (l, tmp.get(), len);
        for (int i = 0; i < len; ++i) l[i] = 0.5f * (l[i] + tmp[i]);
    }
}

void M1010AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    const juce::ScopedTryLock tl (dataLock);
    if (! tl.isLocked()) return;

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    applyJoystick();

    auto& seq = engine.seq;
    double bpm = (double) seq.tempo; bool hostPlaying = false; double hostPpq = 0.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (seq.hostSync) { if (auto b = pos->getBpm()) bpm = *b; }
            hostPlaying = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) hostPpq = *p;
        }
    }
    const double sr = juce::jmax (1.0, getSampleRate());
    const double tps = juce::jmax (1.0, bpm) / 60.0 * m1::Sequencer::ppq / sr;
    const int L = seq.lengthTicks();
    const bool running = seq.playing;
    if (running && seq.hostSync && hostPlaying)
    {
        double p = std::fmod (hostPpq * m1::Sequencer::ppq, (double) L);
        if (p < 0) p += L;
        seq.pos = p;
    }
    if (! running && seqWasPlaying) engine.allNotesOff (false);
    seqWasPlaying = running;

    std::vector<PendingEvent> evs;
    evs.reserve (256);
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int sz = msg.getRawDataSize();
        if (sz < 1 || sz > 3 || msg.isSysEx()) continue;
        PendingEvent e { juce::jlimit (0, n - 1, meta.samplePosition), { 0, 0, 0 }, sz, false };
        for (int i = 0; i < sz; ++i) e.b[i] = msg.getRawData()[i];
        evs.push_back (e);
    }
    if (running)
    {
        const double from = seq.pos, to = seq.pos + n * tps;
        seq.collect (from, to, [&] (double off, int ch, uint8_t st, uint8_t d1, uint8_t d2)
        {
            PendingEvent e { juce::jlimit (0, n - 1, (int) (off / tps)), { (uint8_t) (st | ((ch - 1) & 15)), d1, d2 }, 3, true };
            evs.push_back (e);
        });
    }
    std::stable_sort (evs.begin(), evs.end(), [] (const PendingEvent& a, const PendingEvent& b) { return a.sample < b.sample; });

    int cur = 0;
    for (auto& e : evs)
    {
        if (e.sample > cur) { renderSegment (buffer, cur, e.sample - cur); cur = e.sample; }
        engine.handleMidi (e.b, e.len);
        const int st = e.b[0] & 0xF0;
        if (! e.fromSeq && running && seq.recording && (st == 0x90 || st == 0x80))
        {
            const double save = seq.pos;
            seq.pos = std::fmod (save + e.sample * tps, (double) L);
            seq.record (e.b[0], e.b[1], e.b[2]);
            seq.pos = save;
        }
    }
    if (cur < n) renderSegment (buffer, cur, n - cur);

    if (running)
    {
        seq.pos = std::fmod (seq.pos + n * tps, (double) L);
        beatLed = (int) (seq.pos / m1::Sequencer::ppq) + 1;
    }
    else beatLed = 0;
}

// ---------------------------------------------------------------- sequencer transport
void M1010AudioProcessor::seqStartStop()
{
    const juce::ScopedLock sl (dataLock);
    auto& s = engine.seq;
    s.playing = ! s.playing;
    if (s.playing) s.pos = 0; else s.recording = false;
}
void M1010AudioProcessor::seqToggleRecord()
{
    const juce::ScopedLock sl (dataLock);
    auto& s = engine.seq;
    s.recording = ! s.recording;
    if (s.recording && ! s.playing) { s.playing = true; s.pos = 0; }
}

// ---------------------------------------------------------------- import / export
juce::String M1010AudioProcessor::importData (const juce::MemoryBlock& data, int bank, const juce::String& sourceName)
{
    std::vector<uint8_t> bytes ((const uint8_t*) data.getData(), (const uint8_t*) data.getData() + data.getSize());
    auto r = m1::sysex::parse (bytes);
    if (r.programs.empty() && r.combis.empty()) return sourceName + ": " + juce::String (r.log);

    const juce::ScopedLock sl (dataLock);
    engine.allNotesOff (false);
    bank = juce::jlimit (0, 1, bank);
    juce::String msg = sourceName + ": ";
    if (r.programs.size() == 1)
    {
        const int slot = engine.progBank.load() == bank ? engine.curProg.load() : 0;
        engine.progs[bank][slot] = r.programs[0];
        msg << "program -> " << (bank ? "C" : "I") << juce::String (slot).paddedLeft ('0', 2) << ". ";
    }
    else if (! r.programs.empty())
    {
        const int cnt = juce::jmin ((int) r.programs.size(), m1::kNumPrograms);
        for (int i = 0; i < cnt; ++i) engine.progs[bank][i] = r.programs[(size_t) i];
        msg << cnt << " programs -> " << (bank ? "CARD" : "INT") << ". ";
    }
    auto fixCombi = [bank] (m1::Combi& c) { if (bank == 1) for (auto& t : c.t) if (t.prog < 100) t.prog += 100; };
    if (r.combis.size() == 1)
    {
        const int slot = engine.combiBank.load() == bank ? engine.curCombi.load() : 0;
        engine.combis[bank][slot] = r.combis[0]; fixCombi (engine.combis[bank][slot]);
        msg << "combination -> " << (bank ? "C" : "I") << juce::String (slot).paddedLeft ('0', 2) << ".";
    }
    else if (! r.combis.empty())
    {
        const int cnt = juce::jmin ((int) r.combis.size(), m1::kNumCombis);
        for (int i = 0; i < cnt; ++i) { engine.combis[bank][i] = r.combis[(size_t) i]; fixCombi (engine.combis[bank][i]); }
        msg << cnt << " combinations -> " << (bank ? "CARD" : "INT") << ".";
    }
    return msg;
}

juce::String M1010AudioProcessor::importFile (const juce::File& f, int bank)
{
    if (f.hasFileExtension ("mid;midi")) return importSequence (f);
    if (f.hasFileExtension ("zip"))
    {
        juce::ZipFile zip (f);
        juce::String all;
        int found = 0;
        for (int i = 0; i < zip.getNumEntries(); ++i)
        {
            const auto* entry = zip.getEntry (i);
            if (entry == nullptr || ! entry->filename.endsWithIgnoreCase (".syx")) continue;
            std::unique_ptr<juce::InputStream> in (zip.createStreamForEntry (i));
            if (in == nullptr) continue;
            juce::MemoryBlock mb; in->readIntoMemoryBlock (mb);
            all << importData (mb, bank, entry->filename.fromLastOccurrenceOf ("/", false, false)) << "\n";
            ++found;
        }
        return found ? all.trim() : f.getFileName() + ": no .syx files inside";
    }
    juce::MemoryBlock mb;
    if (! f.loadFileAsData (mb)) return "Could not read " + f.getFileName();
    // also accept hex-text dumps (e.g. "F0 42 30 19 ...")
    if (f.hasFileExtension ("txt"))
    {
        juce::StringArray tok; tok.addTokens (mb.toString(), " \t\r\n,", "");
        juce::MemoryBlock hex;
        for (auto& t : tok) if (t.length() == 2 && t.containsOnly ("0123456789abcdefABCDEF")) { const uint8_t b = (uint8_t) t.getHexValue32(); hex.append (&b, 1); }
        if (hex.getSize() > 8) mb = hex;
    }
    return importData (mb, bank, f.getFileName());
}

bool M1010AudioProcessor::writeFile (const juce::File& f, const std::vector<uint8_t>& bytes)
{
    f.deleteFile();
    return f.replaceWithData (bytes.data(), bytes.size());
}

std::vector<uint8_t> M1010AudioProcessor::exportCurrentProgram() { const juce::ScopedLock sl (dataLock); return m1::sysex::exportProgram (engine.currentProgram()); }
std::vector<uint8_t> M1010AudioProcessor::exportCurrentCombi()   { const juce::ScopedLock sl (dataLock); return m1::sysex::exportCombi (engine.currentCombi()); }
std::vector<uint8_t> M1010AudioProcessor::exportAllPrograms (int bank) { const juce::ScopedLock sl (dataLock); return m1::sysex::exportAllPrograms (engine.progs[juce::jlimit (0, 1, bank)]); }
std::vector<uint8_t> M1010AudioProcessor::exportAllCombis (int bank)
{
    const juce::ScopedLock sl (dataLock);
    m1::Combi tmp[m1::kNumCombis];
    for (int i = 0; i < m1::kNumCombis; ++i) { tmp[i] = engine.combis[juce::jlimit (0, 1, bank)][i]; for (auto& t : tmp[i].t) t.prog %= 100; }
    return m1::sysex::exportAllCombis (tmp);
}
std::vector<uint8_t> M1010AudioProcessor::exportAllData (int bank)
{
    auto a = exportAllPrograms (bank);
    auto b = exportAllCombis (bank);
    a.insert (a.end(), b.begin(), b.end());
    return a;
}

bool M1010AudioProcessor::exportSequence (const juce::File& f)
{
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (m1::Sequencer::ppq);
    const juce::ScopedLock sl (dataLock);
    const auto& s = engine.seq;
    juce::MidiMessageSequence tempoTrack;
    tempoTrack.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (1, s.tempo))), 0.0);
    tempoTrack.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
    mf.addTrack (tempoTrack);
    for (int t = 0; t < 8; ++t)
    {
        if (s.tracks[t].ev.empty()) continue;
        juce::MidiMessageSequence seq;
        const int ch = juce::jlimit (1, 16, s.tracks[t].ch);
        for (const auto& e : s.tracks[t].ev)
        {
            if (e.st == 0x90) seq.addEvent (juce::MidiMessage::noteOn (ch, e.d1, (juce::uint8) e.d2), (double) e.tick);
            else if (e.st == 0x80) seq.addEvent (juce::MidiMessage::noteOff (ch, e.d1), (double) e.tick);
        }
        seq.addEvent (juce::MidiMessage::endOfTrack(), (double) s.lengthTicks());
        seq.sort();
        mf.addTrack (seq);
    }
    f.deleteFile();
    juce::FileOutputStream out (f);
    if (! out.openedOk()) return false;
    return mf.writeTo (out);
}

juce::String M1010AudioProcessor::importSequence (const juce::File& f)
{
    juce::FileInputStream in (f);
    juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in)) return "Could not read " + f.getFileName();
    const int tpq = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 96;
    const double scale = (double) m1::Sequencer::ppq / tpq;
    const juce::ScopedLock sl (dataLock);
    auto& s = engine.seq;
    s.playing = false; s.recording = false;
    for (auto& t : s.tracks) t.ev.clear();
    int dst = 0, maxTick = 0;
    for (int i = 0; i < mf.getNumTracks() && dst < 8; ++i)
    {
        const auto* tr = mf.getTrack (i);
        int ch = 0; std::vector<m1::SeqEvent> ev;
        for (int k = 0; k < tr->getNumEvents(); ++k)
        {
            const auto& m = tr->getEventPointer (k)->message;
            const int tick = (int) std::lround (m.getTimeStamp() * scale);
            if (m.isNoteOn()) { ev.push_back ({ tick, 0x90, (uint8_t) m.getNoteNumber(), (uint8_t) m.getVelocity() }); ch = m.getChannel(); }
            else if (m.isNoteOff()) ev.push_back ({ tick, 0x80, (uint8_t) m.getNoteNumber(), 0 });
            else if (m.isTempoMetaEvent() && m.getTempoSecondsPerQuarterNote() > 0) s.tempo = juce::jlimit (40, 240, (int) std::lround (60.0 / m.getTempoSecondsPerQuarterNote()));
        }
        if (ev.empty()) continue;
        for (auto& e : ev) maxTick = juce::jmax (maxTick, e.tick);
        s.tracks[dst].ev = ev; s.tracks[dst].ch = juce::jlimit (1, 16, ch); ++dst;
    }
    s.bars = juce::jlimit (1, 32, (maxTick + 4 * m1::Sequencer::ppq - 1) / (4 * m1::Sequencer::ppq));
    for (auto& t : s.tracks) { for (auto& e : t.ev) e.tick %= s.lengthTicks(); std::stable_sort (t.ev.begin(), t.ev.end(), [] (const m1::SeqEvent& a, const m1::SeqEvent& b) { return a.tick < b.tick; }); }
    return f.getFileName() + ": " + juce::String (dst) + " tracks, " + juce::String (s.bars) + " bars";
}

void M1010AudioProcessor::restoreFactory()
{
    const juce::ScopedLock sl (dataLock);
    engine.allNotesOff (false);
    m1::loadFactory (engine.progs[0], engine.combis[0]);
    for (int i = 0; i < m1::kNumKits; ++i) engine.global.kits[i] = m1::defaultKit (i);
}

// ---------------------------------------------------------------- built-in library
juce::StringArray M1010AudioProcessor::libraryNames()
{
    juce::StringArray names;
   #if M1010_HAS_LIBRARY
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        names.add (BinaryData::getNamedResourceOriginalFilename (BinaryData::namedResourceList[i]));
   #endif
    return names;
}

juce::String M1010AudioProcessor::loadLibraryItem (int index, int bank)
{
   #if M1010_HAS_LIBRARY
    if (index >= 0 && index < BinaryData::namedResourceListSize)
    {
        int size = 0;
        const char* data = BinaryData::getNamedResource (BinaryData::namedResourceList[index], size);
        if (data != nullptr && size > 0)
        {
            juce::MemoryBlock mb (data, (size_t) size);
            return importData (mb, bank, BinaryData::getNamedResourceOriginalFilename (BinaryData::namedResourceList[index]));
        }
    }
   #else
    juce::ignoreUnused (index, bank);
   #endif
    return "Library item not found";
}

// ---------------------------------------------------------------- state
void M1010AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const juce::ScopedLock sl (dataLock);
    juce::MemoryOutputStream out (destData, false);
    out.writeInt ((int) kStateMagic); out.writeInt (kStateVersion);
    out.writeInt ((int) sizeof (m1::Program)); out.writeInt ((int) sizeof (m1::Combi)); out.writeInt ((int) sizeof (m1::Global));
    out.write (engine.progs, sizeof (engine.progs));
    out.write (engine.combis, sizeof (engine.combis));
    out.write (&engine.global, sizeof (engine.global));
    out.writeInt (engine.mode.load()); out.writeInt (engine.progBank.load()); out.writeInt (engine.curProg.load());
    out.writeInt (engine.combiBank.load()); out.writeInt (engine.curCombi.load());
    out.writeFloat (engine.masterVol);
    const auto& s = engine.seq;
    out.writeInt (s.tempo); out.writeInt (s.bars); out.writeInt (s.quant); out.writeInt (s.recTrack); out.writeInt (s.hostSync);
    for (const auto& t : s.tracks)
    {
        out.writeInt (t.ch); out.writeInt (t.mute); out.writeInt ((int) t.ev.size());
        for (const auto& e : t.ev) { out.writeInt (e.tick); out.writeByte ((char) e.st); out.writeByte ((char) e.d1); out.writeByte ((char) e.d2); }
    }
}

void M1010AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::MemoryInputStream in (data, (size_t) sizeInBytes, false);
    if (in.readInt() != (int) kStateMagic) return;
    if (in.readInt() != kStateVersion) return;
    if (in.readInt() != (int) sizeof (m1::Program) || in.readInt() != (int) sizeof (m1::Combi) || in.readInt() != (int) sizeof (m1::Global)) return;
    const juce::ScopedLock sl (dataLock);
    engine.allNotesOff (true);
    in.read (engine.progs, (int) sizeof (engine.progs));
    in.read (engine.combis, (int) sizeof (engine.combis));
    in.read (&engine.global, (int) sizeof (engine.global));
    for (auto& b : engine.progs) for (auto& p : b) p.name[m1::kNameLen] = 0;
    for (auto& b : engine.combis) for (auto& c : b) c.name[m1::kNameLen] = 0;
    engine.mode = juce::jlimit (0, 1, in.readInt());
    engine.progBank = juce::jlimit (0, 1, in.readInt()); engine.curProg = juce::jlimit (0, 99, in.readInt());
    engine.combiBank = juce::jlimit (0, 1, in.readInt()); engine.curCombi = juce::jlimit (0, 99, in.readInt());
    engine.masterVol = juce::jlimit (0.0f, 1.0f, in.readFloat());
    auto& s = engine.seq;
    s.playing = false; s.recording = false;
    s.tempo = juce::jlimit (40, 240, in.readInt()); s.bars = juce::jlimit (1, 32, in.readInt()); s.quant = juce::jlimit (0, 3, in.readInt());
    s.recTrack = juce::jlimit (0, 7, in.readInt()); s.hostSync = juce::jlimit (0, 1, in.readInt());
    for (auto& t : s.tracks)
    {
        t.ch = juce::jlimit (1, 16, in.readInt()); t.mute = juce::jlimit (0, 1, in.readInt());
        const int cnt = juce::jlimit (0, 200000, in.readInt());
        t.ev.clear(); t.ev.reserve ((size_t) cnt);
        for (int i = 0; i < cnt && ! in.isExhausted(); ++i)
        {
            m1::SeqEvent e; e.tick = juce::jlimit (0, s.lengthTicks() - 1, in.readInt());
            e.st = (uint8_t) in.readByte(); e.d1 = (uint8_t) (in.readByte() & 0x7F); e.d2 = (uint8_t) (in.readByte() & 0x7F);
            if (e.st == 0x90 || e.st == 0x80) t.ev.push_back (e);
        }
    }
}

juce::AudioProcessorEditor* M1010AudioProcessor::createEditor() { return new M1010AudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new M1010AudioProcessor(); }

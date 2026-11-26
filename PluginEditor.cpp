#include "PluginEditor.h"

using namespace m1ui;

namespace
{
const juce::Colour kPanel     (0xff1a1b1d);
const juce::Colour kPanelDark (0xff111213);
const juce::Colour kSilk      (0xffc9cbcf);
const juce::Colour kLcdBack   (0xff2a3a10);
const juce::Colour kLcdText   (0xffc8f25a);
const juce::Colour kLed       (0xffff3b2e);
const juce::Colour kAmber     (0xffe8b25a);

juce::Font panelFont (float h, bool bold = true) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
juce::Font monoFont (float h) { return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, juce::Font::bold)); }

const std::vector<std::string>& vOct()   { static std::vector<std::string> v { "16'", "8'", "4'" }; return v; }
const std::vector<std::string>& vOnOff() { static std::vector<std::string> v { "OFF", "ON" }; return v; }
const std::vector<std::string>& vQuant() { static std::vector<std::string> v { "OFF", "1/8", "1/16", "1/32" }; return v; }
const std::vector<std::string>& vSync()  { static std::vector<std::string> v { "INT", "HOST" }; return v; }
const std::vector<std::string>& vPoly()  { static std::vector<std::string> v { "16", "32", "64" }; return v; }
const std::vector<std::string>& vClear() { static std::vector<std::string> v { "-", "CLEAR" }; return v; }
const std::vector<std::string>& vMute()  { static std::vector<std::string> v { "PLAY", "MUTE" }; return v; }
const std::vector<std::string>& vFxMode(){ static std::vector<std::string> v { "SERIAL", "PARALLEL" }; return v; }
const std::vector<std::string>& drumNamesWithOff()
{
    static std::vector<std::string> v = [] { std::vector<std::string> r { "OFF" }; for (auto& n : m1::drumSoundNames()) r.push_back (n); return r; }();
    return v;
}
const std::vector<std::string>& vMs()
{
    static std::vector<std::string> v = [] { std::vector<std::string> r; for (auto& m : m1::msTable()) r.push_back (m.name); return r; }();
    return v;
}

std::string fxParamName (int type, int i, bool shortName)
{
    static const char* rev[2][3]  { { "Reverb time", "High damp", "Pre-delay" }, { "TIME", "DAMP", "PRE" } };
    static const char* er[2][3]   { { "Room size", "-", "-" }, { "SIZE", "-", "-" } };
    static const char* dly[2][3]  { { "Delay time", "Feedback", "Delay time R" }, { "TIME", "FDBK", "TIMER" } };
    static const char* mod[2][3]  { { "Mod speed", "Mod depth", "Delay" }, { "SPEED", "DEPTH", "DELAY" } };
    static const char* fla[2][3]  { { "Mod speed", "Mod depth", "Feedback" }, { "SPEED", "DEPTH", "FDBK" } };
    static const char* exc[2][3]  { { "Amount", "Frequency", "Spread" }, { "AMNT", "FREQ", "SPRD" } };
    static const char* dst[2][3]  { { "Drive", "Tone", "Output trim" }, { "DRIVE", "TONE", "TRIM" } };
    static const char* rot[2][3]  { { "Speed (slow < 50 < fast)", "Depth", "-" }, { "SPEED", "DEPTH", "-" } };
    static const char* none[2][3] { { "-", "-", "-" }, { "-", "-", "-" } };
    const int s = shortName ? 1 : 0;
    const char* (*t)[3] = none;
    if (type >= 1 && type <= 9) t = rev;
    else if (type <= 12 && type >= 10) t = er;
    else if (type >= 13 && type <= 18) t = dly;
    else if (type >= 19 && type <= 22) t = mod;
    else if (type == 23 || type == 28 || type == 29) t = fla;
    else if (type == 24 || type == 25) t = exc;
    else if (type == 26 || type == 27) t = dst;
    else if (type == 30) t = rot;
    return t[s][juce::jlimit (0, 2, i)];
}

Field mkF (std::string lab, std::string longName, int lo, int hi, std::function<int&()> r, int fmt = 0, const std::vector<std::string>* names = nullptr)
{
    Field f; f.label = std::move (lab); f.longName = std::move (longName); f.lo = lo; f.hi = hi; f.ref = std::move (r); f.fmt = fmt; f.names = names;
    return f;
}

std::string pad (std::string s, size_t n) { if (s.size() > n) s.resize (n); while (s.size() < n) s += ' '; return s; }
std::string signedStr (int v, int width) { std::string d = std::to_string (std::abs (v)); while ((int) d.size() < width) d = "0" + d; return (v < 0 ? "-" : "+") + d; }
} // namespace

// ============================================================================ LookAndFeel
PanelLookAndFeel::PanelLookAndFeel()
{
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff38393c));
    setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4a4b4f));
    setColour (juce::TextButton::textColourOffId, kSilk);
    setColour (juce::TextButton::textColourOnId, kSilk);
}
juce::Font PanelLookAndFeel::getTextButtonFont (juce::TextButton&, int h) { return panelFont (juce::jmin (11.0f, (float) h * 0.55f)); }
void PanelLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    juce::Colour c (0xff38393c);
    if (over) c = c.brighter (0.15f);
    if (down) c = c.brighter (0.35f);
    g.setGradientFill (juce::ColourGradient (c.brighter (0.12f), r.getX(), r.getY(), c.darker (0.25f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}
void PanelLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = x + w * 0.5f;
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (cx - 3.0f, (float) y, 6.0f, (float) h, 2.0f);
    const float capH = 12.0f;
    juce::Rectangle<float> cap (cx - w * 0.42f, pos - capH * 0.5f, w * 0.84f, capH);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5b5f), cap.getX(), cap.getY(), juce::Colour (0xff2a2b2e), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 2.0f);
    g.setColour (juce::Colour (0xff7fd0ff));
    g.fillRect (cap.getX() + 2.0f, cap.getCentreY() - 1.0f, cap.getWidth() - 4.0f, 2.0f);
}

// ============================================================================ LCD
void Lcd::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (kLcdBack);
    g.fillRoundedRectangle (r, 2.0f);
    const float cw = r.getWidth() / 40.0f, rh = r.getHeight() / 2.0f;
    g.setFont (monoFont (juce::jmin (rh * 0.62f, cw * 1.55f)));
    auto drawLine = [&] (const std::string& s, int row, bool highlightFields)
    {
        for (int c = 0; c < 40; ++c)
        {
            const char ch = c < (int) s.size() ? s[(size_t) c] : ' ';
            juce::Rectangle<float> cell (r.getX() + c * cw, r.getY() + row * rh, cw, rh);
            bool inv = false;
            if (highlightFields && selected >= 0 && c / 5 == selected) inv = true;
            if (row == 0 && nameSelected && c >= 5 && c < 8) inv = true;
            if (inv) { g.setColour (kLcdText); g.fillRect (cell.reduced (0, rh * 0.12f)); g.setColour (kLcdBack); }
            else g.setColour (kLcdText);
            g.drawText (juce::String::charToString ((juce::juce_wchar) (unsigned char) ch), cell, juce::Justification::centred, false);
        }
    };
    drawLine (line1, 0, editLayout);
    drawLine (line2, 1, true);
}
void Lcd::mouseDown (const juce::MouseEvent& e)
{
    lastY = e.y; dragAccum = 0;
    const int col = juce::jlimit (0, 39, (int) (e.x / (getWidth() / 40.0f)));
    const bool top = e.y < getHeight() / 2;
    if (onFieldClick) onFieldClick (top && ! editLayout ? -1 : col / 5);
}
void Lcd::mouseDrag (const juce::MouseEvent& e)
{
    dragAccum += lastY - e.y; lastY = e.y;
    const int steps = dragAccum / 5;
    if (steps != 0 && onStep) { onStep (steps); dragAccum -= steps * 5; }
}
void Lcd::mouseDoubleClick (const juce::MouseEvent& e) { if (e.y < getHeight() / 2 && ! editLayout && onNameDoubleClick) onNameDoubleClick(); }
void Lcd::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { if (onStep && w.deltaY != 0.0f) onStep (w.deltaY > 0 ? 1 : -1); }

// ============================================================================ Joystick
void Joystick::update (const juce::MouseEvent& e)
{
    auto c = getLocalBounds().toFloat().getCentre();
    const float rad = juce::jmin (getWidth(), getHeight()) * 0.38f;
    x = juce::jlimit (-1.0f, 1.0f, (e.position.x - c.x) / rad);
    y = juce::jlimit (-1.0f, 1.0f, (c.y - e.position.y) / rad);
    proc.joyX = x; proc.joyY = y;
    repaint();
}
void Joystick::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (4.0f);
    g.setColour (kPanelDark); g.fillRoundedRectangle (r, 8.0f);
    auto well = r.withSizeKeepingCentre (r.getWidth() * 0.78f, r.getHeight() * 0.62f);
    g.setColour (juce::Colours::black); g.fillEllipse (well);
    g.setColour (juce::Colour (0xff2b2c2f)); g.drawEllipse (well, 2.0f);
    const auto c = well.getCentre();
    const float rad = juce::jmin (getWidth(), getHeight()) * 0.38f;
    juce::Point<float> knob (c.x + x * rad * 0.55f, c.y - y * rad * 0.55f);
    g.setColour (juce::Colour (0xff202124)); g.fillRoundedRectangle (juce::Rectangle<float> (26.0f, 34.0f).withCentre (knob), 4.0f);
    g.setColour (juce::Colour (0xff45464a)); g.drawRoundedRectangle (juce::Rectangle<float> (26.0f, 34.0f).withCentre (knob), 4.0f, 1.5f);
    g.setColour (kSilk.withAlpha (0.6f)); g.setFont (panelFont (9.0f));
    g.drawText ("VIB +Y   -Y VDF", r.removeFromBottom (14.0f), juce::Justification::centred);
}

// ============================================================================ Editor
M1010AudioProcessorEditor::M1010AudioProcessorEditor (M1010AudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), joystick (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    uiMode = proc.engine.mode.load() == m1::Engine::COMBI ? M_COMBI : M_PROG;

    addAndMakeVisible (lcd);
    lcd.onFieldClick = [this] (int f)
    {
        if (! isEditMode() && f < 0) cursorIdx = -1;
        else cursorIdx = f;
        refreshLcd (true);
    };
    lcd.onStep = [this] (int s) { stepValue (s); };
    lcd.onNameDoubleClick = [this]
    {
        juce::PopupMenu m;
        const bool combi = uiMode == M_COMBI || uiMode == M_EDIT_COMBI;
        const int bank = bankForMode();
        for (int grp = 0; grp < 10; ++grp)
        {
            juce::PopupMenu sub;
            for (int i = grp * 10; i < grp * 10 + 10; ++i)
            {
                const std::string nm = combi ? m1::getName (proc.engine.combis[bank][i].name) : m1::getName (proc.engine.progs[bank][i].name);
                sub.addItem (i + 1, juce::String (bank ? "C" : "I") + juce::String (i).paddedLeft ('0', 2) + "  " + juce::String (nm));
            }
            m.addSubMenu (juce::String (bank ? "C" : "I") + juce::String (grp * 10).paddedLeft ('0', 2) + "-" + juce::String (grp * 10 + 9).paddedLeft ('0', 2), sub);
        }
        juce::Component::SafePointer<M1010AudioProcessorEditor> safeThis (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&lcd), [safeThis] (int r)
        {
            if (safeThis != nullptr && r > 0) safeThis->selectPatch (r - 1);
        });
    };

    addAndMakeVisible (joystick);
    addAndMakeVisible (keyboard);
    keyboard.setAvailableRange (36, 96);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour (0x887fd0ff));

    masterVol.setSliderStyle (juce::Slider::LinearVertical);
    masterVol.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    masterVol.setRange (0.0, 1.0);
    masterVol.setValue (proc.engine.masterVol, juce::dontSendNotification);
    masterVol.onValueChange = [this] { proc.engine.masterVol = (float) masterVol.getValue(); };
    addAndMakeVisible (masterVol);

    valueSlider.setSliderStyle (juce::Slider::LinearVertical);
    valueSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    valueSlider.setRange (0.0, 1.0);
    valueSlider.onValueChange = [this]
    {
        if (sliderInternal) return;
        const double pos = valueSlider.getValue();
        if (! isEditMode() && cursorIdx < 0) { selectPatch ((int) std::lround (pos * 99.0)); return; }
        auto pages = buildPages();
        auto& pg = pages[(size_t) juce::jlimit (0, (int) pages.size() - 1, page[uiMode])];
        if (cursorIdx < 0 || cursorIdx >= (int) pg.fields.size()) return;
        auto& f = pg.fields[(size_t) cursorIdx];
        setFieldValue (f, f.lo + (int) std::lround (pos * (f.hi - f.lo)));
    };
    addAndMakeVisible (valueSlider);

    auto setupMode = [this] (juce::TextButton& b, std::function<void()> fn) { addAndMakeVisible (b); b.onClick = std::move (fn); };
    setupMode (bInt,  [this] { if (uiMode == M_COMBI || uiMode == M_EDIT_COMBI) { const juce::ScopedLock sl (proc.dataLock); proc.engine.selectCombi (0, proc.engine.curCombi); } else { const juce::ScopedLock sl (proc.dataLock); proc.engine.selectProgram (0, proc.engine.curProg); } refreshLcd (true); });
    setupMode (bCard, [this] { if (uiMode == M_COMBI || uiMode == M_EDIT_COMBI) { const juce::ScopedLock sl (proc.dataLock); proc.engine.selectCombi (1, proc.engine.curCombi); } else { const juce::ScopedLock sl (proc.dataLock); proc.engine.selectProgram (1, proc.engine.curProg); } refreshLcd (true); });
    setupMode (bCombi,     [this] { setUiMode (M_COMBI); });
    setupMode (bEditCombi, [this] { setUiMode (M_EDIT_COMBI); });
    setupMode (bProg,      [this] { setUiMode (M_PROG); });
    setupMode (bEditProg,  [this] { setUiMode (M_EDIT_PROG); });
    setupMode (bSeq,       [this] { setUiMode (M_SEQ); });
    setupMode (bGlobal,    [this] { setUiMode (M_GLOBAL); });

    addAndMakeVisible (bUp);   bUp.setRepeatSpeed (400, 70);   bUp.onClick = [this] { stepValue (1); };
    addAndMakeVisible (bDown); bDown.setRepeatSpeed (400, 70); bDown.onClick = [this] { stepValue (-1); };
    addAndMakeVisible (bPagePlus);  bPagePlus.onClick  = [this] { if (isEditMode()) { page[uiMode] = juce::jmin ((int) buildPages().size() - 1, page[uiMode] + 1); cursorIdx = 0; refreshLcd (true); } };
    addAndMakeVisible (bPageMinus); bPageMinus.onClick = [this] { if (isEditMode()) { page[uiMode] = juce::jmax (0, page[uiMode] - 1); cursorIdx = 0; refreshLcd (true); } };

    for (int i = 0; i < 8; ++i)
    {
        cursor[i].setButtonText (juce::String::charToString ((juce::juce_wchar) ('A' + i)));
        addAndMakeVisible (cursor[i]);
        cursor[i].onClick = [this, i]
        {
            if (! isEditMode() && cursorIdx == i) cursorIdx = -1; else cursorIdx = i;
            refreshLcd (true);
        };
    }
    for (int d = 0; d < 10; ++d)
    {
        digits[d].setButtonText (juce::String (d));
        addAndMakeVisible (digits[d]);
        digits[d].onClick = [this, d] { digitPressed (d); };
    }
    bUtil.setButtonText ("UTIL");
    addAndMakeVisible (bUtil);  bUtil.onClick = [this] { showUtilityMenu(); };
    addAndMakeVisible (bName);  bName.onClick = [this] { renameDialog(); };
    addAndMakeVisible (bRec);   bRec.onClick = [this] { proc.seqToggleRecord(); refreshLcd (true); };
    addAndMakeVisible (bStart); bStart.onClick = [this] { proc.seqStartStop(); refreshLcd (true); };

    bUp.setTooltip ("Value up"); bName.setTooltip ("Rename the current program or combination");
    bUtil.setTooltip ("Import / export SysEx, library, copy, factory reset");

    setSize (1200, 520);
    refreshLcd (true);
    startTimerHz (20);
}

M1010AudioProcessorEditor::~M1010AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

int M1010AudioProcessorEditor::bankForMode() const
{
    return (uiMode == M_COMBI || uiMode == M_EDIT_COMBI) ? proc.engine.combiBank.load() : proc.engine.progBank.load();
}

// ---------------------------------------------------------------------------- pages
std::string M1010AudioProcessorEditor::formatValue (const Field& f, int v, bool full)
{
    std::string s;
    switch (f.fmt)
    {
        case 1:  s = signedStr (v, 2); break;
        case 2:  s = f.names != nullptr && v - f.lo >= 0 && v - f.lo < (int) f.names->size() ? (*f.names)[(size_t) (v - f.lo)] : std::to_string (v); break;
        case 3:  s = m1::noteName (v); break;
        case 5:  s = std::string (v >= 100 ? "C" : "I") + (v % 100 < 10 ? "0" : "") + std::to_string (v % 100); break;
        case 6:  s = v == 0 ? "GLB" : std::to_string (v); break;
        case 7:  s = "KIT" + std::to_string (v + 1); break;
        case 8:  s = std::to_string (v + 1); break;
        default: s = std::to_string (v); break;
    }
    if (! full && s.size() > 5) s.resize (5);
    return s;
}

void M1010AudioProcessorEditor::addFxPages (std::vector<Page>& pages, std::function<m1::FxParams&()> fx)
{
    for (int n = 0; n < 2; ++n)
    {
        Page pg; pg.title = n == 0 ? "EFFECT 1" : "EFFECT 2";
        const int type = n == 0 ? fx().type1 : fx().type2;
        pg.fields.push_back (mkF ("TYPE", n == 0 ? "Effect 1 type" : "Effect 2 type", 0, m1::numFxTypes() - 1,
                                  [fx, n]() -> int& { return n == 0 ? fx().type1 : fx().type2; }, 2, &m1::fxTypeNames()));
        for (int i = 0; i < 3; ++i)
            pg.fields.push_back (mkF (fxParamName (type, i, true), fxParamName (type, i, false), 0, 99,
                                      [fx, n, i]() -> int& { return n == 0 ? fx().p1[i] : fx().p2[i]; }));
        pg.fields.push_back (mkF ("BAL", "Effect balance (dry/wet)", 0, 99, [fx, n]() -> int& { return n == 0 ? fx().bal1 : fx().bal2; }));
        if (n == 0) pg.fields.push_back (mkF ("ROUTE", "Effect placement", 0, 1, [fx]() -> int& { return fx().parallel; }, 2, &vFxMode()));
        pages.push_back (pg);
    }
}

std::vector<Page> M1010AudioProcessorEditor::programPages()
{
    std::vector<Page> pages;
    auto& eng = proc.engine;
    #define PREF(expr) [this]() -> int& { return proc.engine.currentProgram().expr; }
    const bool drums = eng.currentProgram().oscMode == 2;
    {
        Page p; p.title = "OSC";
        p.fields.push_back (mkF ("MODE", "Oscillator mode", 0, 2, PREF (oscMode), 2, &m1::oscModeNames()));
        if (drums) p.fields.push_back (mkF ("KIT", "Drum kit", 0, m1::kNumKits - 1, PREF (osc[0].ms), 7));
        else       p.fields.push_back (mkF ("MS1", "OSC1 multisound", 0, m1::numMultisounds() - 1, PREF (osc[0].ms), 2, &vMs()));
        p.fields.push_back (mkF ("LVL1", "OSC1 level", 0, 99, PREF (osc[0].level)));
        p.fields.push_back (mkF ("OCT1", "OSC1 octave", -1, 1, PREF (osc[0].octave), 2, &vOct()));
        p.fields.push_back (mkF ("MS2", "OSC2 multisound", 0, m1::numMultisounds() - 1, PREF (osc[1].ms), 2, &vMs()));
        p.fields.push_back (mkF ("LVL2", "OSC2 level", 0, 99, PREF (osc[1].level)));
        p.fields.push_back (mkF ("OCT2", "OSC2 octave", -1, 1, PREF (osc[1].octave), 2, &vOct()));
        p.fields.push_back (mkF ("INTVL", "OSC2 interval (semitones)", -12, 12, PREF (interval), 1));
        pages.push_back (p);
    }
    {
        Page p; p.title = "PITCH EG";
        p.fields.push_back (mkF ("DETUN", "OSC2 detune (cents)", -50, 50, PREF (detune), 1));
        p.fields.push_back (mkF ("SL", "Pitch EG start level", -99, 99, PREF (pSL), 1));
        p.fields.push_back (mkF ("AT", "Pitch EG attack time", 0, 99, PREF (pAT)));
        p.fields.push_back (mkF ("RT", "Pitch EG release time", 0, 99, PREF (pRT)));
        p.fields.push_back (mkF ("RL", "Pitch EG release level", -99, 99, PREF (pRL), 1));
        p.fields.push_back (mkF ("INT1", "Pitch EG intensity OSC1", -99, 99, PREF (osc[0].pegInt), 1));
        p.fields.push_back (mkF ("INT2", "Pitch EG intensity OSC2", -99, 99, PREF (osc[1].pegInt), 1));
        p.fields.push_back (mkF ("BEND", "Pitch bend range (semitones)", 0, 12, PREF (bendRange)));
        pages.push_back (p);
    }
    {
        Page p; p.title = "VDF";
        for (int o = 0; o < 2; ++o)
        {
            const std::string n = std::to_string (o + 1);
            p.fields.push_back (mkF ("CUT" + n, "VDF" + n + " cutoff", 0, 99, [this, o]() -> int& { return proc.engine.currentProgram().osc[o].cutoff; }));
            p.fields.push_back (mkF ("EG" + n, "VDF" + n + " EG intensity", 0, 99, [this, o]() -> int& { return proc.engine.currentProgram().osc[o].vdfEgInt; }));
            p.fields.push_back (mkF ("KBD" + n, "VDF" + n + " keyboard tracking", -99, 99, [this, o]() -> int& { return proc.engine.currentProgram().osc[o].vdfKbd; }, 1));
            p.fields.push_back (mkF ("VEL" + n, "VDF" + n + " velocity sensitivity", -99, 99, [this, o]() -> int& { return proc.engine.currentProgram().osc[o].vdfVel; }, 1));
        }
        pages.push_back (p);
    }
    for (int o = 0; o < 2; ++o)
    {
        Page p; p.title = "VDF" + std::to_string (o + 1) + " EG";
        auto eg = [this, o]() -> m1::FiltEG& { return proc.engine.currentProgram().osc[o].fEG; };
        p.fields.push_back (mkF ("IL", "Initial level", -99, 99, [eg]() -> int& { return eg().il; }, 1));
        p.fields.push_back (mkF ("AT", "Attack time", 0, 99, [eg]() -> int& { return eg().at; }));
        p.fields.push_back (mkF ("AL", "Attack level", -99, 99, [eg]() -> int& { return eg().al; }, 1));
        p.fields.push_back (mkF ("DT", "Decay time", 0, 99, [eg]() -> int& { return eg().dt; }));
        p.fields.push_back (mkF ("BP", "Break point level", -99, 99, [eg]() -> int& { return eg().bp; }, 1));
        p.fields.push_back (mkF ("ST", "Slope time", 0, 99, [eg]() -> int& { return eg().st; }));
        p.fields.push_back (mkF ("SL", "Sustain level", -99, 99, [eg]() -> int& { return eg().sl; }, 1));
        p.fields.push_back (mkF ("RT", "Release time", 0, 99, [eg]() -> int& { return eg().rt; }));
        pages.push_back (p);
    }
    for (int o = 0; o < 2; ++o)
    {
        Page p; p.title = "VDA" + std::to_string (o + 1) + " EG";
        auto eg = [this, o]() -> m1::AmpEG& { return proc.engine.currentProgram().osc[o].aEG; };
        p.fields.push_back (mkF ("AT", "Attack time", 0, 99, [eg]() -> int& { return eg().at; }));
        p.fields.push_back (mkF ("DT", "Decay time", 0, 99, [eg]() -> int& { return eg().dt; }));
        p.fields.push_back (mkF ("BP", "Break point level", 0, 99, [eg]() -> int& { return eg().bp; }));
        p.fields.push_back (mkF ("ST", "Slope time", 0, 99, [eg]() -> int& { return eg().st; }));
        p.fields.push_back (mkF ("SL", "Sustain level", 0, 99, [eg]() -> int& { return eg().sl; }));
        p.fields.push_back (mkF ("RT", "Release time", 0, 99, [eg]() -> int& { return eg().rt; }));
        p.fields.push_back (mkF ("VEL", "VDA velocity sensitivity", 0, 99, [this, o]() -> int& { return proc.engine.currentProgram().osc[o].vdaVel; }));
        p.fields.push_back (mkF ("KBD", "VDA keyboard tracking", -99, 99, [this, o]() -> int& { return proc.engine.currentProgram().osc[o].vdaKbd; }, 1));
        pages.push_back (p);
    }
    {
        Page p; p.title = "PAN / VDF REL";
        p.fields.push_back (mkF ("PAN1", "OSC1 pan (A-/B+)", -50, 50, PREF (osc[0].pan), 1));
        p.fields.push_back (mkF ("PAN2", "OSC2 pan (A-/B+)", -50, 50, PREF (osc[1].pan), 1));
        p.fields.push_back (mkF ("RL1", "VDF1 EG release level", -99, 99, PREF (osc[0].fEG.rl), 1));
        p.fields.push_back (mkF ("RL2", "VDF2 EG release level", -99, 99, PREF (osc[1].fEG.rl), 1));
        pages.push_back (p);
    }
    {
        Page p; p.title = "MG";
        p.fields.push_back (mkF ("VWAV", "Vibrato MG waveform", 0, 3, PREF (vWave), 2, &m1::mgWaveNames()));
        p.fields.push_back (mkF ("VFRQ", "Vibrato MG frequency", 0, 99, PREF (vFreq)));
        p.fields.push_back (mkF ("VDLY", "Vibrato MG delay", 0, 99, PREF (vDelay)));
        p.fields.push_back (mkF ("VINT", "Vibrato MG intensity", 0, 99, PREF (vInt)));
        p.fields.push_back (mkF ("FWAV", "VDF MG waveform", 0, 3, PREF (fWave), 2, &m1::mgWaveNames()));
        p.fields.push_back (mkF ("FFRQ", "VDF MG frequency", 0, 99, PREF (fFreq)));
        p.fields.push_back (mkF ("FDLY", "VDF MG delay", 0, 99, PREF (fDelay)));
        p.fields.push_back (mkF ("FINT", "VDF MG intensity", 0, 99, PREF (fInt)));
        pages.push_back (p);
    }
    {
        Page p; p.title = "JOYSTICK / AFTER TOUCH";
        p.fields.push_back (mkF ("JSVDF", "Joystick -Y VDF sweep", 0, 99, PREF (jsVdf)));
        p.fields.push_back (mkF ("JSVIB", "Joystick +Y vibrato", 0, 99, PREF (jsVib)));
        p.fields.push_back (mkF ("ATPIT", "After touch pitch (semitones)", -12, 12, PREF (atPitch), 1));
        p.fields.push_back (mkF ("ATVDF", "After touch VDF cutoff", 0, 99, PREF (atVdf)));
        p.fields.push_back (mkF ("ATVIB", "After touch vibrato", 0, 99, PREF (atVib)));
        p.fields.push_back (mkF ("ATVDA", "After touch VDA level", 0, 99, PREF (atVda)));
        p.fields.push_back (mkF ("VSYNC", "Vibrato key sync", 0, 1, PREF (vSync), 2, &vOnOff()));
        pages.push_back (p);
    }
    addFxPages (pages, [this]() -> m1::FxParams& { return proc.engine.currentProgram().fx; });
    #undef PREF
    return pages;
}

std::vector<Page> M1010AudioProcessorEditor::combiPages()
{
    std::vector<Page> pages;
    auto timbrePage = [this, &pages] (const std::string& title, const std::string& longName, int lo, int hi, int fmt, std::function<int&(m1::Timbre&)> acc, const std::vector<std::string>* names = nullptr)
    {
        Page p; p.title = title;
        for (int t = 0; t < 8; ++t)
            p.fields.push_back (mkF ("T" + std::to_string (t + 1), "Timbre " + std::to_string (t + 1) + " " + longName, lo, hi,
                                     [this, t, acc]() -> int& { return acc (proc.engine.currentCombi().t[t]); }, fmt, names));
        pages.push_back (p);
    };
    {
        Page p; p.title = "COMBI TYPE";
        Field f = mkF ("TYPE", "Combination type (sets up timbres)", 0, 4, [this]() -> int& { return proc.engine.currentCombi().type; }, 2, &m1::combiTypeNames());
        f.onChange = [this] (int, int v)
        {
            auto& c = proc.engine.currentCombi();
            auto full = [] (m1::Timbre& t) { t.keyLo = 0; t.keyHi = 127; t.velLo = 1; t.velHi = 127; t.midiCh = 0; };
            if (v == 0) { c.t[0].on = 1; full (c.t[0]); for (int i = 1; i < 8; ++i) c.t[i].on = 0; }
            if (v == 1) { for (int i = 0; i < 2; ++i) { c.t[i].on = 1; full (c.t[i]); } for (int i = 2; i < 8; ++i) c.t[i].on = 0; }
            if (v == 2) { for (int i = 0; i < 2; ++i) { c.t[i].on = 1; full (c.t[i]); } c.t[0].keyHi = 59; c.t[1].keyLo = 60; for (int i = 2; i < 8; ++i) c.t[i].on = 0; }
            if (v == 3) { for (int i = 0; i < 2; ++i) { c.t[i].on = 1; full (c.t[i]); } c.t[0].velHi = 99; c.t[1].velLo = 100; for (int i = 2; i < 8; ++i) c.t[i].on = 0; }
            if (v == 4) { for (int i = 0; i < 8; ++i) { c.t[i].on = 1; full (c.t[i]); c.t[i].midiCh = i + 1; } }
        };
        p.fields.push_back (f);
        pages.push_back (p);
    }
    timbrePage ("PROGRAM", "program", 0, 199, 5, [] (m1::Timbre& t) -> int& { return t.prog; });
    timbrePage ("TIMBRE ON/OFF", "on/off", 0, 1, 2, [] (m1::Timbre& t) -> int& { return t.on; }, &vOnOff());
    timbrePage ("LEVEL", "level", 0, 99, 0, [] (m1::Timbre& t) -> int& { return t.level; });
    timbrePage ("PAN", "pan offset", -50, 50, 1, [] (m1::Timbre& t) -> int& { return t.pan; });
    timbrePage ("TRANSPOSE", "transpose", -24, 24, 1, [] (m1::Timbre& t) -> int& { return t.transpose; });
    timbrePage ("DETUNE", "detune (cents)", -50, 50, 1, [] (m1::Timbre& t) -> int& { return t.detune; });
    timbrePage ("KEY WINDOW BOTTOM", "key window bottom", 0, 127, 3, [] (m1::Timbre& t) -> int& { return t.keyLo; });
    timbrePage ("KEY WINDOW TOP", "key window top", 0, 127, 3, [] (m1::Timbre& t) -> int& { return t.keyHi; });
    timbrePage ("VELOCITY BOTTOM", "velocity window bottom", 1, 127, 0, [] (m1::Timbre& t) -> int& { return t.velLo; });
    timbrePage ("VELOCITY TOP", "velocity window top", 1, 127, 0, [] (m1::Timbre& t) -> int& { return t.velHi; });
    timbrePage ("MIDI CHANNEL", "MIDI channel (GLB = global)", 0, 16, 6, [] (m1::Timbre& t) -> int& { return t.midiCh; });
    addFxPages (pages, [this]() -> m1::FxParams& { return proc.engine.currentCombi().fx; });
    return pages;
}

std::vector<Page> M1010AudioProcessorEditor::seqPages()
{
    std::vector<Page> pages;
    auto& s = proc.engine.seq;
    {
        Page p; p.title = "SEQUENCER";
        p.fields.push_back (mkF ("TEMPO", "Tempo (BPM, internal sync)", 40, 240, [&s]() -> int& { return s.tempo; }));
        p.fields.push_back (mkF ("BARS", "Loop length (bars)", 1, 32, [&s]() -> int& { return s.bars; }));
        p.fields.push_back (mkF ("QUANT", "Record quantise", 0, 3, [&s]() -> int& { return s.quant; }, 2, &vQuant()));
        p.fields.push_back (mkF ("RTRK", "Record track", 0, 7, [&s]() -> int& { return s.recTrack; }, 8));
        p.fields.push_back (mkF ("SYNC", "Clock (INT or HOST tempo/position)", 0, 1, [&s]() -> int& { return s.hostSync; }, 2, &vSync()));
        Field c = mkF ("CLEAR", "Clear record track", 0, 1, [this]() -> int& { return clearFlag; }, 2, &vClear());
        c.onChange = [this] (int, int v)
        {
            if (v == 1) { const juce::ScopedLock sl (proc.dataLock); proc.engine.seq.clearTrack (proc.engine.seq.recTrack); proc.engine.allNotesOff (false); showMessage ("Track " + juce::String (proc.engine.seq.recTrack + 1) + " cleared"); }
            clearFlag = 0;
        };
        p.fields.push_back (c);
        pages.push_back (p);
    }
    {
        Page p; p.title = "TRACK MIDI CHANNEL";
        for (int t = 0; t < 8; ++t) p.fields.push_back (mkF ("TR" + std::to_string (t + 1), "Track " + std::to_string (t + 1) + " MIDI channel", 1, 16, [&s, t]() -> int& { return s.tracks[t].ch; }));
        pages.push_back (p);
    }
    {
        Page p; p.title = "TRACK MUTE";
        for (int t = 0; t < 8; ++t) p.fields.push_back (mkF ("TR" + std::to_string (t + 1), "Track " + std::to_string (t + 1) + " play/mute", 0, 1, [&s, t]() -> int& { return s.tracks[t].mute; }, 2, &vMute()));
        pages.push_back (p);
    }
    return pages;
}

std::vector<Page> M1010AudioProcessorEditor::globalPages()
{
    std::vector<Page> pages;
    auto& gl = proc.engine.global;
    {
        Page p; p.title = "GLOBAL";
        p.fields.push_back (mkF ("TUNE", "Master tune (cents)", -50, 50, [&gl]() -> int& { return gl.masterTune; }, 1));
        p.fields.push_back (mkF ("TRANS", "Key transpose", -12, 12, [&gl]() -> int& { return gl.transpose; }, 1));
        p.fields.push_back (mkF ("MIDCH", "Global MIDI channel", 0, 15, [&gl]() -> int& { return gl.midiCh; }, 8));
        p.fields.push_back (mkF ("OMNI", "Program mode receives all channels", 0, 1, [&gl]() -> int& { return gl.omni; }, 2, &vOnOff()));
        p.fields.push_back (mkF ("POLY", "Oscillator voices (16 = original)", 0, 2, [&gl]() -> int& { return gl.polyMode; }, 2, &vPoly()));
        pages.push_back (p);
    }
    {
        Page p; p.title = "DRUM KIT";
        p.fields.push_back (mkF ("KIT", "Drum kit", 0, m1::kNumKits - 1, [this]() -> int& { return kitSel; }, 7));
        p.fields.push_back (mkF ("INST", "Kit slot (1-30)", 0, m1::kKitSlots - 1, [this]() -> int& { return instSel; }, 8));
        auto inst = [this]() -> m1::DrumInst& { return proc.engine.global.kits[juce::jlimit (0, m1::kNumKits - 1, kitSel)].inst[juce::jlimit (0, m1::kKitSlots - 1, instSel)]; };
        p.fields.push_back (mkF ("KEY", "Key", 0, 127, [inst]() -> int& { return inst().key; }, 3));
        p.fields.push_back (mkF ("SOUND", "Drum sound", -1, m1::numDrumSounds() - 1, [inst]() -> int& { return inst().sound; }, 2, &drumNamesWithOff()));
        p.fields.push_back (mkF ("TUNE", "Tune (semitones)", -12, 12, [inst]() -> int& { return inst().tune; }, 1));
        p.fields.push_back (mkF ("LEVEL", "Level", 0, 99, [inst]() -> int& { return inst().level; }));
        p.fields.push_back (mkF ("PAN", "Pan", -50, 50, [inst]() -> int& { return inst().pan; }, 1));
        p.fields.push_back (mkF ("DECAY", "Decay", 0, 99, [inst]() -> int& { return inst().decay; }));
        pages.push_back (p);
    }
    return pages;
}

Page M1010AudioProcessorEditor::playPage()
{
    Page p;
    if (uiMode == M_COMBI)
    {
        p.title = "COMBI";
        for (int t = 0; t < 8; ++t)
            p.fields.push_back (mkF ("T" + std::to_string (t + 1), "Timbre " + std::to_string (t + 1) + " program", 0, 199,
                                     [this, t]() -> int& { return proc.engine.currentCombi().t[t].prog; }, 5));
        return p;
    }
    p.title = "PROG";
    auto both = [this] (char tag, const std::string& longName, int lo, int hi, std::function<int&(m1::OscParams&)> acc, int fmt = 0, const std::vector<std::string>* names = nullptr)
    {
        Field f = mkF (std::string (1, tag), longName, lo, hi, [this, acc]() -> int& { return acc (proc.engine.currentProgram().osc[0]); }, fmt, names);
        f.tag = tag;
        f.onChange = [this, acc, lo, hi] (int oldV, int newV) { int& o2 = acc (proc.engine.currentProgram().osc[1]); o2 = juce::jlimit (lo, hi, o2 + (newV - oldV)); };
        return f;
    };
    p.fields.push_back (both ('O', "Octave (both oscillators)", -1, 1, [] (m1::OscParams& o) -> int& { return o.octave; }, 1));
    p.fields.push_back (both ('F', "VDF cutoff (both)", 0, 99, [] (m1::OscParams& o) -> int& { return o.cutoff; }));
    p.fields.push_back (both ('E', "VDF EG intensity (both)", 0, 99, [] (m1::OscParams& o) -> int& { return o.vdfEgInt; }));
    p.fields.push_back (both ('A', "VDA attack (both)", 0, 99, [] (m1::OscParams& o) -> int& { return o.aEG.at; }));
    p.fields.push_back (both ('R', "VDA release (both)", 0, 99, [] (m1::OscParams& o) -> int& { return o.aEG.rt; }));
    Field v = mkF ("V", "Vibrato intensity", 0, 99, [this]() -> int& { return proc.engine.currentProgram().vInt; }); v.tag = 'V'; p.fields.push_back (v);
    Field f1 = mkF ("1", "Effect 1 balance", 0, 99, [this]() -> int& { return proc.engine.currentProgram().fx.bal1; }); f1.tag = '1'; p.fields.push_back (f1);
    Field f2 = mkF ("2", "Effect 2 balance", 0, 99, [this]() -> int& { return proc.engine.currentProgram().fx.bal2; }); f2.tag = '2'; p.fields.push_back (f2);
    return p;
}

std::vector<Page> M1010AudioProcessorEditor::buildPages()
{
    switch (uiMode)
    {
        case M_EDIT_PROG:  return programPages();
        case M_EDIT_COMBI: return combiPages();
        case M_SEQ:        return seqPages();
        case M_GLOBAL:     return globalPages();
        default:           return { playPage() };
    }
}

// ---------------------------------------------------------------------------- LCD refresh
void M1010AudioProcessorEditor::refreshLcd (bool force)
{
    auto pages = buildPages();
    const int pi = juce::jlimit (0, (int) pages.size() - 1, page[uiMode]);
    page[uiMode] = pi;
    const Page& pg = pages[(size_t) pi];
    if (cursorIdx >= (int) pg.fields.size()) cursorIdx = (int) pg.fields.size() - 1;
    if (isEditMode() && cursorIdx < 0) cursorIdx = 0;

    std::string l1, l2;
    auto& eng = proc.engine;
    if (! isEditMode())
    {
        const bool combi = uiMode == M_COMBI;
        const int bank = bankForMode();
        const int num = combi ? eng.curCombi.load() : eng.curProg.load();
        const std::string nm = combi ? m1::getName (eng.currentCombi().name) : m1::getName (eng.currentProgram().name);
        std::string id = std::string (bank ? "C" : "I") + (num < 10 ? "0" : "") + std::to_string (num);
        std::string right = combi ? m1::combiTypeNames()[(size_t) juce::jlimit (0, 4, eng.currentCombi().type)] : m1::oscModeNames()[(size_t) juce::jlimit (0, 2, eng.currentProgram().oscMode)];
        l1 = pad ((combi ? "COMB " : "PROG ") + id + " " + nm, 40 - right.size()) + right;
        for (size_t i = 0; i < pg.fields.size(); ++i)
        {
            const auto& f = pg.fields[i];
            const int val = f.ref();
            std::string cell;
            if (combi) cell = eng.currentCombi().t[i].on ? formatValue (f, val, false) : "---";
            else cell = std::string (1, f.tag) + (f.fmt == 1 ? signedStr (val, 1) : (val < 10 ? "0" : "") + std::to_string (val));
            l2 += pad (cell, 5);
        }
        lcd.nameSelected = cursorIdx < 0;
    }
    else
    {
        for (const auto& f : pg.fields) { l1 += pad (f.label, 5); l2 += pad (formatValue (f, f.ref(), false), 5); }
        lcd.nameSelected = false;
    }
    lcd.editLayout = isEditMode();
    lcd.selected = cursorIdx;
    if (force || l1 != lastL1 || l2 != lastL2 || cursorIdx != lastSel)
    {
        lcd.line1 = l1; lcd.line2 = l2; lastL1 = l1; lastL2 = l2; lastSel = cursorIdx;
        lcd.repaint();
    }

    // info line + slider position
    static const char* modeNames[] { "COMBINATION", "EDIT COMBINATION", "PROGRAM", "EDIT PROGRAM", "SEQUENCER", "GLOBAL" };
    juce::String info = modeNames[uiMode];
    if (isEditMode()) info << "   PAGE " << (pi + 1) << "/" << (int) pages.size() << "  " << pg.title;
    double sliderPos = 0.0;
    if (cursorIdx >= 0 && cursorIdx < (int) pg.fields.size())
    {
        const auto& f = pg.fields[(size_t) cursorIdx];
        const int v = f.ref();
        info << "   >  " << juce::String (f.longName) << " = " << juce::String (formatValue (f, v, true));
        sliderPos = f.hi > f.lo ? (double) (v - f.lo) / (double) (f.hi - f.lo) : 0.0;
    }
    else
    {
        const bool combi = uiMode == M_COMBI;
        sliderPos = (combi ? eng.curCombi.load() : eng.curProg.load()) / 99.0;
        info << "   >  select with 0-9, UP/DOWN, VALUE or double-click the name";
    }
    if (info != infoLine) { infoLine = info; repaint (360, 60, 540, 26); }
    if (! valueSlider.isMouseButtonDown())
    {
        sliderInternal = true; valueSlider.setValue (sliderPos, juce::dontSendNotification); sliderInternal = false;
    }
}

void M1010AudioProcessorEditor::setUiMode (int m)
{
    {
        const juce::ScopedLock sl (proc.dataLock);
        if (m == M_COMBI || m == M_EDIT_COMBI) proc.engine.setMode (m1::Engine::COMBI);
        if (m == M_PROG || m == M_EDIT_PROG)   proc.engine.setMode (m1::Engine::PROG);
    }
    uiMode = m;
    cursorIdx = isEditMode() ? 0 : -1;
    pendingDigit = -1;
    refreshLcd (true);
    repaint();
}

void M1010AudioProcessorEditor::setFieldValue (const Field& f, int v)
{
    v = juce::jlimit (f.lo, f.hi, v);
    int& r = f.ref();
    const int old = r;
    if (old == v) return;
    r = v;
    if (f.onChange) f.onChange (old, v);
    refreshLcd (false);
}

void M1010AudioProcessorEditor::stepValue (int delta)
{
    if (! isEditMode() && cursorIdx < 0)
    {
        const int cur = uiMode == M_COMBI ? proc.engine.curCombi.load() : proc.engine.curProg.load();
        selectPatch ((cur + delta + 100) % 100);
        return;
    }
    auto pages = buildPages();
    auto& pg = pages[(size_t) juce::jlimit (0, (int) pages.size() - 1, page[uiMode])];
    if (cursorIdx < 0 || cursorIdx >= (int) pg.fields.size()) return;
    const auto& f = pg.fields[(size_t) cursorIdx];
    setFieldValue (f, f.ref() + delta);
}

void M1010AudioProcessorEditor::selectPatch (int index)
{
    index = juce::jlimit (0, 99, index);
    {
        const juce::ScopedLock sl (proc.dataLock);
        if (uiMode == M_COMBI || uiMode == M_EDIT_COMBI) proc.engine.selectCombi (proc.engine.combiBank, index);
        else proc.engine.selectProgram (proc.engine.progBank, index);
    }
    refreshLcd (true);
}

void M1010AudioProcessorEditor::digitPressed (int d)
{
    if (isEditMode())
    {
        const int target = d == 0 ? 9 : d - 1;
        if (target < (int) buildPages().size()) { page[uiMode] = target; cursorIdx = 0; refreshLcd (true); }
        return;
    }
    if (pendingDigit < 0) { pendingDigit = d; showMessage ("Number: " + juce::String (d) + "_"); return; }
    const int num = pendingDigit * 10 + d;
    pendingDigit = -1;
    cursorIdx = -1;
    selectPatch (num);
    showMessage ({});
}

void M1010AudioProcessorEditor::showMessage (const juce::String& m)
{
    statusMsg = m; statusTime = juce::Time::getMillisecondCounter();
    repaint (360, 262, 540, 20);
}

// ---------------------------------------------------------------------------- menus & files
void M1010AudioProcessorEditor::showUtilityMenu()
{
    const int bank = bankForMode();
    const juce::String bankName = bank ? "CARD" : "INT";
    juce::PopupMenu m;
    m.addSectionHeader ("M-1010 data   (current bank: " + bankName + ")");
    m.addItem (1, "Import .syx / .zip / .mid into " + bankName + "...");
    juce::PopupMenu lib;
    const auto names = proc.libraryNames();
    for (int i = 0; i < names.size(); ++i) lib.addItem (1000 + i, names[i]);
    if (names.isEmpty()) lib.addItem (999, "(put .syx files in the repository's library folder)", false);
    m.addSubMenu ("Library -> " + bankName, lib);
    m.addSeparator();
    m.addItem (10, "Export current program (.syx)");
    m.addItem (11, "Export current combination (.syx)");
    m.addItem (12, "Export all programs, " + bankName + " (.syx)");
    m.addItem (13, "Export all combinations, " + bankName + " (.syx)");
    m.addItem (14, "Export all data, " + bankName + " (.syx)");
    m.addSeparator();
    m.addItem (20, "Export sequence (.mid)");
    m.addItem (21, "Clear all sequence tracks");
    m.addSeparator();
    juce::PopupMenu copyP, copyC;
    for (int grp = 0; grp < 10; ++grp)
    {
        juce::PopupMenu sp, sc;
        for (int i = grp * 10; i < grp * 10 + 10; ++i)
        {
            sp.addItem (2000 + i, "I" + juce::String (i).paddedLeft ('0', 2) + "  " + juce::String (m1::getName (proc.engine.progs[0][i].name)));
            sp.addItem (2100 + i, "C" + juce::String (i).paddedLeft ('0', 2) + "  " + juce::String (m1::getName (proc.engine.progs[1][i].name)));
            sc.addItem (3000 + i, "I" + juce::String (i).paddedLeft ('0', 2) + "  " + juce::String (m1::getName (proc.engine.combis[0][i].name)));
            sc.addItem (3100 + i, "C" + juce::String (i).paddedLeft ('0', 2) + "  " + juce::String (m1::getName (proc.engine.combis[1][i].name)));
        }
        copyP.addSubMenu (juce::String (grp * 10).paddedLeft ('0', 2) + "-" + juce::String (grp * 10 + 9).paddedLeft ('0', 2), sp);
        copyC.addSubMenu (juce::String (grp * 10).paddedLeft ('0', 2) + "-" + juce::String (grp * 10 + 9).paddedLeft ('0', 2), sc);
    }
    m.addSubMenu ("Write current program to", copyP);
    m.addSubMenu ("Write current combination to", copyC);
    m.addItem (30, "Rename current " + juce::String (uiMode == M_COMBI || uiMode == M_EDIT_COMBI ? "combination" : "program") + "...");
    m.addItem (31, "Restore factory sounds (INT bank)...");

    juce::Component::SafePointer<M1010AudioProcessorEditor> safeThis (this);
    m.showMenuAsync (juce::PopupMenu::Options(), [safeThis, bank] (int r)
    {
        if (safeThis == nullptr || r == 0) return;
        auto& ed = *safeThis;
        auto& pr = ed.proc;
        if (r == 1) ed.importDialog();
        else if (r >= 1000 && r < 2000) { ed.showMessage (pr.loadLibraryItem (r - 1000, bank)); ed.refreshLcd (true); }
        else if (r == 10) ed.exportDialog ("Export program", juce::String (m1::getName (pr.engine.currentProgram().name)) + ".syx", [&pr] { return pr.exportCurrentProgram(); });
        else if (r == 11) ed.exportDialog ("Export combination", juce::String (m1::getName (pr.engine.currentCombi().name)) + ".syx", [&pr] { return pr.exportCurrentCombi(); });
        else if (r == 12) ed.exportDialog ("Export all programs", "M-1010 programs.syx", [&pr, bank] { return pr.exportAllPrograms (bank); });
        else if (r == 13) ed.exportDialog ("Export all combinations", "M-1010 combinations.syx", [&pr, bank] { return pr.exportAllCombis (bank); });
        else if (r == 14) ed.exportDialog ("Export all data", "M-1010 all data.syx", [&pr, bank] { return pr.exportAllData (bank); });
        else if (r == 20) ed.exportSequenceDialog();
        else if (r == 21) { const juce::ScopedLock sl (pr.dataLock); for (int t = 0; t < 8; ++t) pr.engine.seq.clearTrack (t); pr.engine.allNotesOff (false); ed.showMessage ("Sequence cleared"); }
        else if (r >= 2000 && r < 2200)
        {
            const int dstBank = r >= 2100 ? 1 : 0, slot = (r - 2000) % 100;
            pr.engine.progs[dstBank][slot] = pr.engine.currentProgram();
            ed.showMessage ("Program written to " + juce::String (dstBank ? "C" : "I") + juce::String (slot).paddedLeft ('0', 2));
        }
        else if (r >= 3000 && r < 3200)
        {
            const int dstBank = r >= 3100 ? 1 : 0, slot = (r - 3000) % 100;
            pr.engine.combis[dstBank][slot] = pr.engine.currentCombi();
            ed.showMessage ("Combination written to " + juce::String (dstBank ? "C" : "I") + juce::String (slot).paddedLeft ('0', 2));
        }
        else if (r == 30) ed.renameDialog();
        else if (r == 31) ed.restoreFactoryDialog();
    });
}

void M1010AudioProcessorEditor::importDialog()
{
    chooser = std::make_unique<juce::FileChooser> ("Import M1 SysEx, zip or MIDI file",
                                                   juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                                   "*.syx;*.SYX;*.zip;*.mid;*.midi;*.txt");
    juce::Component::SafePointer<M1010AudioProcessorEditor> safeThis (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safeThis] (const juce::FileChooser& fc)
    {
        if (safeThis == nullptr) return;
        const auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        safeThis->showMessage (safeThis->proc.importFile (f, safeThis->bankForMode()).upToFirstOccurrenceOf ("\n", false, false));
        safeThis->refreshLcd (true);
    });
}

void M1010AudioProcessorEditor::exportDialog (const juce::String& title, const juce::String& defaultName, std::function<std::vector<uint8_t>()> make)
{
    const auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    chooser = std::make_unique<juce::FileChooser> (title, dir.getChildFile (juce::File::createLegalFileName (defaultName)), "*.syx");
    juce::Component::SafePointer<M1010AudioProcessorEditor> safeThis (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safeThis, make] (const juce::FileChooser& fc)
    {
        if (safeThis == nullptr) return;
        auto f = fc.getResult();
        if (f == juce::File()) return;
        if (! f.hasFileExtension ("syx")) f = f.withFileExtension ("syx");
        const auto bytes = make();
        safeThis->showMessage (safeThis->proc.writeFile (f, bytes) ? "Saved " + f.getFileName() + " (" + juce::String ((int) bytes.size()) + " bytes)" : "Could not write " + f.getFileName());
    });
}

void M1010AudioProcessorEditor::exportSequenceDialog()
{
    const auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    chooser = std::make_unique<juce::FileChooser> ("Export sequence", dir.getChildFile ("M-1010 sequence.mid"), "*.mid");
    juce::Component::SafePointer<M1010AudioProcessorEditor> safeThis (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safeThis] (const juce::FileChooser& fc)
    {
        if (safeThis == nullptr) return;
        auto f = fc.getResult();
        if (f == juce::File()) return;
        if (! f.hasFileExtension ("mid")) f = f.withFileExtension ("mid");
        safeThis->showMessage (safeThis->proc.exportSequence (f) ? "Saved " + f.getFileName() : "Could not write " + f.getFileName());
    });
}

void M1010AudioProcessorEditor::renameDialog()
{
    const bool combi = uiMode == M_COMBI || uiMode == M_EDIT_COMBI;
    const juce::String current (combi ? m1::getName (proc.engine.currentCombi().name) : m1::getName (proc.engine.currentProgram().name));
    renameWindow = std::make_unique<juce::AlertWindow> (combi ? "Rename combination" : "Rename program", "Up to 10 characters", juce::MessageBoxIconType::NoIcon);
    renameWindow->addTextEditor ("name", current, "Name:");
    if (auto* te = renameWindow->getTextEditor ("name")) te->setInputRestrictions (10);
    renameWindow->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    renameWindow->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<M1010AudioProcessorEditor> safeThis (this);
    renameWindow->enterModalState (true, juce::ModalCallbackFunction::create ([safeThis] (int r)
    {
        if (safeThis != nullptr) safeThis->renameDone (r);
    }), false);
}

void M1010AudioProcessorEditor::renameDone (int result)
{
    if (renameWindow != nullptr && result == 1)
    {
        const auto txt = renameWindow->getTextEditorContents ("name").toStdString();
        if (uiMode == M_COMBI || uiMode == M_EDIT_COMBI) m1::setName (proc.engine.currentCombi().name, txt);
        else m1::setName (proc.engine.currentProgram().name, txt);
        refreshLcd (true);
    }
    juce::Component::SafePointer<M1010AudioProcessorEditor> safeThis (this);
    juce::MessageManager::callAsync ([safeThis] { if (safeThis != nullptr) safeThis->renameWindow.reset(); });
}

void M1010AudioProcessorEditor::restoreFactoryDialog()
{
    juce::Component::SafePointer<M1010AudioProcessorEditor> safeThis (this);
    auto opts = juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::WarningIcon)
                                         .withTitle ("Restore factory sounds")
                                         .withMessage ("This replaces all 100 internal programs, 100 internal combinations and the drum kits. The CARD bank is kept.")
                                         .withButton ("Restore").withButton ("Cancel")
                                         .withAssociatedComponent (this);
    juce::AlertWindow::showAsync (opts, [safeThis] (int r)
    {
        if (safeThis == nullptr || r != 1) return;
        safeThis->proc.restoreFactory();
        safeThis->showMessage ("Factory sounds restored");
        safeThis->refreshLcd (true);
    });
}

bool M1010AudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (juce::File (f).hasFileExtension ("syx;zip;mid;midi;txt")) return true;
    return false;
}

void M1010AudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    juce::String last;
    for (auto& f : files) last = proc.importFile (juce::File (f), bankForMode());
    showMessage (last.upToFirstOccurrenceOf ("\n", false, false));
    refreshLcd (true);
}

// ---------------------------------------------------------------------------- timer / paint / layout
void M1010AudioProcessorEditor::timerCallback()
{
    refreshLcd (false);
    if (statusMsg.isNotEmpty() && juce::Time::getMillisecondCounter() - statusTime > 7000) { statusMsg.clear(); repaint (360, 262, 540, 20); }
    static int lastBeat = -1; static bool lastRec = false, lastPlay = false;
    const int beat = proc.beatLed.load();
    const bool rec = proc.engine.seq.recording, play = proc.engine.seq.playing;
    if (beat != lastBeat || rec != lastRec || play != lastPlay) { lastBeat = beat; lastRec = rec; lastPlay = play; repaint (bRec.getBounds().expanded (14).getUnion (bStart.getBounds().expanded (14))); }
}

void M1010AudioProcessorEditor::paint (juce::Graphics& g)
{
    // body
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff242528), 0, 0, kPanel, 0, 330, false));
    g.fillRect (0, 0, getWidth(), 335);
    g.setColour (kPanelDark); g.fillRect (0, 335, getWidth(), getHeight() - 335);
    g.setColour (juce::Colour (0xff2e2f33)); g.drawHorizontalLine (300, 0.0f, (float) getWidth());
    g.setColour (juce::Colour (0xff0c0c0d)); g.fillRect (0, 302, getWidth(), 4);

    g.setColour (kSilk); g.setFont (panelFont (9.5f));
    g.drawFittedText ("MASTER\nVOLUME", 50, 72, 70, 26, juce::Justification::centred, 2);

    // card slot
    g.drawText ("PROG/SEQ DATA", cardSlot.withY (cardSlot.getY() - 16).withHeight (14), juce::Justification::centred);
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (cardSlot.toFloat(), 2.0f);
    g.setColour (juce::Colour (0xff3a3b3f)); g.drawRoundedRectangle (cardSlot.toFloat(), 2.0f, 1.0f);

    // LCD bezel
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (lcdWindow.toFloat(), 4.0f);
    g.setColour (juce::Colour (0xff35363a)); g.drawRoundedRectangle (lcdWindow.toFloat(), 4.0f, 1.5f);
    g.setColour (kSilk); g.setFont (panelFont (9.0f));
    g.drawText ("VALUE", valueSlider.getX() - 6, lcdWindow.getBottom() - 14, valueSlider.getWidth() + 12, 12, juce::Justification::centred);
    g.drawText ("CURSOR POSITION", cursor[0].getX(), cursor[0].getBottom() + 2, cursor[7].getRight() - cursor[0].getX(), 12, juce::Justification::centred);

    // info + status lines
    g.setColour (kAmber); g.setFont (panelFont (11.0f, false));
    g.drawText (infoLine, 370, 64, 530, 18, juce::Justification::centredLeft, true);
    if (statusMsg.isNotEmpty()) { g.setColour (kAmber.brighter (0.2f)); g.drawText (statusMsg, 370, 264, 530, 16, juce::Justification::centredLeft, true); }

    // LEDs
    auto led = [&g] (juce::Rectangle<int> b, bool on)
    {
        juce::Rectangle<float> r ((float) b.getX() - 11.0f, (float) b.getCentreY() - 3.5f, 7.0f, 7.0f);
        g.setColour (on ? kLed : juce::Colour (0xff3a1612)); g.fillEllipse (r);
        if (on) { g.setColour (kLed.withAlpha (0.25f)); g.fillEllipse (r.expanded (3.0f)); }
    };
    const int bank = bankForMode();
    led (bInt.getBounds(), bank == 0); led (bCard.getBounds(), bank == 1);
    led (bCombi.getBounds(), uiMode == M_COMBI); led (bEditCombi.getBounds(), uiMode == M_EDIT_COMBI);
    led (bProg.getBounds(), uiMode == M_PROG); led (bEditProg.getBounds(), uiMode == M_EDIT_PROG);
    led (bSeq.getBounds(), uiMode == M_SEQ); led (bGlobal.getBounds(), uiMode == M_GLOBAL);
    led (bRec.getBounds(), proc.engine.seq.recording);
    led (bStart.getBounds(), proc.engine.seq.playing && (proc.beatLed.load() % 2 == 1));
    g.setColour (kSilk); g.setFont (panelFont (9.0f));
    g.drawText ("SEQ", bRec.getX(), bRec.getY() - 16, bRec.getWidth(), 12, juce::Justification::centred);

    // logo
    auto logo = juce::Rectangle<int> (1040, 24, 150, 160);
    g.setColour (juce::Colour (0xffd8dadf)); g.setFont (panelFont (44.0f));
    g.drawText ("M-1010", logo.removeFromTop (52), juce::Justification::centredRight);
    auto badge = logo.removeFromTop (18).withTrimmedLeft (20);
    g.setColour (juce::Colour (0xff8a9bb0)); g.fillRect (badge);
    g.setColour (juce::Colour (0xff3d6fd1)); g.fillRect (badge.removeFromRight (14).reduced (2));
    g.setColour (juce::Colours::white); g.setFont (panelFont (9.5f));
    g.drawText ("MUSIC WORKSTATION", badge.reduced (4, 0), juce::Justification::centredLeft);
    g.setColour (kSilk.withAlpha (0.75f)); g.setFont (panelFont (8.0f));
    g.drawFittedText ("AI SYNTHESIS SYSTEM\nVARIABLE DIGITAL FILTER\nMULTI DIGITAL EFFECTS\n8 TRACK SEQUENCER", logo.withTrimmedTop (6).withHeight (48), juce::Justification::topRight, 4);
}

void M1010AudioProcessorEditor::resized()
{
    masterVol.setBounds (70, 100, 30, 170);

    const int colA = 190, colB = 282, bw = 76, bh = 22;
    const int rows[4] { 100, 140, 180, 220 };
    bInt.setBounds (colA, rows[0], bw, bh);   bCard.setBounds (colB, rows[0], bw, bh);
    bCombi.setBounds (colA, rows[1], bw, bh); bEditCombi.setBounds (colB, rows[1], bw, bh);
    bProg.setBounds (colA, rows[2], bw, bh);  bEditProg.setBounds (colB, rows[2], bw, bh);
    bSeq.setBounds (colA, rows[3], bw, bh);   bGlobal.setBounds (colB, rows[3], bw, bh);

    cardSlot = { 560, 34, 180, 9 };
    lcdWindow = { 370, 88, 530, 132 };
    valueSlider.setBounds (380, 96, 26, 110);
    bUp.setBounds (414, 100, 46, 28);
    bDown.setBounds (414, 172, 46, 28);
    lcd.setBounds (470, 104, 360, 84);
    bPagePlus.setBounds (838, 100, 54, 28);
    bPageMinus.setBounds (838, 172, 54, 28);
    for (int i = 0; i < 8; ++i) cursor[i].setBounds (470 + i * 45, 226, 43, 18);

    const int kx = 918, ky = 92, kw = 38, kh = 28, gap = 5;
    const int order[3][3] { { 7, 8, 9 }, { 4, 5, 6 }, { 1, 2, 3 } };
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c) digits[order[r][c]].setBounds (kx + c * (kw + gap), ky + r * (kh + gap), kw, kh);
    bUtil.setBounds (kx, ky + 3 * (kh + gap), kw, kh);
    digits[0].setBounds (kx + (kw + gap), ky + 3 * (kh + gap), kw, kh);
    bName.setBounds (kx + 2 * (kw + gap), ky + 3 * (kh + gap), kw, kh);

    bRec.setBounds (1080, 210, 96, 24);
    bStart.setBounds (1080, 242, 96, 24);

    joystick.setBounds (18, 345, 150, 168);
    keyboard.setBounds (180, 345, getWidth() - 192, 168);
    keyboard.setKeyWidth ((float) (getWidth() - 192) / 36.0f);
}

void M1010AudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    if (cardSlot.expanded (10, 16).contains (e.getPosition())) showUtilityMenu();
}

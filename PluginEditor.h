#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace m1ui
{
// one editable value shown in the LCD (5 characters wide)
struct Field
{
    std::string label;                       // short label (line 1 in edit pages)
    std::string longName;                    // shown in the status line
    int lo = 0, hi = 99;
    std::function<int&()> ref;
    int fmt = 0;                             // see M1010AudioProcessorEditor::formatValue
    const std::vector<std::string>* names = nullptr;
    std::function<void (int, int)> onChange; // (old, new)
    char tag = 0;                            // performance-edit letter
};
struct Page { std::string title; std::vector<Field> fields; };

class PanelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PanelLookAndFeel();
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
};

class Lcd : public juce::Component
{
public:
    std::string line1, line2;
    int selected = -1;          // field 0..7, -1 = none
    bool nameSelected = false;  // program/combi number highlighted (play modes)
    bool editLayout = false;    // true: line1 holds labels
    std::function<void (int)> onFieldClick;   // field index, -1 for name area
    std::function<void (int)> onStep;         // +/- steps from drag/wheel
    std::function<void()> onNameDoubleClick;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    int dragAccum = 0, lastY = 0;
};

class Joystick : public juce::Component
{
public:
    explicit Joystick (M1010AudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { update (e); }
    void mouseDrag (const juce::MouseEvent& e) override { update (e); }
    void mouseUp (const juce::MouseEvent&) override { x = y = 0; proc.joyX = 0; proc.joyY = 0; repaint(); }
private:
    void update (const juce::MouseEvent& e);
    M1010AudioProcessor& proc;
    float x = 0, y = 0;
};
} // namespace m1ui

class M1010AudioProcessorEditor : public juce::AudioProcessorEditor,
                                  public juce::FileDragAndDropTarget,
                                  private juce::Timer
{
public:
    explicit M1010AudioProcessorEditor (M1010AudioProcessor&);
    ~M1010AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

    enum UiMode { M_COMBI = 0, M_EDIT_COMBI, M_PROG, M_EDIT_PROG, M_SEQ, M_GLOBAL };

private:
    M1010AudioProcessor& proc;
    m1ui::PanelLookAndFeel lnf;
    m1ui::Lcd lcd;
    m1ui::Joystick joystick;
    juce::MidiKeyboardComponent keyboard;
    juce::Slider masterVol, valueSlider;
    juce::TextButton bInt { "INT" }, bCard { "CARD" }, bCombi { "COMBI" }, bEditCombi { "EDIT COMB" },
                     bProg { "PROG" }, bEditProg { "EDIT PROG" }, bSeq { "SEQ" }, bGlobal { "GLOBAL" };
    juce::TextButton bUp { "UP" }, bDown { "DOWN" }, bPagePlus { "PAGE +" }, bPageMinus { "PAGE -" };
    juce::TextButton cursor[8];
    juce::TextButton digits[10];
    juce::TextButton bUtil { "UTILITY" }, bName { "NAME" }, bRec { "REC" }, bStart { "START/STOP" };
    juce::Rectangle<int> cardSlot, lcdWindow;

    int uiMode = M_PROG;
    int page[6] {};
    int cursorIdx = -1;
    int pendingDigit = -1;
    int kitSel = 0, instSel = 0, clearFlag = 0;
    bool sliderInternal = false;
    juce::String statusMsg, infoLine; juce::uint32 statusTime = 0;
    std::string lastL1, lastL2; int lastSel = -2;

    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AlertWindow> renameWindow;

    // pages
    std::vector<m1ui::Page> buildPages();
    m1ui::Page playPage();
    std::vector<m1ui::Page> programPages();
    std::vector<m1ui::Page> combiPages();
    std::vector<m1ui::Page> seqPages();
    std::vector<m1ui::Page> globalPages();
    void addFxPages (std::vector<m1ui::Page>& pages, std::function<m1::FxParams&()> fx);
    std::string formatValue (const m1ui::Field& f, int v, bool full);
    bool isEditMode() const { return uiMode == M_EDIT_COMBI || uiMode == M_EDIT_PROG || uiMode == M_SEQ || uiMode == M_GLOBAL; }
    int bankForMode() const;

    void refreshLcd (bool force);
    void setUiMode (int m);
    void stepValue (int delta);
    void setFieldValue (const m1ui::Field& f, int v);
    void selectPatch (int index);
    void digitPressed (int d);
    void showMessage (const juce::String& m);

    // menus / files
    void showUtilityMenu();
    void importDialog();
    void exportDialog (const juce::String& title, const juce::String& defaultName, std::function<std::vector<uint8_t>()> make);
    void exportSequenceDialog();
    void renameDialog();
    void renameDone (int result);
    void restoreFactoryDialog();

    void timerCallback() override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (M1010AudioProcessorEditor)
};

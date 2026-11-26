#pragma once
#include <JuceHeader.h>
#include "m1/M1Engine.h"
#include "m1/M1SysEx.h"
#include "m1/M1Factory.h"

class M1010AudioProcessor : public juce::AudioProcessor
{
public:
    M1010AudioProcessor();
    ~M1010AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "M-1010"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---------------------------------------------------------------- shared with the panel
    m1::Engine engine;
    juce::MidiKeyboardState keyboardState;
    juce::CriticalSection dataLock;
    std::atomic<float> joyX { 0.0f }, joyY { 0.0f };
    std::atomic<int> beatLed { 0 };

    // import / export (call from the message thread)
    juce::String importData (const juce::MemoryBlock& data, int bank, const juce::String& sourceName);
    juce::String importFile (const juce::File& f, int bank);
    bool writeFile (const juce::File& f, const std::vector<uint8_t>& bytes);
    std::vector<uint8_t> exportCurrentProgram();
    std::vector<uint8_t> exportCurrentCombi();
    std::vector<uint8_t> exportAllPrograms (int bank);
    std::vector<uint8_t> exportAllCombis (int bank);
    std::vector<uint8_t> exportAllData (int bank);
    bool exportSequence (const juce::File& f);
    juce::String importSequence (const juce::File& f);
    void restoreFactory();

    // sequencer transport
    void seqStartStop();
    void seqToggleRecord();

    // built-in library (.syx files packed in at build time)
    juce::StringArray libraryNames();
    juce::String loadLibraryItem (int index, int bank);

private:
    float lastJoyX = 0.0f, lastJoyY = 0.0f;
    bool seqWasPlaying = false;
    void applyJoystick();
    void renderSegment (juce::AudioBuffer<float>& buffer, int start, int len);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (M1010AudioProcessor)
};

#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

struct GsfLook : juce::LookAndFeel_V4 {
    GsfLook();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

class GsfEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit GsfEditor(GsfProcessor&);
    ~GsfEditor() override;
    void resized() override;
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colours::black); }

private:
    struct Board : juce::Component { GsfEditor& e; Board(GsfEditor& x) : e(x) {} void paint(juce::Graphics& g) override { e.drawBoard(g); } };
    using APVTS = juce::AudioProcessorValueTreeState;

    void timerCallback() override;
    void drawBoard(juce::Graphics&);
    void addKnob(int id, const juce::String& text, int x, int y, int w);
    void addSwitch(int id, const juce::String& text, int x, int y, int w, int h);
    void addList(int id, int x, int y, int w);
    void choosePreset(int index);
    void chooseFile(bool saving);
    juce::File presetFolder() const;

    GsfProcessor& proc;
    GsfLook look;
    Board board { *this };
    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::ToggleButton> switches;
    juce::OwnedArray<juce::ComboBox> lists;
    juce::OwnedArray<juce::TextButton> buttons;
    juce::OwnedArray<APVTS::SliderAttachment> knobLinks;
    juce::OwnedArray<APVTS::ButtonAttachment> switchLinks;
    juce::OwnedArray<APVTS::ComboBoxAttachment> listLinks;
    juce::ComboBox presetBox;
    std::unique_ptr<juce::FileChooser> chooser;
    float inLevel = 0, outLevel = 0;
};

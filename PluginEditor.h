#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include <array>
#include <functional>
#include <memory>

class DaydreamLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DaydreamLookAndFeel();

    static juce::Font getGaramondFont (float height, bool isBold = false);
    static juce::Font getInterFont (float height, bool isBold = false);

    // Supports both 128-frame Blender filmstrip sprites and procedural Jazz Bass fallback
    void setKnobSpriteStrips (const juce::Image& largeStrip, int largeFrames,
                              const juce::Image& smallStrip, int smallFrames);

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    juce::Font getPopupMenuFont() override;

private:
    juce::Image largeKnobStrip;
    juce::Image smallKnobStrip;
    int numLargeFrames = 0;
    int numSmallFrames = 0;
};

class JazzBassKnob : public juce::Component
{
public:
    JazzBassKnob (juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& paramID,
                  const juce::String& unitText,
                  bool isLargeKnob = false);

    void resized() override;
    void paint (juce::Graphics&) override {}

private:
    juce::Slider slider;
    juce::Label valueLabel;
    juce::String unit;
    bool large;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    void updateValueText();
};

class DraggableTrimReadout : public juce::Component
{
public:
    DraggableTrimReadout (juce::AudioProcessorValueTreeState& apvts,
                          const juce::String& paramID,
                          const juce::String& shortTitle);

    void paint (juce::Graphics& g) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

    std::function<void (double totalDelta, bool isAnchorReset)> onShiftDrag;

private:
    juce::AudioProcessorValueTreeState& state;
    juce::String parameterID;
    juce::String titleText;

    juce::Slider hiddenSlider;
    juce::Label valueLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    double anchorVal    = 0.0;
    float anchorY       = 0.0f;
    bool wasShiftHeld   = false;
    bool isDragging     = false;

    void updateText();
};

class DaydreamAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit DaydreamAudioProcessorEditor (DaydreamAudioProcessor&);
    ~DaydreamAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Base 500-series reference resolution (9 : 17 locked aspect ratio)
    static constexpr int baseWidth  = 360;
    static constexpr int baseHeight = 680;

private:
    DaydreamAudioProcessor& audioProcessor;
    DaydreamLookAndFeel daydreamLnf;

    // Optional Blender-rendered Faceplate Image (loaded from disk or BinaryData when present)
    juce::Image faceplateImage;

    // Unified Header Controls
    DraggableTrimReadout inTrimReadout;
    DraggableTrimReadout outTrimReadout;

    juce::ToggleButton engageBtn { "IN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> engageAttachment;

    juce::ComboBox osSelector;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osAttachment;

    juce::ComboBox sizeSelector;

    // Band 4 (Top): High Air Shelf
    JazzBassKnob highGainKnob;
    JazzBassKnob highFreqKnob;

    // Band 3: High-Mid RC Tube Bell
    JazzBassKnob hmGainKnob;
    JazzBassKnob hmFreqKnob;
    JazzBassKnob hmQKnob;

    // Band 2: Low-Mid WDF Inductor
    JazzBassKnob lmGainKnob;
    JazzBassKnob lmFreqKnob;
    JazzBassKnob lmQKnob;

    // Band 1 (Bottom): Low Shelf
    JazzBassKnob lowGainKnob;
    JazzBassKnob lowFreqKnob;

    juce::Rectangle<int> headerBarBounds;
    juce::Rectangle<int> footerLogoBounds;
    juce::Rectangle<int> footerMeterBounds;

    float smoothInDb    = -60.0f;
    float smoothOutDb   = -60.0f;
    float smoothHeat    = 0.0f;

    float shiftAnchorIn  = 0.0f;
    float shiftAnchorOut = 0.0f;

    void timerCallback() override;
    void loadBlenderAssets();
    void applySizePreset (int presetIndex);
    void linkTrimPair (bool draggingInput, double totalDelta, bool isAnchorReset);
    void drawUnifiedHeader (juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawFooterMeters (juce::Graphics& g, juce::Rectangle<int> bounds);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DaydreamAudioProcessorEditor)
};
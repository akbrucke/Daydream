#include "PluginEditor.h"
#include <cmath>

namespace DaydreamPalette
{
    const juce::Colour chassisEspresso = juce::Colour::fromString ("FF1F1917"); // #1F1917 fallback faceplate
    const juce::Colour overlayWell     = juce::Colour::fromString ("B814100F"); // Translucent dark glass for readouts/meters
    const juce::Colour accentParchment = juce::Colour::fromString ("FFD7D5D5"); // #D7D5D5 text & accents
    const juce::Colour accentMuted     = juce::Colour::fromString ("FFB4ACAC");
    const juce::Colour mercuryInk      = juce::Colour::fromString ("FFC5C5C9"); // #C5C5C9 faceplate ink match
    const juce::Colour knobBakelite    = juce::Colour::fromString ("FF141212");
    const juce::Colour knobFluteShade  = juce::Colour::fromString ("FF262222");
    const juce::Colour tubeFilament    = juce::Colour::fromString ("FFE87A3E");
}

juce::Font DaydreamLookAndFeel::getGaramondFont (float height, bool isBold)
{
    static const juce::Typeface::Ptr garamondTypeface = juce::Typeface::createSystemTypefaceFor (
        BinaryData::EBGaramond_ttf, BinaryData::EBGaramond_ttfSize);

    auto options = juce::FontOptions (garamondTypeface).withHeight (height);
    if (isBold)
        options = options.withStyle ("Bold");

    return juce::Font (options);
}

juce::Font DaydreamLookAndFeel::getInterFont (float height, bool isBold)
{
    static const juce::Typeface::Ptr interTypeface = juce::Typeface::createSystemTypefaceFor (
        BinaryData::Inter_ttf, BinaryData::Inter_ttfSize);

    auto options = juce::FontOptions (interTypeface).withHeight (height);
    if (isBold)
        options = options.withStyle ("Bold");

    return juce::Font (options);
}

DaydreamLookAndFeel::DaydreamLookAndFeel()
{
    setColour (juce::Label::textColourId, DaydreamPalette::accentParchment);
    setColour (juce::PopupMenu::backgroundColourId, DaydreamPalette::chassisEspresso);
    setColour (juce::PopupMenu::textColourId, DaydreamPalette::accentParchment);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour::fromString ("FF4D2B2C"));
    setColour (juce::PopupMenu::highlightedTextColourId, DaydreamPalette::accentParchment);
}

void DaydreamLookAndFeel::setKnobSpriteStrips (const juce::Image& largeStrip, int largeFrames,
                                               const juce::Image& smallStrip, int smallFrames)
{
    largeKnobStrip = largeStrip;
    numLargeFrames = largeFrames;
    smallKnobStrip = smallStrip;
    numSmallFrames = smallFrames;
}

void DaydreamLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider& slider)
{
    const bool isLarge = slider.getProperties().getWithDefault ("isLargeKnob", false);
    const auto& activeStrip = (isLarge && largeKnobStrip.isValid()) ? largeKnobStrip : smallKnobStrip;
    const int activeFrames  = (isLarge && largeKnobStrip.isValid()) ? numLargeFrames : numSmallFrames;

    // 1. If a Blender filmstrip sprite sheet is loaded, draw the exact frame at high-quality resampling
    if (activeStrip.isValid() && activeFrames > 1)
    {
        const int frameIdx = juce::jlimit (0, activeFrames - 1,
            static_cast<int> (std::round (sliderPos * static_cast<float> (activeFrames - 1))));

        const int frameW = activeStrip.getWidth();
        const int frameH = activeStrip.getHeight() / activeFrames;
        const int srcY   = frameIdx * frameH;

        const float drawSize = static_cast<float> (std::min (width, height));
        const float dstX     = x + (width - drawSize) * 0.5f;
        const float dstY     = y + (height - drawSize) * 0.5f;

        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (activeStrip,
                     static_cast<int> (std::round (dstX)),
                     static_cast<int> (std::round (dstY)),
                     static_cast<int> (std::round (drawSize)),
                     static_cast<int> (std::round (drawSize)),
                     0, srcY, frameW, frameH);
        return;
    }

    // 2. Procedural Skeuomorphic Fender Jazz Bass Witch-Hat Fallback
    const float radius  = std::min (width, height) * 0.5f - 3.0f;
    const float centreX = x + width * 0.5f;
    const float centreY = y + height * 0.5f;
    const float angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float prop = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float a    = rotaryStartAngle + prop * (rotaryEndAngle - rotaryStartAngle);
        const float rIn  = radius + 0.8f;
        const float rOut = radius + (i == 0 || i == 5 || i == 10 ? 3.2f : 2.0f);

        g.setColour (DaydreamPalette::accentParchment.withAlpha (i == 5 ? 0.70f : 0.30f));
        g.drawLine (centreX + rIn * std::sin (a),  centreY - rIn * std::cos (a),
                    centreX + rOut * std::sin (a), centreY - rOut * std::cos (a), 1.0f);
    }

    const float skirtR = radius - 1.5f;
    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.fillEllipse (centreX - skirtR + 2.0f, centreY - skirtR + 3.5f, skirtR * 2.0f, skirtR * 2.0f);

    juce::ColourGradient skirtGrad (DaydreamPalette::knobFluteShade, centreX - skirtR * 0.5f, centreY - skirtR * 0.6f,
                                    DaydreamPalette::knobBakelite,   centreX + skirtR * 0.6f, centreY + skirtR * 0.7f, true);
    g.setGradientFill (skirtGrad);
    g.fillEllipse (centreX - skirtR, centreY - skirtR, skirtR * 2.0f, skirtR * 2.0f);

    g.setColour (DaydreamPalette::accentParchment.withAlpha (0.20f));
    g.drawEllipse (centreX - skirtR + 0.5f, centreY - skirtR + 0.5f,
                   (skirtR - 0.5f) * 2.0f, (skirtR - 0.5f) * 2.0f, 1.0f);

    const float barrelR = skirtR * 0.72f;
    constexpr int flutes = 8;
    for (int f = 0; f < flutes; ++f)
    {
        const float fa = angle + (static_cast<float> (f) / flutes) * juce::MathConstants<float>::twoPi;
        const float fx = centreX + (barrelR * 0.86f) * std::sin (fa);
        const float fy = centreY - (barrelR * 0.86f) * std::cos (fa);
        const float notchR = barrelR * 0.22f;

        g.setColour (DaydreamPalette::chassisEspresso.withAlpha (0.65f));
        g.fillEllipse (fx - notchR, fy - notchR, notchR * 2.0f, notchR * 2.0f);
    }

    juce::ColourGradient capGrad (DaydreamPalette::knobFluteShade.brighter (0.12f), centreX, centreY - barrelR,
                                  DaydreamPalette::knobBakelite, centreX, centreY + barrelR, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (centreX - barrelR, centreY - barrelR, barrelR * 2.0f, barrelR * 2.0f);

    juce::Path pointer;
    const float pStart = barrelR * 0.18f;
    const float pEnd   = skirtR - 1.5f;
    pointer.startNewSubPath (centreX + pStart * std::sin (angle), centreY - pStart * std::cos (angle));
    pointer.lineTo          (centreX + pEnd   * std::sin (angle), centreY - pEnd   * std::cos (angle));

    g.setColour (DaydreamPalette::accentParchment);
    g.strokePath (pointer, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void DaydreamLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                        int, int, int, int, juce::ComboBox& box)
{
    if (box.isMouseOverOrDragging())
    {
        g.setColour (DaydreamPalette::accentParchment.withAlpha (0.06f));
        g.fillRect (0, 0, width, height);
    }

    const float arrowX = width - 10.0f;
    const float arrowY = height * 0.5f;
    juce::Path p;
    p.startNewSubPath (arrowX - 2.6f, arrowY - 1.3f);
    p.lineTo          (arrowX,        arrowY + 1.6f);
    p.lineTo          (arrowX + 2.6f, arrowY - 1.3f);
    g.setColour (DaydreamPalette::accentMuted);
    g.strokePath (p, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void DaydreamLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (4, 0, box.getWidth() - 18, box.getHeight());
    label.setFont (getInterFont (9.5f, true));
    label.setJustificationType (juce::Justification::centred);
}

void DaydreamLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                            bool shouldDrawButtonAsHighlighted, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    const bool on = button.getToggleState();

    if (on)
    {
        g.setColour (juce::Colour::fromString ("704D2B2C"));
        g.fillRect (bounds);
    }
    else if (shouldDrawButtonAsHighlighted)
    {
        g.setColour (DaydreamPalette::accentParchment.withAlpha (0.06f));
        g.fillRect (bounds);
    }

    const float ledR = 2.4f;
    const float ledX = bounds.getX() + 11.0f;
    const float ledY = bounds.getCentreY();
    g.setColour (on ? DaydreamPalette::tubeFilament : DaydreamPalette::accentMuted.withAlpha (0.35f));
    g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);

    g.setColour (on ? DaydreamPalette::accentParchment : DaydreamPalette::accentMuted);
    g.setFont (getInterFont (9.5f, true));
    g.drawText (button.getButtonText(), bounds.withTrimmedLeft (10.0f), juce::Justification::centred);
}

juce::Font DaydreamLookAndFeel::getPopupMenuFont()
{
    return getInterFont (10.5f, false);
}

//==============================================================================
JazzBassKnob::JazzBassKnob (juce::AudioProcessorValueTreeState& apvts,
                            const juce::String& paramID,
                            const juce::String& unitText,
                            bool isLargeKnob)
    : unit (unitText), large (isLargeKnob)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setMouseDragSensitivity (165);
    slider.getProperties().set ("isLargeKnob", large);
    slider.onValueChange = [this] { updateValueText(); };
    addAndMakeVisible (slider);

    valueLabel.setJustificationType (juce::Justification::centred);
    valueLabel.setFont (DaydreamLookAndFeel::getInterFont (9.5f, true));
    valueLabel.setColour (juce::Label::textColourId, DaydreamPalette::mercuryInk.withAlpha (0.95f));
    valueLabel.setColour (juce::Label::textWhenEditingColourId, DaydreamPalette::mercuryInk);
    valueLabel.setColour (juce::Label::backgroundWhenEditingColourId, juce::Colours::black.withAlpha (0.65f));
    valueLabel.setColour (juce::Label::outlineWhenEditingColourId, DaydreamPalette::mercuryInk.withAlpha (0.45f));
    valueLabel.setEditable (false, true, false);
    valueLabel.onTextChange = [this]
    {
        const double typed = valueLabel.getText().getDoubleValue();
        slider.setValue (typed, juce::sendNotificationSync);
        updateValueText();
    };
    addAndMakeVisible (valueLabel);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramID, slider);
    updateValueText();
}

void JazzBassKnob::updateValueText()
{
    const double val = slider.getValue();

    if (unit == "Q")
    {
        valueLabel.setText (juce::String (val, 2), juce::dontSendNotification);
        return;
    }

    if (unit == "Hz")
    {
        if (val >= 1000.0)
            valueLabel.setText (juce::String (val / 1000.0, 2) + "k", juce::dontSendNotification);
        else
            valueLabel.setText (juce::String (std::round (val), 0), juce::dontSendNotification);
        return;
    }

    juce::String txt (val, 1);
    if (val > 0.05)
        txt = "+" + txt;

    valueLabel.setText (txt, juce::dontSendNotification);
}

void JazzBassKnob::resized()
{
    auto b = getLocalBounds();
    valueLabel.setBounds (b.removeFromBottom (13));
    slider.setBounds (b);
}

//==============================================================================
DraggableTrimReadout::DraggableTrimReadout (juce::AudioProcessorValueTreeState& apvts,
                                            const juce::String& paramID,
                                            const juce::String& shortTitle)
    : state (apvts), parameterID (paramID), titleText (shortTitle)
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);

    hiddenSlider.onValueChange = [this] { updateText(); };
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        apvts, paramID, hiddenSlider);

    valueLabel.setJustificationType (juce::Justification::centredRight);
    valueLabel.setFont (DaydreamLookAndFeel::getInterFont (9.5f, true));
    valueLabel.setColour (juce::Label::textColourId, DaydreamPalette::accentParchment);
    valueLabel.setEditable (false, true, false);
    valueLabel.setInterceptsMouseClicks (false, true);
    valueLabel.onTextChange = [this]
    {
        const double typed = juce::jlimit (-12.0, 12.0, valueLabel.getText().getDoubleValue());
        if (auto* param = state.getParameter (parameterID))
            param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (typed)));
        updateText();
    };
    addAndMakeVisible (valueLabel);
    updateText();
}

void DraggableTrimReadout::updateText()
{
    const double val = hiddenSlider.getValue();
    juce::String txt (val, 1);
    if (val > 0.05)
        txt = "+" + txt;

    valueLabel.setText (txt, juce::dontSendNotification);
}

void DraggableTrimReadout::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown())
    {
        valueLabel.showEditor();
        return;
    }

    isDragging   = true;
    anchorVal    = hiddenSlider.getValue();
    anchorY      = e.position.y;
    wasShiftHeld = e.mods.isShiftDown();

    if (wasShiftHeld && onShiftDrag)
        onShiftDrag (0.0, true);

    repaint();
}

void DraggableTrimReadout::mouseDrag (const juce::MouseEvent& e)
{
    if (! isDragging)
        return;

    const bool shiftNow = e.mods.isShiftDown();
    if (shiftNow != wasShiftHeld)
    {
        wasShiftHeld = shiftNow;
        anchorVal    = hiddenSlider.getValue();
        anchorY      = e.position.y;
        if (shiftNow && onShiftDrag)
            onShiftDrag (0.0, true);
    }

    const double deltaDb = static_cast<double> (anchorY - e.position.y) * (24.0 / 140.0);
    const double clamped = juce::jlimit (-12.0, 12.0, anchorVal + deltaDb);

    if (auto* param = state.getParameter (parameterID))
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (clamped)));

    if (shiftNow && onShiftDrag)
        onShiftDrag (hiddenSlider.getValue() - anchorVal, false);
}

void DraggableTrimReadout::mouseUp (const juce::MouseEvent&)
{
    isDragging   = false;
    wasShiftHeld = false;
    repaint();
}

void DraggableTrimReadout::mouseDoubleClick (const juce::MouseEvent&)
{
    if (auto* param = state.getParameter (parameterID))
        param->setValueNotifyingHost (param->convertTo0to1 (0.0f));
}

void DraggableTrimReadout::paint (juce::Graphics& g)
{
    auto b = getLocalBounds();
    if (isDragging)
    {
        g.setColour (juce::Colour::fromString ("704D2B2C"));
        g.fillRect (b);
    }

    g.setColour (DaydreamPalette::accentMuted);
    g.setFont (DaydreamLookAndFeel::getInterFont (8.5f, true));
    g.drawText (titleText, b.reduced (7, 0), juce::Justification::centredLeft);
}

void DraggableTrimReadout::resized()
{
    valueLabel.setBounds (getLocalBounds().reduced (7, 0));
}

//==============================================================================
DaydreamAudioProcessorEditor::DaydreamAudioProcessorEditor (DaydreamAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      inTrimReadout  (p.apvts, "inGain",  "IN"),
      outTrimReadout (p.apvts, "outTrim", "OUT"),
      highGainKnob   (p.apvts, "highGain", "dB", true),
      highFreqKnob   (p.apvts, "highFreq", "Hz", false),
      hmGainKnob     (p.apvts, "hmGain",   "dB", true),
      hmFreqKnob     (p.apvts, "hmFreq",   "Hz", false),
      hmQKnob        (p.apvts, "hmQ",      "Q",  false),
      lmGainKnob     (p.apvts, "lmGain",   "dB", true),
      lmFreqKnob     (p.apvts, "lmFreq",   "Hz", false),
      lmQKnob        (p.apvts, "lmQ",      "Q",  false),
      lowGainKnob    (p.apvts, "lowGain",  "dB", true),
      lowFreqKnob    (p.apvts, "lowFreq",  "Hz", false)
{
    setLookAndFeel (&daydreamLnf);
    loadBlenderAssets();

    addAndMakeVisible (inTrimReadout);
    addAndMakeVisible (outTrimReadout);

    inTrimReadout.onShiftDrag  = [this] (double d, bool reset) { linkTrimPair (true,  d, reset); };
    outTrimReadout.onShiftDrag = [this] (double d, bool reset) { linkTrimPair (false, d, reset); };

    engageAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        p.apvts, "bypass", engageBtn);
    addAndMakeVisible (engageBtn);

    osSelector.addItemList ({ "8x", "16x" }, 1);
    osAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        p.apvts, "oversampling", osSelector);
    addAndMakeVisible (osSelector);

    // Calibrated UI Scale Presets (locked 360:680 aspect ratio)
    sizeSelector.addItemList ({ "85%", "100%", "125%", "150%" }, 1);
    sizeSelector.setSelectedId (2, juce::dontSendNotification); // 100% default (360 x 680)
    sizeSelector.onChange = [this]
    {
        const int idx = sizeSelector.getSelectedItemIndex();
        if (idx >= 0)
            applySizePreset (idx);
    };
    addAndMakeVisible (sizeSelector);

    for (auto* k : { &highGainKnob, &highFreqKnob,
                     &hmGainKnob, &hmFreqKnob, &hmQKnob,
                     &lmGainKnob, &lmFreqKnob, &lmQKnob,
                     &lowGainKnob, &lowFreqKnob })
    {
        addAndMakeVisible (k);
    }

    // Lock 9 : 17 aspect ratio so Blender faceplate renders never stretch or crop
    setResizable (true, true);
    if (auto* boundsConstrainer = getConstrainer())
    {
        boundsConstrainer->setFixedAspectRatio (static_cast<double> (baseWidth) / static_cast<double> (baseHeight));
        boundsConstrainer->setSizeLimits (static_cast<int> (baseWidth * 0.75),
                                          static_cast<int> (baseHeight * 0.75),
                                          static_cast<int> (baseWidth * 2.0),
                                          static_cast<int> (baseHeight * 2.0));
    }

    setSize (baseWidth, baseHeight);
    startTimerHz (60);
}

DaydreamAudioProcessorEditor::~DaydreamAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DaydreamAudioProcessorEditor::loadBlenderAssets()
{
    const auto exeDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    const std::array<juce::File, 2> searchDirs {
        exeDir,
        exeDir.getChildFile ("Resources")
    };

    // 1. Faceplate (disk override -> embedded BinaryData fallback)
    for (const auto& dir : searchDirs)
    {
        const auto fpFile = dir.getChildFile ("Faceplate.png");
        if (fpFile.existsAsFile())
        {
            faceplateImage = juce::ImageFileFormat::loadFrom (fpFile);
            break;
        }
    }

    if (! faceplateImage.isValid())
    {
        faceplateImage = juce::ImageCache::getFromMemory (
            BinaryData::Faceplate_png, BinaryData::Faceplate_pngSize);
    }

    // 2. 128-frame Knob Filmstrips (disk override -> embedded BinaryData fallback)
    juce::Image largeStrip, smallStrip;
    for (const auto& dir : searchDirs)
    {
        if (! largeStrip.isValid() && dir.getChildFile ("KnobLargeStrip.png").existsAsFile())
            largeStrip = juce::ImageFileFormat::loadFrom (dir.getChildFile ("KnobLargeStrip.png"));

        if (! smallStrip.isValid() && dir.getChildFile ("KnobSmallStrip.png").existsAsFile())
            smallStrip = juce::ImageFileFormat::loadFrom (dir.getChildFile ("KnobSmallStrip.png"));
    }

    if (! largeStrip.isValid())
    {
        largeStrip = juce::ImageCache::getFromMemory (
            BinaryData::KnobLargeStrip_png, BinaryData::KnobLargeStrip_pngSize);
    }

    if (! smallStrip.isValid())
    {
        smallStrip = juce::ImageCache::getFromMemory (
            BinaryData::KnobSmallStrip_png, BinaryData::KnobSmallStrip_pngSize);
    }

    if (largeStrip.isValid() || smallStrip.isValid())
        daydreamLnf.setKnobSpriteStrips (largeStrip, 128, smallStrip, 128);
}

void DaydreamAudioProcessorEditor::applySizePreset (int presetIndex)
{
    constexpr std::array<float, 4> scales { 0.85f, 1.0f, 1.25f, 1.50f };
    const float s = scales[static_cast<size_t> (juce::jlimit (0, 3, presetIndex))];
    setSize (static_cast<int> (std::round (baseWidth * s)),
             static_cast<int> (std::round (baseHeight * s)));
}

void DaydreamAudioProcessorEditor::linkTrimPair (bool draggingInput, double totalDelta, bool isAnchorReset)
{
    if (isAnchorReset)
    {
        shiftAnchorIn  = audioProcessor.apvts.getRawParameterValue ("inGain")->load();
        shiftAnchorOut = audioProcessor.apvts.getRawParameterValue ("outTrim")->load();
        return;
    }

    const char* partnerId = draggingInput ? "outTrim" : "inGain";
    const float anchor    = draggingInput ? shiftAnchorOut : shiftAnchorIn;

    if (auto* param = audioProcessor.apvts.getParameter (partnerId))
    {
        const float invertedTarget = juce::jlimit (-12.0f, 12.0f, anchor - static_cast<float> (totalDelta));
        param->setValueNotifyingHost (param->convertTo0to1 (invertedTarget));
    }
}

void DaydreamAudioProcessorEditor::timerCallback()
{
    const float rawIn   = audioProcessor.meterInDb.load();
    const float rawOut  = audioProcessor.meterOutDb.load();
    const float rawHeat = audioProcessor.tubeHeatLevel.load();

    smoothInDb  = (rawIn > smoothInDb)   ? rawIn  : (smoothInDb  * 0.85f + rawIn  * 0.15f);
    smoothOutDb = (rawOut > smoothOutDb) ? rawOut : (smoothOutDb * 0.85f + rawOut * 0.15f);
    smoothHeat  = (rawHeat > smoothHeat) ? (smoothHeat * 0.4f + rawHeat * 0.6f) : (smoothHeat * 0.88f + rawHeat * 0.12f);

    repaint();
}

void DaydreamAudioProcessorEditor::resized()
{
    const float W = static_cast<float> (getWidth());
    const float H = static_cast<float> (getHeight());

    auto placeNorm = [W, H] (juce::Component& c, float cx, float cy, float nw, float nh)
    {
        const int w = static_cast<int> (std::round (nw * W));
        const int h = static_cast<int> (std::round (nh * H));
        const int x = static_cast<int> (std::round (cx * W - w * 0.5f));
        const int y = static_cast<int> (std::round (cy * H - h * 0.5f));
        c.setBounds (x, y, w, h);
    };

    // 1. Unified Top Header Strip (aligned with footer margins 0.04 -> 0.96)
    headerBarBounds = juce::Rectangle<int> (
        static_cast<int> (std::round (0.04f * W)),
        static_cast<int> (std::round (0.018f * H)),
        static_cast<int> (std::round (0.92f * W)),
        static_cast<int> (std::round (0.036f * H)));

    auto row = headerBarBounds.reduced (1, 1);
    const int totalW = row.getWidth();
    const int inW    = static_cast<int> (std::round (totalW * 0.235f));
    const int outW   = static_cast<int> (std::round (totalW * 0.255f));
    const int engW   = static_cast<int> (std::round (totalW * 0.165f));
    const int osW    = static_cast<int> (std::round (totalW * 0.165f));

    inTrimReadout.setBounds  (row.removeFromLeft (inW));
    outTrimReadout.setBounds (row.removeFromLeft (outW));
    engageBtn.setBounds      (row.removeFromLeft (engW));
    osSelector.setBounds     (row.removeFromLeft (osW));
    sizeSelector.setBounds   (row);

    // 2. Band 4 (Top): AIR SHELF (y ≈ 0.180, shifted +0.015 down)
    placeNorm (highGainKnob, 0.28f, 0.180f, 0.28f, 0.165f);
    placeNorm (highFreqKnob, 0.72f, 0.180f, 0.22f, 0.135f);

    // 3. Band 3: HIGH-MID TUBE BELL (y ≈ 0.380, shifted +0.015 down)
    placeNorm (hmGainKnob,   0.23f, 0.380f, 0.28f, 0.165f);
    placeNorm (hmFreqKnob,   0.57f, 0.380f, 0.21f, 0.130f);
    placeNorm (hmQKnob,      0.83f, 0.380f, 0.21f, 0.130f);

    // 4. Band 2: LOW-MID WDF INDUCTOR (y ≈ 0.580, shifted +0.015 down)
    placeNorm (lmGainKnob,   0.23f, 0.580f, 0.28f, 0.165f);
    placeNorm (lmFreqKnob,   0.57f, 0.580f, 0.21f, 0.130f);
    placeNorm (lmQKnob,      0.83f, 0.580f, 0.21f, 0.130f);

    // 5. Band 1 (Bottom): LOW SHELF (y ≈ 0.780, shifted +0.015 down)
    placeNorm (lowGainKnob,  0.28f, 0.780f, 0.28f, 0.165f);
    placeNorm (lowFreqKnob,  0.72f, 0.780f, 0.22f, 0.135f);

    // 6. Bottom Footer Strip: Logo Reserve (Left) | Horizontal Meters (Right)
    footerLogoBounds  = juce::Rectangle<int> (
        static_cast<int> (std::round (0.04f * W)),
        static_cast<int> (std::round (0.905f * H)),
        static_cast<int> (std::round (0.34f * W)),
        static_cast<int> (std::round (0.072f * H)));

    footerMeterBounds = juce::Rectangle<int> (
        static_cast<int> (std::round (0.40f * W)),
        static_cast<int> (std::round (0.905f * H)),
        static_cast<int> (std::round (0.56f * W)),
        static_cast<int> (std::round (0.072f * H)));
}

void DaydreamAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (faceplateImage.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (faceplateImage, getLocalBounds().toFloat());
    }
    else
    {
        g.fillAll (DaydreamPalette::chassisEspresso);

        g.setColour (DaydreamPalette::accentParchment.withAlpha (0.14f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (3.0f), 5.0f, 1.0f);

        const float W = static_cast<float> (getWidth());
        const float H = static_cast<float> (getHeight());
        g.setColour (DaydreamPalette::accentParchment.withAlpha (0.08f));
        for (float yNorm : { 0.072f, 0.280f, 0.480f, 0.680f, 0.875f })
            g.drawHorizontalLine (static_cast<int> (std::round (yNorm * H)), 14.0f, W - 14.0f);

        g.setColour (DaydreamPalette::accentParchment);
        g.setFont (DaydreamLookAndFeel::getGaramondFont (23.0f * (W / static_cast<float> (baseWidth)), true));
        g.drawText ("DAYDREAM", footerLogoBounds, juce::Justification::centredLeft);
    }

    drawUnifiedHeader (g, headerBarBounds);
    drawFooterMeters  (g, footerMeterBounds);
}

void DaydreamAudioProcessorEditor::drawUnifiedHeader (juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto b = bounds.toFloat();
    g.setColour (DaydreamPalette::overlayWell);
    g.fillRoundedRectangle (b, 5.0f);

    g.setColour (DaydreamPalette::accentParchment.withAlpha (0.20f));
    g.drawRoundedRectangle (b, 5.0f, 1.0f);

    // Subtle hairline vertical dividers matching the border alpha
    g.setColour (DaydreamPalette::accentParchment.withAlpha (0.14f));
    const float topY = b.getY() + 3.0f;
    const float botY = b.getBottom() - 3.0f;

    for (const juce::Component* comp : { static_cast<const juce::Component*> (&outTrimReadout),
                                         static_cast<const juce::Component*> (&engageBtn),
                                         static_cast<const juce::Component*> (&osSelector),
                                         static_cast<const juce::Component*> (&sizeSelector) })
    {
        const float divX = static_cast<float> (comp->getX());
        g.drawLine (divX, topY, divX, botY, 1.0f);
    }
}

void DaydreamAudioProcessorEditor::drawFooterMeters (juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto b = bounds.toFloat();
    g.setColour (DaydreamPalette::overlayWell);
    g.fillRoundedRectangle (b, 5.0f);
    g.setColour (DaydreamPalette::accentParchment.withAlpha (0.20f));
    g.drawRoundedRectangle (b, 5.0f, 1.0f);

    auto inner = b.reduced (7.0f, 4.0f);
    const float rowH = inner.getHeight() / 3.0f;

    auto drawHorizontalRow = [&] (juce::Rectangle<float> row, const juce::String& label,
                                  float normVal, const juce::String& readoutText, juce::Colour fill)
    {
        g.setColour (DaydreamPalette::accentParchment);
        g.setFont (DaydreamLookAndFeel::getInterFont (8.0f, true));
        g.drawText (label, row.removeFromLeft (26.0f), juce::Justification::centredLeft);

        g.setColour (DaydreamPalette::accentMuted);
        g.setFont (DaydreamLookAndFeel::getInterFont (8.0f, true));
        g.drawText (readoutText, row.removeFromRight (32.0f), juce::Justification::centredRight);

        auto track = row.reduced (3.0f, 3.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (track, 2.0f);

        const float w = track.getWidth() * juce::jlimit (0.0f, 1.0f, normVal);
        if (w > 0.5f)
        {
            g.setColour (fill);
            g.fillRoundedRectangle (track.withWidth (w), 2.0f);
        }
    };

    const float inNorm  = juce::jlimit (0.0f, 1.0f, (smoothInDb + 60.0f) / 66.0f);
    const float outNorm = juce::jlimit (0.0f, 1.0f, (smoothOutDb + 60.0f) / 66.0f);

    drawHorizontalRow (inner.removeFromTop (rowH), "FLUX", smoothHeat,
                       juce::String (std::round (smoothHeat * 100.0f), 0) + "%",
                       DaydreamPalette::tubeFilament);

    drawHorizontalRow (inner.removeFromTop (rowH), "IN", inNorm,
                       smoothInDb <= -59.5f ? "-inf" : juce::String (smoothInDb, 1),
                       DaydreamPalette::accentParchment);

    drawHorizontalRow (inner, "OUT", outNorm,
                       smoothOutDb <= -59.5f ? "-inf" : juce::String (smoothOutDb, 1),
                       DaydreamPalette::accentParchment);
}
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class CircleButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(backgroundColour.withMultipliedAlpha(shouldDrawButtonAsDown ? 0.8f : 1.0f));
        g.fillEllipse(bounds);
        g.setColour(button.findColour(juce::ComboBox::outlineColourId));
        g.drawEllipse(bounds, 1.0f);
    }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::Font (12.0f, juce::Font::bold); }
};

class MultiFxEditor  : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    MultiFxEditor (MultiFxProcessor&);
    ~MultiFxEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    MultiFxProcessor& audioProcessor;
    CircleButtonLookAndFeel circleLookAndFeel;
    
    int lastActiveEffectMode = -1;

    juce::TextButton prevButton, onOffButton, carouselButton, latencyButton, freezeRouteButton, stereoRouteButton, harmonicButton;
    
    // Independent Toggles
    juce::TextButton whammyToggle, freezeToggle, feedbackToggle, harmonyToggle, capoToggle, synthToggle, padToggle, chorusToggle, swellToggle, vibratoToggle;
    
    juce::Slider inputSlider, outputSlider, expressionSlider;
    juce::Slider freezeFadeInSlider, freezeLengthSlider, freezeFadeOutSlider;
    
    juce::Slider envSlider, distSlider, harmSlider, mudSlider, swellSlider, swellCurveSlider, lfoSpeedSlider, lfoDepthSlider, driveSlider, warmthSlider, mixSlider, releaseSlider, decaySlider;
    juce::Slider dryVolSlider, wetVolSlider, wetMixSlider;
    juce::Slider whammyGlideSlider;
    juce::Slider vibratoSpeedSlider, vibratoDepthSlider, vibratoMixSlider;
    juce::Slider synthDriveSlider, synthAttackSlider, synthReleaseSlider, synthCutoffSlider, synthEnvDepthSlider, synthBoostSlider;
    juce::Slider padAttackSlider, padReleaseSlider, padFilterSlider, padBoostSlider;
    juce::Slider chorusSpeedSlider, chorusDepthSlider, chorusMixSlider, chorusPhaseSlider;
    juce::Slider swellSensSlider, swellAttackSlider, swellReleaseSlider;

    // The New "Master" Knobs
    juce::Slider masterDryAnchorSlider, masterClipCeilSlider, masterClipDriveSlider;

    juce::TextButton upButton1{"+"}, downButton1{"-"}, upButton2{"+"}, downButton2{"-"};
    juce::TextButton resetPitchButton{"CTR"};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiFxEditor)
};

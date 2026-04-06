#include "PluginProcessor.h"
#include "PluginEditor.h"

MultiFxEditor::MultiFxEditor (MultiFxProcessor& p) : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto setupRotary = [this](juce::Slider& s, float v, float min, float max, float step) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s.setRange(min, max, step);
        s.setValue(v);
        addAndMakeVisible(s);
    };

    // --- MAIN I/O & MIX ---
    setupRotary(inputSlider, audioProcessor.inputGain.load(), 0.0, 4.0, 0.01);
    inputSlider.onValueChange = [this] { audioProcessor.inputGain.store((float)inputSlider.getValue()); };

    setupRotary(outputSlider, audioProcessor.outputGain.load(), 0.0, 4.0, 0.01);
    outputSlider.onValueChange = [this] { audioProcessor.outputGain.store((float)outputSlider.getValue()); };
    
    setupRotary(wetMixSlider, audioProcessor.whammyWetBlend.load(), 0.0, 1.0, 0.01);
    wetMixSlider.onValueChange = [this] {
        int mode = audioProcessor.activeEffectMode.load();
        float val = (float)wetMixSlider.getValue();
        if (mode == 0 || mode == 8) audioProcessor.whammyWetBlend.store(val);
        else if (mode == 1) audioProcessor.freezeWetBlend.store(val);
        else if (mode == 4) audioProcessor.capoWetBlend.store(val);
        else if (mode == 5) audioProcessor.synthWetBlend.store(val);
        else if (mode == 6) audioProcessor.padWetBlend.store(val);
    };

    // --- WHAMMY & VIBRATO ---
    setupRotary(whammyGlideSlider, audioProcessor.whammyGlide.load(), 0.0001, 0.05, 0.0001);
    whammyGlideSlider.onValueChange = [this] { audioProcessor.whammyGlide.store((float)whammyGlideSlider.getValue()); };
    
    setupRotary(vibratoSpeedSlider, audioProcessor.effectMemory[9].load(), 0.1, 20.0, 0.1);
    vibratoSpeedSlider.onValueChange = [this] { audioProcessor.effectMemory[9].store((float)vibratoSpeedSlider.getValue()); audioProcessor.triggerLutUpdate(); };

    setupRotary(vibratoDepthSlider, audioProcessor.vibratoDepth.load(), 0.0, 100.0, 1.0);
    vibratoDepthSlider.onValueChange = [this] { audioProcessor.vibratoDepth.store((float)vibratoDepthSlider.getValue()); };

    setupRotary(vibratoMixSlider, audioProcessor.vibratoWetBlend.load(), 0.0, 1.0, 0.01);
    vibratoMixSlider.onValueChange = [this] { audioProcessor.vibratoWetBlend.store((float)vibratoMixSlider.getValue()); };

    // --- SWELL (VIOLIN) ---
    setupRotary(swellSensSlider, audioProcessor.swellSensitivity.load(), 0.001f, 0.1f, 0.001f);
    swellSensSlider.onValueChange = [this] { audioProcessor.swellSensitivity.store((float)swellSensSlider.getValue()); };
    
    setupRotary(swellAttackSlider, audioProcessor.swellAttack.load(), 0.00001f, 0.001f, 0.00001f);
    swellAttackSlider.onValueChange = [this] { audioProcessor.swellAttack.store((float)swellAttackSlider.getValue()); };
    
    setupRotary(swellReleaseSlider, audioProcessor.swellRelease.load(), 0.0001f, 0.01f, 0.0001f);
    swellReleaseSlider.onValueChange = [this] { audioProcessor.swellRelease.store((float)swellReleaseSlider.getValue()); };

    // --- SYNTH ---
    setupRotary(synthDriveSlider, audioProcessor.synthDrive.load(), 1.0, 50.0, 0.1);
    synthDriveSlider.onValueChange = [this] { audioProcessor.synthDrive.store((float)synthDriveSlider.getValue()); };
    setupRotary(synthAttackSlider, audioProcessor.synthAttack.load(), 0.0001, 0.1, 0.0001);
    synthAttackSlider.onValueChange = [this] { audioProcessor.synthAttack.store((float)synthAttackSlider.getValue()); };
    setupRotary(synthReleaseSlider, audioProcessor.synthRelease.load(), 0.00001, 0.01, 0.00001);
    synthReleaseSlider.onValueChange = [this] { audioProcessor.synthRelease.store((float)synthReleaseSlider.getValue()); };
    setupRotary(synthCutoffSlider, audioProcessor.synthFilterCutoff.load(), 0.001, 0.5, 0.001);
    synthCutoffSlider.onValueChange = [this] { audioProcessor.synthFilterCutoff.store((float)synthCutoffSlider.getValue()); };
    setupRotary(synthEnvDepthSlider, audioProcessor.synthFilterEnvDepth.load(), 0.0, 2.0, 0.01);
    synthEnvDepthSlider.onValueChange = [this] { audioProcessor.synthFilterEnvDepth.store((float)synthEnvDepthSlider.getValue()); };
    setupRotary(synthBoostSlider, audioProcessor.synthVolumeBoost.load(), 0.1, 5.0, 0.1);
    synthBoostSlider.onValueChange = [this] { audioProcessor.synthVolumeBoost.store((float)synthBoostSlider.getValue()); };

    // --- PAD ---
    setupRotary(padAttackSlider, audioProcessor.padAttack.load(), 0.00001, 0.01, 0.00001);
    padAttackSlider.onValueChange = [this] { audioProcessor.padAttack.store((float)padAttackSlider.getValue()); };
    setupRotary(padReleaseSlider, audioProcessor.padRelease.load(), 0.000001, 0.001, 0.000001);
    padReleaseSlider.onValueChange = [this] { audioProcessor.padRelease.store((float)padReleaseSlider.getValue()); };
    setupRotary(padFilterSlider, audioProcessor.padFilterCutoff.load(), 0.01, 1.0, 0.01);
    padFilterSlider.onValueChange = [this] { audioProcessor.padFilterCutoff.store((float)padFilterSlider.getValue()); };
    setupRotary(padBoostSlider, audioProcessor.padVolumeBoost.load(), 0.1, 5.0, 0.1);
    padBoostSlider.onValueChange = [this] { audioProcessor.padVolumeBoost.store((float)padBoostSlider.getValue()); };

    // --- CHORUS ---
    setupRotary(chorusSpeedSlider, audioProcessor.chorusLfoSpeed.load(), 0.1, 10.0, 0.1);
    chorusSpeedSlider.onValueChange = [this] { audioProcessor.chorusLfoSpeed.store((float)chorusSpeedSlider.getValue()); };
    setupRotary(chorusDepthSlider, audioProcessor.chorusLfoDepth.load(), 0.0, 50.0, 0.1);
    chorusDepthSlider.onValueChange = [this] { audioProcessor.chorusLfoDepth.store((float)chorusDepthSlider.getValue()); };
    setupRotary(chorusMixSlider, audioProcessor.chorusMixLevel.load(), 0.0, 1.0, 0.01);
    chorusMixSlider.onValueChange = [this] { audioProcessor.chorusMixLevel.store((float)chorusMixSlider.getValue()); };
    setupRotary(chorusPhaseSlider, audioProcessor.chorusVoiceSeparation.load(), 0.0, 360.0, 1.0);
    chorusPhaseSlider.onValueChange = [this] { audioProcessor.chorusVoiceSeparation.store((float)chorusPhaseSlider.getValue()); };

    // --- FREEZE ---
    setupRotary(freezeFadeInSlider, audioProcessor.freezeFadeIn.load(), 0.00001, 0.005, 0.00001);
    freezeFadeInSlider.onValueChange = [this] { audioProcessor.freezeFadeIn.store((float)freezeFadeInSlider.getValue()); };
    
    setupRotary(freezeLengthSlider, audioProcessor.targetFreezeLength.load(), 512, 65536, 1);
    freezeLengthSlider.onValueChange = [this] { audioProcessor.targetFreezeLength.store((int)freezeLengthSlider.getValue()); };
    
    setupRotary(freezeFadeOutSlider, audioProcessor.freezeFadeOut.load(), 0.00001, 0.005, 0.00001);
    freezeFadeOutSlider.onValueChange = [this] { audioProcessor.freezeFadeOut.store((float)freezeFadeOutSlider.getValue()); };

    // --- FEEDBACK ---
    setupRotary(swellCurveSlider, audioProcessor.feedbackSwellCurve.load(), 1.0, 5.0, 0.1);
    swellCurveSlider.onValueChange = [this] { audioProcessor.feedbackSwellCurve.store((float)swellCurveSlider.getValue()); };
    setupRotary(envSlider, audioProcessor.feedbackGateThreshold.load(), 0.0001, 0.05, 0.0001);
    envSlider.onValueChange = [this] { audioProcessor.feedbackGateThreshold.store((float)envSlider.getValue()); };
    setupRotary(distSlider, audioProcessor.feedbackAcousticDistance.load(), 0.0, 50.0, 0.1);
    distSlider.onValueChange = [this] { audioProcessor.feedbackAcousticDistance.store((float)distSlider.getValue()); };
    setupRotary(harmSlider, audioProcessor.feedbackBloomPoint.load(), 0.0, 0.99, 0.01);
    harmSlider.onValueChange = [this] { audioProcessor.feedbackBloomPoint.store((float)harmSlider.getValue()); };
    setupRotary(mudSlider, audioProcessor.feedbackMudFilter.load(), 0.01, 0.5, 0.01);
    mudSlider.onValueChange = [this] { audioProcessor.feedbackMudFilter.store((float)mudSlider.getValue()); };
    setupRotary(swellSlider, audioProcessor.feedbackSwellSpeed.load(), 0.000001, 0.0001, 0.000001);
    swellSlider.onValueChange = [this] { audioProcessor.feedbackSwellSpeed.store((float)swellSlider.getValue()); };
    setupRotary(lfoSpeedSlider, audioProcessor.feedbackLfoSpeed.load(), 0.1, 20.0, 0.1);
    lfoSpeedSlider.onValueChange = [this] { audioProcessor.feedbackLfoSpeed.store((float)lfoSpeedSlider.getValue()); };
    setupRotary(lfoDepthSlider, audioProcessor.feedbackLfoDepth.load(), 0.0, 100.0, 1.0);
    lfoDepthSlider.onValueChange = [this] { audioProcessor.feedbackLfoDepth.store((float)lfoDepthSlider.getValue()); };
    setupRotary(driveSlider, audioProcessor.feedbackSaturationDrive.load(), 1.0, 100.0, 1.0);
    driveSlider.onValueChange = [this] { audioProcessor.feedbackSaturationDrive.store((float)driveSlider.getValue()); };
    setupRotary(warmthSlider, audioProcessor.feedbackLowPassWarmth.load(), 0.01, 1.0, 0.01);
    warmthSlider.onValueChange = [this] { audioProcessor.feedbackLowPassWarmth.store((float)warmthSlider.getValue()); };
    setupRotary(mixSlider, audioProcessor.feedbackMixLevel.load(), 0.0, 1.0, 0.01);
    mixSlider.onValueChange = [this] { audioProcessor.feedbackMixLevel.store((float)mixSlider.getValue()); };
    setupRotary(releaseSlider, audioProcessor.feedbackMuteRelease.load(), 0.0001, 0.01, 0.0001);
    releaseSlider.onValueChange = [this] { audioProcessor.feedbackMuteRelease.store((float)releaseSlider.getValue()); };
    setupRotary(decaySlider, audioProcessor.feedbackBypassDecay.load(), 0.00001, 0.001, 0.00001);
    decaySlider.onValueChange = [this] { audioProcessor.feedbackBypassDecay.store((float)decaySlider.getValue()); };

    // --- HARMONY ---
    setupRotary(dryVolSlider, audioProcessor.harmonyDryVol.load(), 0.0, 2.0, 0.01);
    dryVolSlider.onValueChange = [this] { audioProcessor.harmonyDryVol.store((float)dryVolSlider.getValue()); };
    
    setupRotary(wetVolSlider, audioProcessor.harmonyWetVol.load(), 0.0, 2.0, 0.01);
    wetVolSlider.onValueChange = [this] { audioProcessor.harmonyWetVol.store((float)wetVolSlider.getValue()); };

    // --- EXPRESSION VIRTUAL PEDAL ---
    expressionSlider.setSliderStyle(juce::Slider::LinearVertical);
    expressionSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    expressionSlider.setRange(0.0, 16383.0, 1.0);
    expressionSlider.setValue(audioProcessor.lastPitchWheelValue.load());
    expressionSlider.onValueChange = [this] { audioProcessor.lastPitchWheelValue.store((int)expressionSlider.getValue()); };
    addAndMakeVisible(expressionSlider);

    resetPitchButton.onClick = [this] { expressionSlider.setValue(8192.0); };
    addAndMakeVisible(resetPitchButton);

    // --- TRUE RADIO GROUP TOGGLE BUTTONS ---
    auto setupToggle = [this](juce::TextButton& btn, std::atomic<bool>& val, int group) {
        addAndMakeVisible(btn);
        btn.onClick = [this, &val, group] {
            bool turningOn = !val.load();
            val.store(turningOn);
            
            // True Radio Group Limits (Unlocks the hardware barrier while keeping audio stable)
            if (turningOn) {
                if (group == 1) { // Group 1: Tap 1 Primary (Mutually Exclusive)
                    if (&val != &audioProcessor.isWhammyActive) audioProcessor.isWhammyActive.store(false);
                    if (&val != &audioProcessor.isCapoMode) audioProcessor.isCapoMode.store(false);
                    if (&val != &audioProcessor.isSynthMode) audioProcessor.isSynthMode.store(false);
                    if (&val != &audioProcessor.isPadMode) audioProcessor.isPadMode.store(false);
                    if (&val != &audioProcessor.isVibratoMode) audioProcessor.isVibratoMode.store(false);
                } else if (group == 2) { // Group 2: Tap 2 Mod (Mutually Exclusive)
                    if (&val != &audioProcessor.isFeedbackActive) audioProcessor.isFeedbackActive.store(false);
                    if (&val != &audioProcessor.isHarmonizerMode) audioProcessor.isHarmonizerMode.store(false);
                    if (&val != &audioProcessor.isChorusMode) audioProcessor.isChorusMode.store(false);
                }
                // Group 0: Utility Effects (Freeze/Swell) can freely overlap
            }
            audioProcessor.triggerLutUpdate();
        };
    };
    
    // Group 1: Tap 1 Effects
    setupToggle(whammyToggle, audioProcessor.isWhammyActive, 1);
    setupToggle(capoToggle, audioProcessor.isCapoMode, 1);
    setupToggle(synthToggle, audioProcessor.isSynthMode, 1);
    setupToggle(padToggle, audioProcessor.isPadMode, 1);
    setupToggle(vibratoToggle, audioProcessor.isVibratoMode, 1);
    
    // Group 2: Tap 2 Effects
    setupToggle(feedbackToggle, audioProcessor.isFeedbackActive, 2);
    setupToggle(harmonyToggle, audioProcessor.isHarmonizerMode, 2);
    setupToggle(chorusToggle, audioProcessor.isChorusMode, 2);
    
    // Group 0: Safe Utility Effects
    setupToggle(freezeToggle, audioProcessor.isFrozen, 0);
    setupToggle(swellToggle, audioProcessor.isSwellActive, 0);

    // --- MAIN UI BUTTONS ---
    auto changeMode = [this](int dir) {
        int current = audioProcessor.activeEffectMode.load();
        int nextMode = (current + dir + 10) % 10;
        audioProcessor.activeEffectMode.store(nextMode);
        resized();
    };

    prevButton.setButtonText("Previous");
    prevButton.onClick = [this, changeMode] { changeMode(-1); };
    addAndMakeVisible(prevButton);
    
    // Wire the big button to perfectly sync to the carousel view!
    onOffButton.onClick = [this] {
        int mode = audioProcessor.activeEffectMode.load();
        if (mode == 0) audioProcessor.isWhammyActive.store(!audioProcessor.isWhammyActive.load());
        else if (mode == 1) audioProcessor.isFrozen.store(!audioProcessor.isFrozen.load());
        else if (mode == 2) audioProcessor.isFeedbackActive.store(!audioProcessor.isFeedbackActive.load());
        else if (mode == 3) audioProcessor.isHarmonizerMode.store(!audioProcessor.isHarmonizerMode.load());
        else if (mode == 4) audioProcessor.isCapoMode.store(!audioProcessor.isCapoMode.load());
        else if (mode == 5) audioProcessor.isSynthMode.store(!audioProcessor.isSynthMode.load());
        else if (mode == 6) audioProcessor.isPadMode.store(!audioProcessor.isPadMode.load());
        else if (mode == 7) audioProcessor.isChorusMode.store(!audioProcessor.isChorusMode.load());
        else if (mode == 8) audioProcessor.isSwellActive.store(!audioProcessor.isSwellActive.load());
        else if (mode == 9) audioProcessor.isVibratoMode.store(!audioProcessor.isVibratoMode.load());
        audioProcessor.triggerLutUpdate();
    };
    addAndMakeVisible(onOffButton);
    
    carouselButton.setButtonText("Next");
    carouselButton.onClick = [this, changeMode] { changeMode(1); };
    addAndMakeVisible(carouselButton);

    harmonicButton.setLookAndFeel(&circleLookAndFeel);
    addAndMakeVisible(harmonicButton);
    harmonicButton.onClick = [this] {
        int current = audioProcessor.feedbackHarmonicIndex.load();
        audioProcessor.feedbackHarmonicIndex.store((current + 1) % 5);
        audioProcessor.triggerLutUpdate();
    };

    latencyButton.onClick = [this]() {
            int mode = (audioProcessor.latencyMode.load() + 1) % 4;
            audioProcessor.latencyMode.store(mode);
            if (mode == 0) audioProcessor.targetWindowSize.store(512);
            else if (mode == 1) audioProcessor.targetWindowSize.store(1024);
            else if (mode == 2) audioProcessor.targetWindowSize.store(2048);
            else audioProcessor.targetWindowSize.store(4096);
        };
    
    addAndMakeVisible(latencyButton);
    
    freezeRouteButton.onClick = [this] { audioProcessor.freezePadBends.store(!audioProcessor.freezePadBends.load()); };
    addAndMakeVisible(freezeRouteButton);
    
    stereoRouteButton.onClick = [this] {
        audioProcessor.harmonizerStereo.store(!audioProcessor.harmonizerStereo.load());
        resized();
    };
    addAndMakeVisible(stereoRouteButton);

    // --- PARAMETER ADJUSTMENT BUTTONS (+/-) ---
    auto modifyValue = [this](bool isSecondary, float amount) {
        int mode = audioProcessor.activeEffectMode.load();
        
        if (mode == 2) {
            int currentFb = audioProcessor.feedbackHarmonicIndex.load();
            audioProcessor.feedbackHarmonicIndex.store((currentFb + (amount > 0.0f ? 1 : 4)) % 5);
            audioProcessor.triggerLutUpdate();
            return;
        }
        
        int idx = mode;
        float amt = amount;

        if (mode == 0 || mode == 1 || mode == 8) {
            idx = isSecondary ? 5 : 0;
        } else if (mode == 4) {
            idx = 4;
            if (isSecondary) amt = amount * 0.01f;
        } else if (mode == 5) {
            idx = 6;
        } else if (mode == 6) {
            idx = 7;
        } else if (mode == 7) {
            idx = 8;
        } else if (mode == 9) {
            idx = 9;
        }
        
        float newVal = audioProcessor.effectMemory[idx].load() + amt;
        newVal = std::round(newVal * 100.0f) / 100.0f;
        audioProcessor.effectMemory[idx].store(std::clamp(newVal, -24.0f, 24.0f));
        audioProcessor.triggerLutUpdate();
    };

    upButton1.onClick = [this, modifyValue] { modifyValue(false, 1.0f); };
    downButton1.onClick = [this, modifyValue] { modifyValue(false, -1.0f); };
    upButton2.onClick = [this, modifyValue] { modifyValue(true, 1.0f); };
    downButton2.onClick = [this, modifyValue] { modifyValue(true, -1.0f); };

    addAndMakeVisible(upButton1);
    addAndMakeVisible(downButton1);
    addAndMakeVisible(upButton2);
    addAndMakeVisible(downButton2);

    setSize(800, 450);
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(16.0 / 9.0);

    startTimerHz(60);
}

MultiFxEditor::~MultiFxEditor() {
    harmonicButton.setLookAndFeel(nullptr);
}

void MultiFxEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    
    auto drawMeter = [&](int x, float level, juce::String label) {
        g.setColour(juce::Colours::darkgrey);
        g.fillRect(x, 80, 15, 240);
        if (level > 0.9f) g.setColour(juce::Colours::red); else g.setColour(juce::Colours::cyan);
        int h = (int)(std::min(1.0f, level) * 240);
        g.fillRect(x, 80 + (240 - h), 15, h);
        g.setColour(juce::Colours::white);
        g.setFont(12.0f);
        g.drawText(label, x - 12, 330, 40, 15, juce::Justification::centred);
    };
    
    drawMeter(30, audioProcessor.ui_audio_level.load(), "IN");
    drawMeter(getWidth() - 45, audioProcessor.ui_output_level.load(), "OUT");

    int centerX = getWidth() / 2;
    int mode = audioProcessor.activeEffectMode.load();
    
    juce::String names[] = {"WHAMMY", "FREEZE", "FEEDBACK", "HARMONY", "CAPO", "SYNTH", "PAD", "CHORUS", "SWELL", "VIBRATO"};
    
    g.setColour(juce::Colours::white);
    g.setFont(40.0f);
    g.drawText(names[mode], 0, 60, getWidth(), 50, juce::Justification::centred);

    if (mode != 2 && mode != 3 && mode != 7 && mode != 9) {
        g.setFont(12.0f);
        g.drawText("Wet Mix", wetMixSlider.getX() - 10, wetMixSlider.getBottom() - 5, 70, 15, juce::Justification::centred);
    }

    g.setFont(14.0f);
    if (mode == 4) {
        g.setFont(28.0f);
        int totalCents = (int)std::round((float)audioProcessor.effectMemory[4].load() * 100.0f);
        int cInt = totalCents / 100;
        int cCents = totalCents % 100;
        juce::String intStr = (cInt > 0 ? "+" : "") + juce::String(cInt);
        juce::String centStr = (cCents > 0 ? "+" : "") + juce::String(cCents);
        g.drawText("Int: " + intStr, 0, 150, getWidth(), 40, juce::Justification::centred);
        g.drawText("Ct: " + centStr, 0, 200, getWidth(), 40, juce::Justification::centred);
    }
    else if (mode == 5 || mode == 6 || mode == 7 || mode == 3) {
        g.setFont(60.0f);
        float val = 0.0f;
        if (mode == 3) val = (float)audioProcessor.effectMemory[3].load();
        else if (mode == 5) val = (float)audioProcessor.effectMemory[6].load();
        else if (mode == 6) val = (float)audioProcessor.effectMemory[7].load();
        else if (mode == 7) val = (float)audioProcessor.effectMemory[8].load();
        
        juce::String valStr = (val > 0 ? "+" : "") + juce::String(val, 1);
        g.drawText(valStr, 0, 110, getWidth(), 80, juce::Justification::centred);
        
        g.setFont(14.0f);
        if (mode == 5) {
            g.drawText("Drive", centerX - 135, 265, 100, 20, juce::Justification::centred);
            g.drawText("Attack", centerX - 50, 265, 100, 20, juce::Justification::centred);
            g.drawText("Release", centerX + 35, 265, 100, 20, juce::Justification::centred);
            g.drawText("Cutoff", centerX - 135, 340, 100, 20, juce::Justification::centred);
            g.drawText("Envelope", centerX - 50, 340, 100, 20, juce::Justification::centred);
            g.drawText("Boost", centerX + 35, 340, 100, 20, juce::Justification::centred);
        } else if (mode == 6) {
            g.drawText("Attack", centerX - 145, 265, 50, 20, juce::Justification::centred);
            g.drawText("Release", centerX - 65, 265, 50, 20, juce::Justification::centred);
            g.drawText("Low-Pass", centerX + 15, 265, 60, 20, juce::Justification::centred);
            g.drawText("Boost", centerX + 95, 265, 50, 20, juce::Justification::centred);
        } else if (mode == 7) {
            g.drawText("Speed", centerX - 145, 265, 50, 20, juce::Justification::centred);
            g.drawText("Depth", centerX - 65, 265, 50, 20, juce::Justification::centred);
            g.drawText("Mix", centerX + 15, 265, 50, 20, juce::Justification::centred);
            g.drawText("Phase", centerX + 95, 265, 50, 20, juce::Justification::centred);
        }
    }
    else if (mode == 0 || mode == 1 || mode == 8) {
        g.setFont(28.0f);
        juce::String toeStr = ((float)audioProcessor.effectMemory[0].load() > 0 ? "+" : "") + juce::String((float)audioProcessor.effectMemory[0].load(), 1);
        juce::String heelStr = ((float)audioProcessor.effectMemory[5].load() > 0 ? "+" : "") + juce::String((float)audioProcessor.effectMemory[5].load(), 1);
        g.drawText("Toe: " + toeStr, 0, 150, getWidth(), 40, juce::Justification::centred);
        g.drawText("Heel: " + heelStr, 0, 200, getWidth(), 40, juce::Justification::centred);
        
        g.setFont(14.0f);
        if (mode == 0) {
            g.drawText("Glide", centerX - 25, 315, 50, 20, juce::Justification::centred);
        } else if (mode == 1) {
            g.drawText("Fade In", centerX - 135, 260, 100, 20, juce::Justification::centred);
            g.drawText("Length", centerX - 50, 260, 100, 20, juce::Justification::centred);
            g.drawText("Fade Out", centerX + 35, 260, 100, 20, juce::Justification::centred);
        } else if (mode == 8) {
            g.drawText("Sens", centerX - 135, 315, 100, 20, juce::Justification::centred);
            g.drawText("Attack", centerX - 50, 315, 100, 20, juce::Justification::centred);
            g.drawText("Release", centerX + 35, 315, 100, 20, juce::Justification::centred);
        }
    }
    else if (mode == 2) {
        g.drawText("Curve", latencyButton.getRight() + 15, 60, 50, 20, juce::Justification::centred);
        g.drawText("Env", centerX - 145, 205, 50, 20, juce::Justification::centred);
        g.drawText("Dist", centerX - 65, 205, 50, 20, juce::Justification::centred);
        g.drawText("Harm", centerX + 15, 205, 50, 20, juce::Justification::centred);
        g.drawText("Mud", centerX + 95, 205, 50, 20, juce::Justification::centred);
        g.drawText("Swell Speed", centerX - 145, 280, 80, 20, juce::Justification::centred);
        g.drawText("Speed", centerX - 65, 280, 50, 20, juce::Justification::centred);
        g.drawText("Depth", centerX + 15, 280, 50, 20, juce::Justification::centred);
        g.drawText("Drive", centerX + 95, 280, 50, 20, juce::Justification::centred);
        g.drawText("Warmth", centerX - 145, 355, 50, 20, juce::Justification::centred);
        g.drawText("Mix", centerX - 65, 355, 50, 20, juce::Justification::centred);
        g.drawText("Release", centerX + 15, 355, 50, 20, juce::Justification::centred);
        g.drawText("Decay", centerX + 95, 355, 50, 20, juce::Justification::centred);
    }
    else if (mode == 9) {
        g.setFont(60.0f);
        float val = audioProcessor.effectMemory[9].load();
        juce::String valStr = juce::String(val, 1) + " Hz";
        g.drawText(valStr, 0, 110, getWidth(), 80, juce::Justification::centred);
        
        g.setFont(14.0f);
        g.drawText("Speed", centerX - 135, 315, 100, 20, juce::Justification::centred);
        g.drawText("Depth", centerX - 50,  315, 100, 20, juce::Justification::centred);
        g.drawText("Mix",   centerX + 35,  315, 100, 20, juce::Justification::centred);
    }

    if (mode == 3 && audioProcessor.harmonizerStereo.load()) {
        g.setFont(16.0f);
        g.drawText("Harm L", centerX - 80, getHeight() - 85, 50, 20, juce::Justification::centred);
        g.drawText("Dry R", centerX + 30, getHeight() - 85, 50, 20, juce::Justification::centred);
    }
}

void MultiFxEditor::resized()
{
    int centerX = getWidth() / 2;
    int bottomY = getHeight() - 65;
    
    latencyButton.setBounds(centerX - 70, 20, 140, 30);
    harmonicButton.setBounds(latencyButton.getX() - 55, 15, 40, 40);
    
    prevButton.setBounds(centerX - 160, bottomY, 100, 30);
    onOffButton.setBounds(centerX - 50, bottomY, 100, 30);
    carouselButton.setBounds(centerX + 60, bottomY, 100, 30);
    
    int toggleW = getWidth() / 10;
    int toggleY = getHeight() - 25;
    whammyToggle.setBounds(0 * toggleW, toggleY, toggleW, 25);
    freezeToggle.setBounds(1 * toggleW, toggleY, toggleW, 25);
    feedbackToggle.setBounds(2 * toggleW, toggleY, toggleW, 25);
    harmonyToggle.setBounds(3 * toggleW, toggleY, toggleW, 25);
    capoToggle.setBounds(4 * toggleW, toggleY, toggleW, 25);
    synthToggle.setBounds(5 * toggleW, toggleY, toggleW, 25);
    padToggle.setBounds(6 * toggleW, toggleY, toggleW, 25);
    chorusToggle.setBounds(7 * toggleW, toggleY, toggleW, 25);
    swellToggle.setBounds(8 * toggleW, toggleY, toggleW, 25);
    vibratoToggle.setBounds(9 * toggleW, toggleY, toggleW, 25);
    
    inputSlider.setBounds(12, 350, 50, 50);
    outputSlider.setBounds(getWidth() - 62, 350, 50, 50);
    expressionSlider.setBounds(70, 80, 30, 240);
    resetPitchButton.setBounds(65, 325, 40, 20);

    wetMixSlider.setBounds(latencyButton.getRight() + 15, 10, 50, 50);
    swellCurveSlider.setBounds(latencyButton.getRight() + 15, 10, 50, 50);
    whammyGlideSlider.setBounds(centerX - 25, 260, 50, 50);
    
    vibratoSpeedSlider.setBounds(centerX - 110, 260, 50, 50);
    vibratoDepthSlider.setBounds(centerX - 25, 260, 50, 50);
    vibratoMixSlider.setBounds(centerX + 60, 260, 50, 50);
    
    freezeRouteButton.setBounds(centerX - 100, 115, 200, 30);
    freezeFadeInSlider.setBounds(centerX - 110, 280, 50, 50);
    freezeLengthSlider.setBounds(centerX - 25, 280, 50, 50);
    freezeFadeOutSlider.setBounds(centerX + 60, 280, 50, 50);
    
    synthDriveSlider.setBounds(centerX - 110, 210, 50, 50);
    synthAttackSlider.setBounds(centerX - 25, 210, 50, 50);
    synthReleaseSlider.setBounds(centerX + 60, 210, 50, 50);
    synthCutoffSlider.setBounds(centerX - 110, 285, 50, 50);
    synthEnvDepthSlider.setBounds(centerX - 25, 285, 50, 50);
    synthBoostSlider.setBounds(centerX + 60, 285, 50, 50);
    
    padAttackSlider.setBounds(centerX - 145, 210, 50, 50);
    padReleaseSlider.setBounds(centerX - 65, 210, 50, 50);
    padFilterSlider.setBounds(centerX + 15, 210, 50, 50);
    padBoostSlider.setBounds(centerX + 95, 210, 50, 50);
    
    chorusSpeedSlider.setBounds(centerX - 145, 210, 50, 50);
    chorusDepthSlider.setBounds(centerX - 65, 210, 50, 50);
    chorusMixSlider.setBounds(centerX + 15, 210, 50, 50);
    chorusPhaseSlider.setBounds(centerX + 95, 210, 50, 50);
    
    swellSensSlider.setBounds(centerX - 110, 260, 50, 50);
    swellAttackSlider.setBounds(centerX - 25, 260, 50, 50);
    swellReleaseSlider.setBounds(centerX + 60, 260, 50, 50);

    stereoRouteButton.setBounds(centerX - 100, getHeight() - 185, 200, 40);
    wetVolSlider.setBounds(centerX - 80, getHeight() - 135, 50, 50);
    dryVolSlider.setBounds(centerX + 30, getHeight() - 135, 50, 50);
    
    envSlider.setBounds(centerX - 145, 150, 50, 50);
    distSlider.setBounds(centerX - 65, 150, 50, 50);
    harmSlider.setBounds(centerX + 15, 150, 50, 50);
    mudSlider.setBounds(centerX + 95, 150, 50, 50);
    swellSlider.setBounds(centerX - 145, 225, 50, 50);
    lfoSpeedSlider.setBounds(centerX - 65, 225, 50, 50);
    lfoDepthSlider.setBounds(centerX + 15, 225, 50, 50);
    driveSlider.setBounds(centerX + 95, 225, 50, 50);
    warmthSlider.setBounds(centerX - 145, 300, 50, 50);
    mixSlider.setBounds(centerX - 65, 300, 50, 50);
    releaseSlider.setBounds(centerX + 15, 300, 50, 50);
    decaySlider.setBounds(centerX + 95, 300, 50, 50);

    int mode = audioProcessor.activeEffectMode.load();
    bool isWhammy = (mode == 0);
    bool isFreeze = (mode == 1);
    bool isFb = (mode == 2);
    bool isHarmony = (mode == 3);
    bool isCapo = (mode == 4);
    bool isSynth = (mode == 5);
    bool isPad = (mode == 6);
    bool isChorus = (mode == 7);
    bool isSwell = (mode == 8);
    bool isVibrato = (mode == 9);

    wetMixSlider.setVisible(!isFb && !isHarmony && !isChorus && !isVibrato);
    swellCurveSlider.setVisible(isFb);
    whammyGlideSlider.setVisible(isWhammy);
    vibratoSpeedSlider.setVisible(isVibrato);
    vibratoDepthSlider.setVisible(isVibrato);
    vibratoMixSlider.setVisible(isVibrato);

    freezeRouteButton.setVisible(isFreeze);
    freezeFadeInSlider.setVisible(isFreeze);
    freezeLengthSlider.setVisible(isFreeze);
    freezeFadeOutSlider.setVisible(isFreeze);

    synthDriveSlider.setVisible(isSynth);
    synthAttackSlider.setVisible(isSynth);
    synthReleaseSlider.setVisible(isSynth);
    synthCutoffSlider.setVisible(isSynth);
    synthEnvDepthSlider.setVisible(isSynth);
    synthBoostSlider.setVisible(isSynth);

    padAttackSlider.setVisible(isPad);
    padReleaseSlider.setVisible(isPad);
    padFilterSlider.setVisible(isPad);
    padBoostSlider.setVisible(isPad);

    chorusSpeedSlider.setVisible(isChorus);
    chorusDepthSlider.setVisible(isChorus);
    chorusMixSlider.setVisible(isChorus);
    chorusPhaseSlider.setVisible(isChorus);

    swellSensSlider.setVisible(isSwell);
    swellAttackSlider.setVisible(isSwell);
    swellReleaseSlider.setVisible(isSwell);

    stereoRouteButton.setVisible(isHarmony);
    bool showHarmVols = isHarmony && audioProcessor.harmonizerStereo.load();
    dryVolSlider.setVisible(showHarmVols);
    wetVolSlider.setVisible(showHarmVols);

    harmonicButton.setVisible(isFb);
    envSlider.setVisible(isFb);
    distSlider.setVisible(isFb);
    harmSlider.setVisible(isFb);
    mudSlider.setVisible(isFb);
    swellSlider.setVisible(isFb);
    lfoSpeedSlider.setVisible(isFb);
    lfoDepthSlider.setVisible(isFb);
    driveSlider.setVisible(isFb);
    warmthSlider.setVisible(isFb);
    mixSlider.setVisible(isFb);
    releaseSlider.setVisible(isFb);
    decaySlider.setVisible(isFb);

    upButton1.setVisible(!isFb);
    downButton1.setVisible(!isFb);
    upButton2.setVisible(isWhammy || isCapo || isFreeze || isSwell || isVibrato);
    downButton2.setVisible(isWhammy || isCapo || isFreeze || isSwell || isVibrato);

    if (isWhammy || isCapo || isFreeze || isSwell || isVibrato) {
        downButton1.setBounds(centerX - 120, 155, 40, 30);
        upButton1.setBounds(centerX + 80, 155, 40, 30);
        downButton2.setBounds(centerX - 120, 205, 40, 30);
        upButton2.setBounds(centerX + 80, 205, 40, 30);
    }
    else if (!isFb) {
        downButton1.setBounds(centerX - 130, 135, 40, 30);
        upButton1.setBounds(centerX + 90, 135, 40, 30);
    }
}

void MultiFxEditor::timerCallback()
{
    int mode = audioProcessor.activeEffectMode.load();
    
    if (mode != lastActiveEffectMode) {
        lastActiveEffectMode = mode;
        resized();
    }
    
    // Perfectly sync the big UI toggle to the currently viewed effect
    bool currentActive = false;
    if (mode == 0) currentActive = audioProcessor.isWhammyActive.load();
    else if (mode == 1) currentActive = audioProcessor.isFrozen.load();
    else if (mode == 2) currentActive = audioProcessor.isFeedbackActive.load();
    else if (mode == 3) currentActive = audioProcessor.isHarmonizerMode.load();
    else if (mode == 4) currentActive = audioProcessor.isCapoMode.load();
    else if (mode == 5) currentActive = audioProcessor.isSynthMode.load();
    else if (mode == 6) currentActive = audioProcessor.isPadMode.load();
    else if (mode == 7) currentActive = audioProcessor.isChorusMode.load();
    else if (mode == 8) currentActive = audioProcessor.isSwellActive.load();
    else if (mode == 9) currentActive = audioProcessor.isVibratoMode.load();
    
    if (currentActive) {
        onOffButton.setButtonText("FX: ON");
        onOffButton.setColour(juce::TextButton::buttonColourId, juce::Colours::darkgreen);
    } else {
        onOffButton.setButtonText("FX: OFF");
        onOffButton.setColour(juce::TextButton::buttonColourId, juce::Colours::darkred);
    }
    
    auto syncToggle = [](juce::TextButton& btn, bool active, const char* label) {
        btn.setEnabled(true);
        if (active) {
            btn.setButtonText(juce::String(label) + ": ON");
            btn.setColour(juce::TextButton::buttonColourId, juce::Colours::darkgreen);
            btn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        } else {
            btn.setButtonText(juce::String(label) + ": OFF");
            btn.setColour(juce::TextButton::buttonColourId, juce::Colours::black);
            btn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        }
    };

    bool whammy = audioProcessor.isWhammyActive.load();
    bool frz = audioProcessor.isFrozen.load();
    bool fbk = audioProcessor.isFeedbackActive.load();
    bool hrm = audioProcessor.isHarmonizerMode.load();
    bool cap = audioProcessor.isCapoMode.load();
    bool syn = audioProcessor.isSynthMode.load();
    bool pad = audioProcessor.isPadMode.load();
    bool cho = audioProcessor.isChorusMode.load();
    bool swl = audioProcessor.isSwellActive.load();
    bool vib = audioProcessor.isVibratoMode.load();

    syncToggle(whammyToggle, whammy, "WHAM");
    syncToggle(freezeToggle, frz, "FRZ");
    syncToggle(feedbackToggle, fbk, "FBK");
    syncToggle(harmonyToggle, hrm, "HRM");
    syncToggle(capoToggle, cap, "CAPO");
    syncToggle(synthToggle, syn, "SYN");
    syncToggle(padToggle, pad, "PAD");
    syncToggle(chorusToggle, cho, "CHO");
    syncToggle(swellToggle, swl, "SWL");
    syncToggle(vibratoToggle, vib, "VIB");
    
    int lMode = audioProcessor.latencyMode.load();
    if (lMode == 0) latencyButton.setButtonText("Ultra Low Latency");
    else if (lMode == 1) latencyButton.setButtonText("Low Latency");
    else if (lMode == 2) latencyButton.setButtonText("Medium Latency");
    else latencyButton.setButtonText("High Latency");
    
    if (audioProcessor.freezePadBends.load()) freezeRouteButton.setButtonText("Routing: PAD BENDS");
    else freezeRouteButton.setButtonText("Routing: SOLO BENDS");
    
    if (audioProcessor.harmonizerStereo.load()) stereoRouteButton.setButtonText("Output: WIDE STEREO");
    else stereoRouteButton.setButtonText("Output: MONO MIX");

    auto syncSlider = [](juce::Slider& s, float val) {
        if (!s.isMouseButtonDown() && std::abs(s.getValue() - val) > 0.00001) {
            s.setValue(val, juce::dontSendNotification);
        }
    };

    syncSlider(inputSlider, audioProcessor.inputGain.load());
    syncSlider(outputSlider, audioProcessor.outputGain.load());
    syncSlider(whammyGlideSlider, audioProcessor.whammyGlide.load());
    syncSlider(vibratoSpeedSlider, audioProcessor.effectMemory[9].load());
    syncSlider(vibratoDepthSlider, audioProcessor.vibratoDepth.load());
    syncSlider(vibratoMixSlider, audioProcessor.vibratoWetBlend.load());
    syncSlider(swellSensSlider, audioProcessor.swellSensitivity.load());
    syncSlider(swellAttackSlider, audioProcessor.swellAttack.load());
    syncSlider(swellReleaseSlider, audioProcessor.swellRelease.load());
    syncSlider(synthDriveSlider, audioProcessor.synthDrive.load());
    syncSlider(synthAttackSlider, audioProcessor.synthAttack.load());
    syncSlider(synthReleaseSlider, audioProcessor.synthRelease.load());
    syncSlider(synthCutoffSlider, audioProcessor.synthFilterCutoff.load());
    syncSlider(synthEnvDepthSlider, audioProcessor.synthFilterEnvDepth.load());
    syncSlider(synthBoostSlider, audioProcessor.synthVolumeBoost.load());
    syncSlider(padAttackSlider, audioProcessor.padAttack.load());
    syncSlider(padReleaseSlider, audioProcessor.padRelease.load());
    syncSlider(padFilterSlider, audioProcessor.padFilterCutoff.load());
    syncSlider(padBoostSlider, audioProcessor.padVolumeBoost.load());
    syncSlider(chorusSpeedSlider, audioProcessor.chorusLfoSpeed.load());
    syncSlider(chorusDepthSlider, audioProcessor.chorusLfoDepth.load());
    syncSlider(chorusMixSlider, audioProcessor.chorusMixLevel.load());
    syncSlider(chorusPhaseSlider, audioProcessor.chorusVoiceSeparation.load());
    syncSlider(freezeFadeInSlider, audioProcessor.freezeFadeIn.load());
    syncSlider(freezeLengthSlider, (float)audioProcessor.targetFreezeLength.load());
    syncSlider(freezeFadeOutSlider, audioProcessor.freezeFadeOut.load());
    syncSlider(swellCurveSlider, audioProcessor.feedbackSwellCurve.load());
    syncSlider(envSlider, audioProcessor.feedbackGateThreshold.load());
    syncSlider(distSlider, audioProcessor.feedbackAcousticDistance.load());
    syncSlider(harmSlider, audioProcessor.feedbackBloomPoint.load());
    syncSlider(mudSlider, audioProcessor.feedbackMudFilter.load());
    syncSlider(swellSlider, audioProcessor.feedbackSwellSpeed.load());
    syncSlider(lfoSpeedSlider, audioProcessor.feedbackLfoSpeed.load());
    syncSlider(lfoDepthSlider, audioProcessor.feedbackLfoDepth.load());
    syncSlider(driveSlider, audioProcessor.feedbackSaturationDrive.load());
    syncSlider(warmthSlider, audioProcessor.feedbackLowPassWarmth.load());
    syncSlider(mixSlider, audioProcessor.feedbackMixLevel.load());
    syncSlider(releaseSlider, audioProcessor.feedbackMuteRelease.load());
    syncSlider(decaySlider, audioProcessor.feedbackBypassDecay.load());
    syncSlider(dryVolSlider, audioProcessor.harmonyDryVol.load());
    syncSlider(wetVolSlider, audioProcessor.harmonyWetVol.load());

    float currentWetMixVal = 0.9f;
    if (mode == 0 || mode == 8 || mode == 9) currentWetMixVal = audioProcessor.whammyWetBlend.load();
    else if (mode == 1) currentWetMixVal = audioProcessor.freezeWetBlend.load();
    else if (mode == 4) currentWetMixVal = audioProcessor.capoWetBlend.load();
    else if (mode == 5) currentWetMixVal = audioProcessor.synthWetBlend.load();
    else if (mode == 6) currentWetMixVal = audioProcessor.padWetBlend.load();
    syncSlider(wetMixSlider, currentWetMixVal);

    if (mode == 2) {
        juce::String h[] = {"1st", "2nd", "3rd", "4th", "5th"};
        int safeIdx = std::clamp((int)audioProcessor.feedbackHarmonicIndex.load(), 0, 4);
        harmonicButton.setButtonText(h[safeIdx]);
    }
    
    syncSlider(expressionSlider, (float)audioProcessor.lastPitchWheelValue.load());
    
    repaint();
}

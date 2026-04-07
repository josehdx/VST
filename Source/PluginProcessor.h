#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <atomic>
#include <algorithm>
#include <memory>
#include <vector>

class MultiFxProcessor  : public juce::AudioProcessor, public juce::Thread
{
public:
    MultiFxProcessor();
    ~MultiFxProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    
    const juce::String getName() const override { return "MultiFX"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int index) override {}
    const juce::String getProgramName (int index) override { return {}; }
    void changeProgramName (int index, const juce::String& newName) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    std::atomic<int> activeEffectMode { 0 };
    std::atomic<float> effectMemory[10];
    
    std::atomic<float> inputGain { 1.0f };
    std::atomic<float> outputGain { 1.0f };
    std::atomic<int> lastPitchWheelValue { 8192 };
    
    // Global Effect States (Fully Independent)
    std::atomic<bool> isEffectOn { true };
    std::atomic<bool> isWhammyActive { true };
    std::atomic<bool> isFrozen { false };
    std::atomic<bool> isSwellActive { false };
    std::atomic<bool> isVolumeMode { false };
    std::atomic<float> volumePedalGain { 1.0f };
    std::atomic<bool> isHarmonizerMode { false };
    std::atomic<bool> isCapoMode { false };
    std::atomic<bool> isSynthMode { false };
    std::atomic<bool> isPadMode { false };
    std::atomic<bool> isFeedbackActive { false };
    std::atomic<bool> isChorusMode { false };
    std::atomic<bool> isVibratoMode { false };
    
    std::atomic<float> whammyWetBlend { 1.0f };
    std::atomic<float> whammyGlide { 0.002f };
    
    std::atomic<float> freezeWetBlend { 0.9f };
    std::atomic<float> capoWetBlend   { 1.0f };
    std::atomic<float> synthWetBlend  { 1.0f };
    std::atomic<float> padWetBlend    { 0.6f };
    
    std::atomic<float> vibratoDepth   { 15.0f };
    std::atomic<float> vibratoWetBlend{ 1.0f };

    std::atomic<float> synthDrive { 45.0f };
    std::atomic<float> synthAttack { 0.1f };
    std::atomic<float> synthRelease { 0.005f };
    std::atomic<float> synthFilterCutoff { 0.3f };
    std::atomic<float> synthFilterEnvDepth { 0.8f };
    std::atomic<float> synthVolumeBoost { 0.1f };

    std::atomic<float> padAttack { 0.00002f };
    std::atomic<float> padRelease { 0.000005f };
    std::atomic<float> padFilterCutoff { 0.05f };
    std::atomic<float> padVolumeBoost { 3.0f };

    std::atomic<bool> freezePadBends { true };
    std::atomic<int> targetFreezeLength { 22050 };
    std::atomic<float> freezeFadeIn { 0.0002f };
    std::atomic<float> freezeFadeOut { 0.00005f };
    
    std::atomic<bool> harmonizerStereo { true };
    std::atomic<float> harmonyDryVol { 1.0f };
    std::atomic<float> harmonyWetVol { 1.0f };

    std::atomic<int> feedbackHarmonicIndex { 0 };
    std::atomic<float> feedbackGateThreshold { 0.005f };
    std::atomic<float> feedbackAcousticDistance { 20.0f };
    std::atomic<float> feedbackBloomPoint { 0.1f };
    std::atomic<float> feedbackMudFilter { 0.05f };
    
    std::atomic<float> feedbackSwellSpeed { 0.000011f };
    std::atomic<float> feedbackSwellCurve { 3.0f };
    std::atomic<float> feedbackLfoSpeed { 5.0f };
    std::atomic<float> feedbackLfoDepth { 15.0f };
    std::atomic<float> feedbackSaturationDrive { 30.0f };

    std::atomic<float> feedbackLowPassWarmth { 0.1f };
    std::atomic<float> feedbackMixLevel { 0.85f };
    std::atomic<float> feedbackMuteRelease { 0.0001f };
    std::atomic<float> feedbackBypassDecay { 0.00001f };

    std::atomic<float> chorusLfoSpeed { 1.5f };
    std::atomic<float> chorusLfoDepth { 15.0f };
    std::atomic<float> chorusMixLevel { 0.5f };
    std::atomic<float> chorusVoiceSeparation { 180.0f };

    std::atomic<float> swellSensitivity { 0.015f };
    std::atomic<float> swellAttack { 0.00015f };
    std::atomic<float> swellRelease { 0.002f };

    std::atomic<float> ui_audio_level { 0.0f };
    std::atomic<float> ui_output_level { 0.0f };

    std::atomic<int> targetWindowSize { 4096 };
    std::atomic<int> latencyMode { 2 };

    // Exposed Hardcoded Parameters (Master Section)
    std::atomic<float> masterDryAnchor { 0.4f };
    std::atomic<float> clipperCeiling { 1.25f };
    std::atomic<float> clipperDrive { 0.1f };

    void triggerLutUpdate();
    void calculateLUTInBackground();
    void run() override;

private:
    std::atomic<bool> lutNeedsUpdate { false };

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;

    static constexpr int MAX_BUFFER_SIZE = 262144;
    static constexpr int BUFFER_MASK = 262143;
    std::vector<float> delayBuffer;
    int writeIndex = 0;
    
    static constexpr int FB_BUFFER_SIZE = 131072;
    static constexpr int FB_BUFFER_MASK = 131071;
    std::vector<float> fbDelayBuffer;
    int fbDelayWriteIdx = 0;

    static constexpr int HAAS_BUFFER_SIZE = 16384;
    static constexpr int HAAS_BUFFER_MASK = 16383;
    std::vector<float> haasBuffer;
    int haasWriteIdx = 0;

    static constexpr int HANN_LUT_SIZE = 8192;
    float hannLUT[HANN_LUT_SIZE] = { 0.0f };

    static constexpr int SINC_LUT_SIZE = 16384;
    float sincLUT[SINC_LUT_SIZE] = { 0.0f };

    float currentWindowSize = 4096.0f;
    float currentSampleRate = 44100.0f;
    int lastBaseWindowSize = 4096;

    // The 5-Head ESP32 Tap Engine
    float tap_w1_1 = 0.0f, tap_w1_2 = 256.0f;
    float tap_w2_1 = 0.0f, tap_w2_2 = 256.0f;
    float tap_w3_1 = 0.0f, tap_w3_2 = 256.0f;
    float tap_w4_1 = 0.0f, tap_w4_2 = 256.0f;
    float tap_w5_1 = 0.0f, tap_w5_2 = 256.0f;
    
    float ratio_w1 = 1.0f;
    float ratio_w2 = 1.0f;
    float ratio_w3 = 1.0f;
    float ratio_w4 = 1.0f;
    float ratio_w5 = 1.0f;
    
    std::atomic<float> harmonyRatio { 1.0f };

    float dc_state_in = 0.0f;
    float dc_state_out = 0.0f;
    
    bool wasFrozen = false;
    std::vector<float> freezeBuffer;
    int freezeLength = 88200;
    int freezeWriteIdx = 0;
    int freezePlayCounter = 0;
    int freezeStartIdx = 0;
    float freezeRamp = 0.0f;
    
    float apf1Buffer[4036] = { 0.0f }; int apf1Idx = 0;
    float apf2Buffer[3452] = { 0.0f }; int apf2Idx = 0;

    static constexpr int PITCH_LUT_SIZE = 16384;
    float pitchShiftLUT[3][PITCH_LUT_SIZE];
    
    std::atomic<int> activeLutIndex { 0 };
    std::atomic<int> currentlyReadingLut { 0 };

    float padEnvelope = 0.0f, padFilterL = 0.0f, padFilterR = 0.0f;
    float synthFilter = 0.0f, synthEnvelope = 0.0f;
    
    float feedbackFilter = 0.0f, feedbackLfoPhase = 0.0f, chorusLfoPhase = 0.0f, vibratoLfoPhase = 0.0f;
    float inputEnvelope = 0.0f, fbHpfState = 0.0f;
    float swellGain = 0.0f;
    float feedbackRamp = 0.0f;

    juce::SmoothedValue<float> smoothedInputGain;
    juce::SmoothedValue<float> smoothedOutputGain;
    juce::SmoothedValue<float> smoothedVolGain;
    juce::SmoothedValue<float> smoothedWBlend;
    juce::SmoothedValue<float> smoothedFBlend;
    juce::SmoothedValue<float> smoothedCpBlend;
    juce::SmoothedValue<float> smoothedSyBlend;
    juce::SmoothedValue<float> smoothedPdBlend;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiFxProcessor)
};

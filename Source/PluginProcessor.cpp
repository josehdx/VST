#include "PluginProcessor.h"
#include "PluginEditor.h"

MultiFxProcessor::MultiFxProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      juce::Thread("LUT_Builder_Thread"),
      delayBuffer(MAX_BUFFER_SIZE, 0.0f),
      fbDelayBuffer(FB_BUFFER_SIZE, 0.0f),
      haasBuffer(HAAS_BUFFER_SIZE, 0.0f),
      freezeBuffer(MAX_BUFFER_SIZE, 0.0f)
{
    effectMemory[0].store(12.0f); effectMemory[1].store(12.0f); effectMemory[2].store(12.0f);
    effectMemory[3].store(5.0f); effectMemory[4].store(-2.0f); effectMemory[5].store(-12.0f);
    effectMemory[6].store(-12.0f); effectMemory[7].store(12.0f); effectMemory[8].store(0.0f);
    effectMemory[9].store(2.0f);

    for (int i = 0; i < PITCH_LUT_SIZE; i++) {
        pitchShiftLUT[0][i] = 1.0f; pitchShiftLUT[1][i] = 1.0f; pitchShiftLUT[2][i] = 1.0f;
    }

    for (int i = 0; i < HANN_LUT_SIZE; i++) {
        hannLUT[i] = 0.5f * (1.0f - std::cos(juce::MathConstants<float>::twoPi * ((float)i / (float)(HANN_LUT_SIZE - 1))));
    }
    
    for (int i = 0; i < SINC_LUT_SIZE; i++) {
        float x = (float)i * 8.0f / (float)(SINC_LUT_SIZE - 1);
        if (x == 0.0f) {
            sincLUT[i] = 1.0f;
        } else {
            float piX = juce::MathConstants<float>::pi * x;
            float sinc = std::sin(piX) / piX;
            float window = 0.5f + 0.5f * std::cos(juce::MathConstants<float>::pi * x / 8.0f);
            sincLUT[i] = sinc * window;
        }
    }
    
    oversampler = std::make_unique<juce::dsp::Oversampling<float>>(2, 1, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true);
    
    calculateLUTInBackground();
    startThread();
}

MultiFxProcessor::~MultiFxProcessor()
{
    signalThreadShouldExit();
    notify();
    stopThread(2000);
}

void MultiFxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);
    stream.writeInt(activeEffectMode.load());
    for (int i = 0; i < 10; i++) stream.writeFloat(effectMemory[i].load());
    
    stream.writeFloat(inputGain.load());
    stream.writeFloat(outputGain.load());
    stream.writeInt(lastPitchWheelValue.load());
    
    stream.writeBool(isEffectOn.load());
    stream.writeBool(isSwellActive.load());
    stream.writeBool(isWhammyActive.load());
    stream.writeBool(isFrozen.load());
    stream.writeBool(isFeedbackActive.load());
    stream.writeBool(isHarmonizerMode.load());
    stream.writeBool(isCapoMode.load());
    stream.writeBool(isSynthMode.load());
    stream.writeBool(isPadMode.load());
    stream.writeBool(isChorusMode.load());
    stream.writeBool(isVibratoMode.load());
    
    stream.writeFloat(whammyWetBlend.load());
    stream.writeFloat(whammyGlide.load());
    stream.writeFloat(freezeWetBlend.load());
    stream.writeFloat(capoWetBlend.load());
    stream.writeFloat(synthWetBlend.load());
    stream.writeFloat(padWetBlend.load());

    stream.writeFloat(synthDrive.load());
    stream.writeFloat(synthAttack.load());
    stream.writeFloat(synthRelease.load());
    stream.writeFloat(synthFilterCutoff.load());
    stream.writeFloat(synthFilterEnvDepth.load());
    stream.writeFloat(synthVolumeBoost.load());

    stream.writeFloat(padAttack.load());
    stream.writeFloat(padRelease.load());
    stream.writeFloat(padFilterCutoff.load());
    stream.writeFloat(padVolumeBoost.load());

    stream.writeBool(freezePadBends.load());
    stream.writeInt(targetFreezeLength.load());
    stream.writeFloat(freezeFadeIn.load());
    stream.writeFloat(freezeFadeOut.load());

    stream.writeBool(harmonizerStereo.load());
    stream.writeFloat(harmonyDryVol.load());
    stream.writeFloat(harmonyWetVol.load());

    stream.writeInt(feedbackHarmonicIndex.load());
    stream.writeFloat(feedbackGateThreshold.load());
    stream.writeFloat(feedbackAcousticDistance.load());
    stream.writeFloat(feedbackBloomPoint.load());
    stream.writeFloat(feedbackMudFilter.load());
    stream.writeFloat(feedbackSwellSpeed.load());
    stream.writeFloat(feedbackSwellCurve.load());
    stream.writeFloat(feedbackLfoSpeed.load());
    stream.writeFloat(feedbackLfoDepth.load());
    stream.writeFloat(feedbackSaturationDrive.load());
    stream.writeFloat(feedbackLowPassWarmth.load());
    stream.writeFloat(feedbackMixLevel.load());
    stream.writeFloat(feedbackMuteRelease.load());
    stream.writeFloat(feedbackBypassDecay.load());

    stream.writeFloat(chorusLfoSpeed.load());
    stream.writeFloat(chorusLfoDepth.load());
    stream.writeFloat(chorusMixLevel.load());
    stream.writeFloat(chorusVoiceSeparation.load());

    stream.writeFloat(swellSensitivity.load());
    stream.writeFloat(swellAttack.load());
    stream.writeFloat(swellRelease.load());

    stream.writeInt(targetWindowSize.load());
    stream.writeInt(latencyMode.load());
    
    stream.writeFloat(vibratoDepth.load());
    stream.writeFloat(vibratoWetBlend.load());
    
    stream.writeFloat(masterDryAnchor.load());
    stream.writeFloat(clipperCeiling.load());
    stream.writeFloat(clipperDrive.load());
}

void MultiFxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (sizeInBytes < 32) return;

    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    if (sizeInBytes > 0) {
        
        activeEffectMode.store(std::clamp(stream.readInt(), 0, 9));
        
        for (int i = 0; i < 10; i++) effectMemory[i].store(std::clamp(stream.readFloat(), -24.0f, 24.0f));
        
        inputGain.store(std::clamp(stream.readFloat(), 0.0f, 4.0f));
        outputGain.store(std::clamp(stream.readFloat(), 0.0f, 4.0f));
        lastPitchWheelValue.store(std::clamp(stream.readInt(), 0, 16383));
        
        isEffectOn.store(stream.readBool());
        isSwellActive.store(stream.readBool());
        
        if (stream.getNumBytesRemaining() > 0) isWhammyActive.store(stream.readBool());
        if (stream.getNumBytesRemaining() > 0) isFrozen.store(stream.readBool());
        if (stream.getNumBytesRemaining() > 0) isFeedbackActive.store(stream.readBool());
        if (stream.getNumBytesRemaining() > 0) isHarmonizerMode.store(stream.readBool());
        if (stream.getNumBytesRemaining() > 0) isCapoMode.store(stream.readBool());
        if (stream.getNumBytesRemaining() > 0) isSynthMode.store(stream.readBool());
        if (stream.getNumBytesRemaining() > 0) isPadMode.store(stream.readBool());
        if (stream.getNumBytesRemaining() > 0) isChorusMode.store(stream.readBool());
        if (stream.getNumBytesRemaining() > 0) isVibratoMode.store(stream.readBool());
        
        float loadedWBlend = stream.readFloat();
        whammyWetBlend.store((loadedWBlend <= 0.01f) ? 1.0f : std::clamp(loadedWBlend, 0.0f, 1.0f));
        
        whammyGlide.store(std::clamp(stream.readFloat(), 0.0001f, 0.05f));
        freezeWetBlend.store(std::clamp(stream.readFloat(), 0.0f, 1.0f));
        capoWetBlend.store(std::clamp(stream.readFloat(), 0.0f, 1.0f));
        synthWetBlend.store(std::clamp(stream.readFloat(), 0.0f, 1.0f));
        padWetBlend.store(std::clamp(stream.readFloat(), 0.0f, 1.0f));

        synthDrive.store(std::clamp(stream.readFloat(), 1.0f, 50.0f));
        synthAttack.store(std::clamp(stream.readFloat(), 0.0001f, 0.1f));
        synthRelease.store(std::clamp(stream.readFloat(), 0.00001f, 0.01f));
        synthFilterCutoff.store(std::clamp(stream.readFloat(), 0.001f, 0.5f));
        synthFilterEnvDepth.store(std::clamp(stream.readFloat(), 0.0f, 2.0f));
        synthVolumeBoost.store(std::clamp(stream.readFloat(), 0.1f, 5.0f));

        padAttack.store(std::clamp(stream.readFloat(), 0.00001f, 0.01f));
        padRelease.store(std::clamp(stream.readFloat(), 0.000001f, 0.001f));
        padFilterCutoff.store(std::clamp(stream.readFloat(), 0.01f, 1.0f));
        padVolumeBoost.store(std::clamp(stream.readFloat(), 0.1f, 5.0f));

        freezePadBends.store(stream.readBool());
        int loadedFreeze = stream.readInt();
        targetFreezeLength.store(std::clamp(loadedFreeze, 512, 65536));
        
        freezeFadeIn.store(std::clamp(stream.readFloat(), 0.00001f, 0.005f));
        freezeFadeOut.store(std::clamp(stream.readFloat(), 0.00001f, 0.005f));

        harmonizerStereo.store(stream.readBool());
        harmonyDryVol.store(std::clamp(stream.readFloat(), 0.0f, 2.0f));
        harmonyWetVol.store(std::clamp(stream.readFloat(), 0.0f, 2.0f));

        feedbackHarmonicIndex.store(std::clamp(stream.readInt(), 0, 4));
        feedbackGateThreshold.store(std::clamp(stream.readFloat(), 0.0001f, 0.05f));
        feedbackAcousticDistance.store(std::clamp(stream.readFloat(), 0.0f, 50.0f));
        feedbackBloomPoint.store(std::clamp(stream.readFloat(), 0.0f, 0.99f));
        feedbackMudFilter.store(std::clamp(stream.readFloat(), 0.01f, 0.5f));
        feedbackSwellSpeed.store(std::clamp(stream.readFloat(), 0.000001f, 0.0001f));
        feedbackSwellCurve.store(std::clamp(stream.readFloat(), 1.0f, 5.0f));
        feedbackLfoSpeed.store(std::clamp(stream.readFloat(), 0.1f, 20.0f));
        feedbackLfoDepth.store(std::clamp(stream.readFloat(), 0.0f, 100.0f));
        feedbackSaturationDrive.store(std::clamp(stream.readFloat(), 1.0f, 100.0f));
        feedbackLowPassWarmth.store(std::clamp(stream.readFloat(), 0.01f, 1.0f));
        feedbackMixLevel.store(std::clamp(stream.readFloat(), 0.0f, 1.0f));
        feedbackMuteRelease.store(std::clamp(stream.readFloat(), 0.0001f, 0.01f));
        feedbackBypassDecay.store(std::clamp(stream.readFloat(), 0.00001f, 0.001f));

        chorusLfoSpeed.store(std::clamp(stream.readFloat(), 0.1f, 10.0f));
        chorusLfoDepth.store(std::clamp(stream.readFloat(), 0.0f, 50.0f));
        chorusMixLevel.store(std::clamp(stream.readFloat(), 0.0f, 1.0f));
        chorusVoiceSeparation.store(std::clamp(stream.readFloat(), 0.0f, 360.0f));

        swellSensitivity.store(std::clamp(stream.readFloat(), 0.001f, 0.1f));
        swellAttack.store(std::clamp(stream.readFloat(), 0.00001f, 0.001f));
        swellRelease.store(std::clamp(stream.readFloat(), 0.0001f, 0.01f));

        int loadedWindow = stream.readInt();
        targetWindowSize.store(std::clamp(loadedWindow, 512, 65532));
        latencyMode.store(std::clamp(stream.readInt(), 0, 3));
        
        if (stream.getNumBytesRemaining() > 0) vibratoDepth.store(std::clamp(stream.readFloat(), 0.0f, 100.0f));
        if (stream.getNumBytesRemaining() > 0) vibratoWetBlend.store(std::clamp(stream.readFloat(), 0.0f, 1.0f));
        
        if (stream.getNumBytesRemaining() > 0) masterDryAnchor.store(std::clamp(stream.readFloat(), 0.0f, 1.0f));
        if (stream.getNumBytesRemaining() > 0) clipperCeiling.store(std::clamp(stream.readFloat(), 0.1f, 2.0f));
        if (stream.getNumBytesRemaining() > 0) clipperDrive.store(std::clamp(stream.readFloat(), 0.0f, 1.0f));

        triggerLutUpdate();
    }
}

void MultiFxProcessor::triggerLutUpdate()
{
    lutNeedsUpdate.store(true, std::memory_order_release);
}

void MultiFxProcessor::run()
{
    while (!threadShouldExit())
    {
        if (lutNeedsUpdate.exchange(false, std::memory_order_acquire))
        {
            calculateLUTInBackground();
        }
        wait(5);
    }
}

void MultiFxProcessor::calculateLUTInBackground()
{
    bool whammy = isWhammyActive.load(std::memory_order_relaxed);
    bool capo = isCapoMode.load(std::memory_order_relaxed);
    bool synth = isSynthMode.load(std::memory_order_relaxed);
    bool pad = isPadMode.load(std::memory_order_relaxed);
    bool harm = isHarmonizerMode.load(std::memory_order_relaxed);

    float harmRatio = harm ? std::pow(2.0f, effectMemory[3].load(std::memory_order_relaxed) / 12.0f) : 1.0f;
    harmonyRatio.store(harmRatio, std::memory_order_relaxed);

    int currentRead = currentlyReadingLut.load(std::memory_order_acquire);
    int currentActive = activeLutIndex.load(std::memory_order_acquire);
    
    int writeIdx = 0;
    while (writeIdx == currentRead || writeIdx == currentActive) {
        writeIdx++;
    }

    for (int i = 0; i < PITCH_LUT_SIZE; i++) {
        float normalizedThrow;
        if (i >= 8192) normalizedThrow = (float)(i - 8192) / 8191.0f;
        else normalizedThrow = (float)(i - 8192) / 8192.0f;
        
        float dynamicBend = 0.0f;
        if (whammy) {
            dynamicBend = (normalizedThrow >= 0.0f) ? (effectMemory[0].load(std::memory_order_relaxed) * normalizedThrow) : (effectMemory[5].load(std::memory_order_relaxed) * std::abs(normalizedThrow));
        }
        
        float basePitch = 0.0f;
        if (capo) basePitch += effectMemory[4].load(std::memory_order_relaxed);
        if (synth) basePitch += effectMemory[6].load(std::memory_order_relaxed);
        if (pad) basePitch += effectMemory[7].load(std::memory_order_relaxed);
        
        float totalShift = basePitch + dynamicBend;
        pitchShiftLUT[writeIdx][i] = std::pow(2.0f, totalShift / 12.0f);
    }
    
    activeLutIndex.store(writeIdx, std::memory_order_release);
}

void MultiFxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    oversampler->initProcessing(static_cast<size_t>(samplesPerBlock));
    oversampler->reset();
    setLatencySamples(oversampler->getLatencyInSamples());
    
    currentSampleRate = (float)sampleRate * 2.0f;
    
    std::fill(delayBuffer.begin(), delayBuffer.end(), 0.0f);
    std::fill(freezeBuffer.begin(), freezeBuffer.end(), 0.0f);
    std::fill(apf1Buffer, apf1Buffer + 4036, 0.0f);
    std::fill(apf2Buffer, apf2Buffer + 3452, 0.0f);
    std::fill(fbDelayBuffer.begin(), fbDelayBuffer.end(), 0.0f);
    std::fill(haasBuffer.begin(), haasBuffer.end(), 0.0f);
    
    writeIndex = 0;
    fbDelayWriteIdx = 0;
    freezeWriteIdx = 0;
    freezePlayCounter = 0;
    freezeStartIdx = 0;
    haasWriteIdx = 0;
    
    currentWindowSize = (float)targetWindowSize.load() * 2.0f;
    lastBaseWindowSize = targetWindowSize.load();

    tap_w1_1 = 0.0f; tap_w1_2 = currentWindowSize / 2.0f;
    tap_w2_1 = 0.0f; tap_w2_2 = currentWindowSize / 2.0f;
    tap_w3_1 = 0.0f; tap_w3_2 = currentWindowSize / 2.0f;
    tap_w4_1 = 0.0f; tap_w4_2 = currentWindowSize / 2.0f;
    tap_w5_1 = 0.0f; tap_w5_2 = currentWindowSize / 2.0f;
    
    ratio_w1 = 1.0f; ratio_w2 = 1.0f; ratio_w3 = 1.0f; ratio_w4 = 1.0f; ratio_w5 = 1.0f;

    dc_state_in = 0.0f; dc_state_out = 0.0f;
    padEnvelope = 0.0f; padFilterL = 0.0f; padFilterR = 0.0f;
    synthFilter = 0.0f; synthEnvelope = 0.0f;
    feedbackFilter = 0.0f; chorusLfoPhase = 0.0f; vibratoLfoPhase = 0.0f;
    feedbackLfoPhase = 0.0f; inputEnvelope = 0.0f;
    fbHpfState = 0.0f; swellGain = 0.0f;
    feedbackRamp = 0.0f; freezeRamp = 0.0f;
    wasFrozen = false;

    smoothedInputGain.reset(currentSampleRate, 0.05); smoothedInputGain.setCurrentAndTargetValue(inputGain.load());
    smoothedOutputGain.reset(currentSampleRate, 0.05); smoothedOutputGain.setCurrentAndTargetValue(outputGain.load());
    smoothedVolGain.reset(currentSampleRate, 0.05); smoothedVolGain.setCurrentAndTargetValue(volumePedalGain.load());
    smoothedWBlend.reset(currentSampleRate, 0.05); smoothedWBlend.setCurrentAndTargetValue(whammyWetBlend.load());
    smoothedFBlend.reset(currentSampleRate, 0.05); smoothedFBlend.setCurrentAndTargetValue(freezeWetBlend.load());
    smoothedCpBlend.reset(currentSampleRate, 0.05); smoothedCpBlend.setCurrentAndTargetValue(capoWetBlend.load());
    smoothedSyBlend.reset(currentSampleRate, 0.05); smoothedSyBlend.setCurrentAndTargetValue(synthWetBlend.load());
    smoothedPdBlend.reset(currentSampleRate, 0.05); smoothedPdBlend.setCurrentAndTargetValue(padWetBlend.load());
}

void MultiFxProcessor::releaseResources() {}

void MultiFxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    if (buffer.getNumChannels() == 0 || buffer.getNumSamples() == 0) return;

    for (int i = 2; i < buffer.getNumChannels(); ++i) buffer.clear(i, 0, buffer.getNumSamples());

    juce::ScopedNoDenormals noDenormals;

    bool whammy = isWhammyActive.load(std::memory_order_relaxed);
    bool currentFreezeTrigger = isFrozen.load(std::memory_order_relaxed);
    bool feedback = isFeedbackActive.load(std::memory_order_relaxed);
    bool harm = isHarmonizerMode.load(std::memory_order_relaxed);
    bool capo = isCapoMode.load(std::memory_order_relaxed);
    bool synth = isSynthMode.load(std::memory_order_relaxed);
    bool pad = isPadMode.load(std::memory_order_relaxed);
    bool chorus = isChorusMode.load(std::memory_order_relaxed);
    bool swellActive = isSwellActive.load(std::memory_order_relaxed);
    bool vibrato = isVibratoMode.load(std::memory_order_relaxed);
    
    int pWheel = lastPitchWheelValue.load(std::memory_order_relaxed);
    int lutReadIdx = activeLutIndex.load(std::memory_order_acquire);
    currentlyReadingLut.store(lutReadIdx, std::memory_order_release);

    for (const auto midiMessage : midiMessages) {
        auto msg = midiMessage.getMessage();
        if (msg.isPitchWheel()) { pWheel = msg.getPitchWheelValue(); lastPitchWheelValue.store(pWheel, std::memory_order_relaxed); }
        else if (msg.isController()) {
            int ccNum = msg.getControllerNumber(); int ccVal = msg.getControllerValue();
            if (ccNum == 20) { isVolumeMode.store(ccVal >= 64); if (ccVal < 64) volumePedalGain.store(1.0f); }
            else if (ccNum == 8) { isFrozen.store(ccVal >= 64); }
            else if (ccNum == 9) { isFeedbackActive.store(ccVal >= 64); triggerLutUpdate(); }
            else if (ccNum == 10){ isHarmonizerMode.store(ccVal >= 64); triggerLutUpdate(); }
            else if (ccNum == 12){ isCapoMode.store(ccVal >= 64); triggerLutUpdate(); }
            else if (ccNum == 13){ isSynthMode.store(ccVal >= 64); triggerLutUpdate(); }
            else if (ccNum == 14){ isPadMode.store(ccVal >= 64); triggerLutUpdate(); }
            else if (ccNum == 15){ isChorusMode.store(ccVal >= 64); triggerLutUpdate(); }
            else if (ccNum == 16){ isSwellActive.store(ccVal >= 64); }
            else if (ccNum == 21){ isVibratoMode.store(ccVal >= 64); triggerLutUpdate(); }
            else if (ccNum == 7) {
                if (ccVal >= 64) {
                    isEffectOn.store(false);
                    isWhammyActive.store(false); isFrozen.store(false); isFeedbackActive.store(false);
                    isHarmonizerMode.store(false); isCapoMode.store(false); isSynthMode.store(false);
                    isPadMode.store(false); isChorusMode.store(false); isSwellActive.store(false);
                    isVibratoMode.store(false);
                } else {
                    activeEffectMode.store(0); isEffectOn.store(true);
                    isWhammyActive.store(true);
                }
                triggerLutUpdate();
            }
            else if (ccNum == 11) { int m = juce::jmap(ccVal, 0, 127, 0, 16383); pWheel = m; lastPitchWheelValue.store(m, std::memory_order_relaxed); }
            else if (ccNum == 17 || ccNum == 18) {
                int mode = activeEffectMode.load();
                if (mode == 2) {
                    int currentFb = feedbackHarmonicIndex.load();
                    feedbackHarmonicIndex.store((currentFb + (ccVal < 64 ? 1 : 4)) % 5);
                    triggerLutUpdate();
                } else if (mode == 1 || mode == 8 || mode == 10) {
                    // Do nothing
                } else {
                    int slot = mode;
                    if (mode == 0) slot = (ccNum == 17) ? 5 : 0;
                    else if (mode == 4) slot = 4; else if (mode == 5) slot = 6; else if (mode == 6) slot = 7; else if (mode == 7) slot = 8; else if (mode == 9) slot = 9;
                    float amt = (ccVal < 64 ? 1.0f : -1.0f); if (mode == 4 && ccNum == 17) amt *= 0.01f;
                    float newVal = effectMemory[slot].load() + amt;
                    newVal = std::round(newVal * 100.0f) / 100.0f;
                    effectMemory[slot].store(std::clamp(newVal, -24.0f, 24.0f)); triggerLutUpdate();
                }
            } else if (ccNum == 4 || ccNum == 5) {
                int mode = activeEffectMode.load();
                mode = (mode + (ccNum == 4 ? 10 : 1)) % 11;
                activeEffectMode.store(mode);
            }
        }
    }
    
    if (isVolumeMode.load(std::memory_order_relaxed)) volumePedalGain.store((float)pWheel / 16383.0f, std::memory_order_relaxed);
    
    smoothedInputGain.setTargetValue(inputGain.load(std::memory_order_relaxed)); smoothedOutputGain.setTargetValue(outputGain.load(std::memory_order_relaxed));
    smoothedVolGain.setTargetValue(isVolumeMode.load(std::memory_order_relaxed) ? volumePedalGain.load(std::memory_order_relaxed) : 1.0f);
    smoothedWBlend.setTargetValue(whammyWetBlend.load(std::memory_order_relaxed)); smoothedFBlend.setTargetValue(freezeWetBlend.load(std::memory_order_relaxed));
    smoothedCpBlend.setTargetValue(capoWetBlend.load(std::memory_order_relaxed)); smoothedSyBlend.setTargetValue(synthWetBlend.load(std::memory_order_relaxed));
    smoothedPdBlend.setTargetValue(padWetBlend.load(std::memory_order_relaxed));

    float osInv = 0.5f;
    float wGlide = whammyGlide.load(std::memory_order_relaxed) * osInv; float sens = swellSensitivity.load(std::memory_order_relaxed);
    float sAtt = swellAttack.load(std::memory_order_relaxed) * osInv; float sRel = swellRelease.load(std::memory_order_relaxed) * osInv;
    float sDrive = synthDrive.load(std::memory_order_relaxed); float sAtt2 = synthAttack.load(std::memory_order_relaxed) * osInv;
    float sRel2 = synthRelease.load(std::memory_order_relaxed) * osInv; float sCut = synthFilterCutoff.load(std::memory_order_relaxed) * osInv;
    float sEnvD = synthFilterEnvDepth.load(std::memory_order_relaxed) * osInv; float sBoost = synthVolumeBoost.load(std::memory_order_relaxed);
    float pAtt = padAttack.load(std::memory_order_relaxed) * osInv; float pRel = padRelease.load(std::memory_order_relaxed) * osInv;
    float pCut = padFilterCutoff.load(std::memory_order_relaxed) * osInv; float pBoost = padVolumeBoost.load(std::memory_order_relaxed);
    bool fPadBends = freezePadBends.load(std::memory_order_relaxed); float fFadeIn = freezeFadeIn.load(std::memory_order_relaxed) * osInv;
    float fFadeOut = freezeFadeOut.load(std::memory_order_relaxed) * osInv;
    float harmRat = harmonyRatio.load(std::memory_order_relaxed); bool hStereo = harmonizerStereo.load(std::memory_order_relaxed);
    float hDryV = harmonyDryVol.load(std::memory_order_relaxed); float hWetV = harmonyWetVol.load(std::memory_order_relaxed);
    float fbGate = feedbackGateThreshold.load(std::memory_order_relaxed); float fbSwellSpd = feedbackSwellSpeed.load(std::memory_order_relaxed) * osInv;
    float fbMuteRel = feedbackMuteRelease.load(std::memory_order_relaxed) * osInv; float fbBypassDec = feedbackBypassDecay.load(std::memory_order_relaxed) * osInv;
    float fbBloomPt = feedbackBloomPoint.load(std::memory_order_relaxed); float fbMudFilt = feedbackMudFilter.load(std::memory_order_relaxed) * osInv;
    float fbSatDrive = feedbackSaturationDrive.load(std::memory_order_relaxed); float fbLpWarmth = feedbackLowPassWarmth.load(std::memory_order_relaxed) * osInv;
    float fbSwCurve = feedbackSwellCurve.load(std::memory_order_relaxed); float fbMixLvl = feedbackMixLevel.load(std::memory_order_relaxed);
    float fbAcDist = feedbackAcousticDistance.load(std::memory_order_relaxed);
    float chRatio = std::pow(2.0f, effectMemory[8].load(std::memory_order_relaxed) / 12.0f); float chDepth = chorusLfoDepth.load(std::memory_order_relaxed) / 1200.0f;
    float chSpeedInc = (chorusLfoSpeed.load(std::memory_order_relaxed) * juce::MathConstants<float>::twoPi) / currentSampleRate;
    float chPhaseSep = chorusVoiceSeparation.load(std::memory_order_relaxed) * juce::MathConstants<float>::pi / 180.0f;
    float chMix = chorusMixLevel.load(std::memory_order_relaxed);
    float fbDepthCents = feedbackLfoDepth.load(std::memory_order_relaxed) / 1200.0f; float fbSpeedInc = (feedbackLfoSpeed.load(std::memory_order_relaxed) * juce::MathConstants<float>::twoPi) / currentSampleRate;
    
    float mDryA = masterDryAnchor.load(std::memory_order_relaxed); float cCeil = clipperCeiling.load(std::memory_order_relaxed); float cDrive = clipperDrive.load(std::memory_order_relaxed);

    int baseTarget = targetWindowSize.load(std::memory_order_relaxed);
    if (baseTarget != lastBaseWindowSize) {
        lastBaseWindowSize = baseTarget; currentWindowSize = (float)(baseTarget * 2);
        tap_w1_1 = std::fmod(tap_w1_1, currentWindowSize); tap_w1_2 = std::fmod(tap_w1_1 + (currentWindowSize * 0.5f), currentWindowSize);
        tap_w2_1 = std::fmod(tap_w2_1, currentWindowSize); tap_w2_2 = std::fmod(tap_w2_1 + (currentWindowSize * 0.5f), currentWindowSize);
        tap_w3_1 = std::fmod(tap_w3_1, currentWindowSize); tap_w3_2 = std::fmod(tap_w3_1 + (currentWindowSize * 0.5f), currentWindowSize);
        tap_w4_1 = std::fmod(tap_w4_1, currentWindowSize); tap_w4_2 = std::fmod(tap_w4_1 + (currentWindowSize * 0.5f), currentWindowSize);
        tap_w5_1 = std::fmod(tap_w5_1, currentWindowSize); tap_w5_2 = std::fmod(tap_w5_1 + (currentWindowSize * 0.5f), currentWindowSize);
    }

    if (currentFreezeTrigger && !wasFrozen) {
        freezePlayCounter = 0;
        freezeStartIdx = freezeWriteIdx;
    }
    wasFrozen = currentFreezeTrigger;

    int numProcessChannels = std::min(buffer.getNumChannels(), 2);
    juce::dsp::AudioBlock<float> audioBlock = juce::dsp::AudioBlock<float>(buffer).getSubsetChannelBlock(0, (size_t)numProcessChannels);
    
    juce::dsp::AudioBlock<float> osBlock = oversampler->processSamplesUp (audioBlock);

    auto* channelDataL = osBlock.getChannelPointer(0);
    auto* channelDataR = osBlock.getNumChannels() > 1 ? osBlock.getChannelPointer(1) : nullptr;
    int numSamples = (int) osBlock.getNumSamples();
    float inPeak = 0.0f, outPeak = 0.0f;

    auto processEngine = [&](float& t1, float& t2, float rate) {
        auto get16PointSample = [&](float tapPos) {
            float safeTapPos = tapPos + 9.0f; int iTap = (int)safeTapPos; float frac = safeTapPos - (float)iTap;
            float out = 0.0f; int baseIdx = writeIndex - iTap + MAX_BUFFER_SIZE;
            for (int j = -7; j <= 8; j++) {
                int idx = (baseIdx + j) & BUFFER_MASK; float absX = std::abs(frac - (float)j);
                float floatIdx = absX * 2047.875f; int lutIdx1 = (int)floatIdx;
                float sincVal; if (lutIdx1 >= SINC_LUT_SIZE - 1) sincVal = sincLUT[SINC_LUT_SIZE - 1];
                else { float fIdx = floatIdx - (float)lutIdx1; sincVal = sincLUT[lutIdx1] + fIdx * (sincLUT[lutIdx1 + 1] - sincLUT[lutIdx1]); }
                out += delayBuffer[idx] * sincVal;
            }
            return out;
        };
        float s1 = get16PointSample(t1); float s2 = get16PointSample(t2);
        int idx1 = std::clamp((int)((t1 / currentWindowSize) * (HANN_LUT_SIZE - 1)), 0, HANN_LUT_SIZE - 1);
        int idx2 = std::clamp((int)((t2 / currentWindowSize) * (HANN_LUT_SIZE - 1)), 0, HANN_LUT_SIZE - 1);
        
        t1 += rate; while (t1 >= currentWindowSize) t1 -= currentWindowSize; while (t1 < 0.0f) t1 += currentWindowSize;
        t2 += rate; while (t2 >= currentWindowSize) t2 -= currentWindowSize; while (t2 < 0.0f) t2 += currentWindowSize;
        return (s1 * hannLUT[idx1]) + (s2 * hannLUT[idx2]);
    };

    float fbIntervals[5] = { 0.0f, 12.0f, 19.0f, 24.0f, 28.0f };
    float fbTargetRatio = std::pow(2.0f, fbIntervals[std::max(0, feedbackHarmonicIndex.load()) % 5] / 12.0f);

    for (int i = 0; i < numSamples; ++i) {
        float currentInGain = smoothedInputGain.getNextValue(); float currentOutGain = smoothedOutputGain.getNextValue();
        float currentVolGain = smoothedVolGain.getNextValue(); float wBlend = smoothedWBlend.getNextValue();
        float fBlend = smoothedFBlend.getNextValue(); float cpBlend = smoothedCpBlend.getNextValue();
        float syBlend = smoothedSyBlend.getNextValue(); float pdBlend = smoothedPdBlend.getNextValue();
        
        int safeWheel;
        if (isVolumeMode.load(std::memory_order_relaxed)) safeWheel = 8192;
        else safeWheel = std::clamp(pWheel, 0, PITCH_LUT_SIZE - 1);
        
        float raw_input = channelDataR ? (channelDataL[i] + channelDataR[i]) * 0.5f * currentInGain : channelDataL[i] * currentInGain;
        float input = raw_input - dc_state_in + 0.995f * dc_state_out + 1e-15f; dc_state_in = raw_input; dc_state_out = input;
        inPeak = std::max(inPeak, std::abs(input)); float absIn = std::abs(input);
        if (absIn > inputEnvelope) inputEnvelope = inputEnvelope * 0.9457f + absIn * 0.0543f + 1e-15f; else inputEnvelope = inputEnvelope * 0.99975f + absIn * 0.00025f + 1e-15f;
        if (swellActive) { if (inputEnvelope > sens) swellGain = std::min(1.0f, swellGain + sAtt); else swellGain = std::max(0.0f, swellGain - sRel); }
        else swellGain = std::min(1.0f, swellGain + (0.00125f * osInv));
        
        float writeVal = input;

        if (synth) {
            synthEnvelope = (inputEnvelope > 0.005f) ? std::min(1.0f, synthEnvelope + sAtt2) : std::max(0.0f, synthEnvelope - sRel2);
            writeVal = std::sin(writeVal * sDrive); float currentCutoff = std::min(0.99f, sCut + (sEnvD * synthEnvelope));
            synthFilter = synthFilter + currentCutoff * (writeVal - synthFilter) + 1e-15f; writeVal = synthFilter * sBoost;
        }
        if (pad) {
            padEnvelope = (inputEnvelope > 0.005f) ? std::min(1.0f, padEnvelope + pAtt) : std::max(0.0f, padEnvelope - pRel);
            writeVal *= padEnvelope;
        }

        if (!currentFreezeTrigger) { freezeLength = targetFreezeLength.load(std::memory_order_relaxed) * 2; freezeBuffer[freezeWriteIdx] = writeVal; freezeWriteIdx++; if (freezeWriteIdx >= freezeLength) freezeWriteIdx = 0; }
        if (currentFreezeTrigger) freezeRamp = std::min(1.0f, freezeRamp + fFadeIn); else freezeRamp = std::max(0.0f, freezeRamp - fFadeOut);
        float freezeOut = 0.0f;
        if (freezeRamp > 0.0f) {
            float phase = (float)freezePlayCounter / (float)freezeLength; int i1 = (freezeStartIdx + freezePlayCounter) % freezeLength;
            int i2 = (freezeStartIdx + freezePlayCounter + freezeLength / 2) % freezeLength; float phase2 = phase + 0.5f; if (phase2 >= 1.0f) phase2 -= 1.0f;
            int l1 = std::clamp((int)(phase * (HANN_LUT_SIZE - 1)), 0, HANN_LUT_SIZE - 1); int l2 = std::clamp((int)(phase2 * (HANN_LUT_SIZE - 1)), 0, HANN_LUT_SIZE - 1);
            float rawFreeze = (freezeBuffer[i1] * hannLUT[l1]) + (freezeBuffer[i2] * hannLUT[l2]);
            float d1 = apf1Buffer[apf1Idx]; float a1 = -0.6f * rawFreeze + d1; apf1Buffer[apf1Idx] = rawFreeze + 0.6f * d1 + 1e-15f; apf1Idx++; if (apf1Idx >= 4036) apf1Idx = 0;
            float d2 = apf2Buffer[apf2Idx]; float a2 = -0.6f * a1 + d2; apf2Buffer[apf2Idx] = a1 + 0.6f * d2 + 1e-15f; apf2Idx++; if (apf2Idx >= 3452) apf2Idx = 0;
            freezeOut = a2 * freezeRamp; freezePlayCounter++; if (freezePlayCounter >= freezeLength) freezePlayCounter = 0;
        }
        float valToWrite = writeVal; if (currentFreezeTrigger && freezeRamp > 0.0f && fPadBends) valToWrite = (writeVal * (1.0f - freezeRamp)) + freezeOut;
        delayBuffer[writeIndex] = std::clamp(valToWrite, -1.0f, 1.0f);
        
        float f_w1 = pitchShiftLUT[lutReadIdx][safeWheel];
        if (vibrato) {
            float vibHz = effectMemory[9].load(std::memory_order_relaxed); if (vibHz <= 0.0f) vibHz = 2.0f;
            vibratoLfoPhase += (vibHz * juce::MathConstants<float>::twoPi) / currentSampleRate;
            if (vibratoLfoPhase >= juce::MathConstants<float>::twoPi) vibratoLfoPhase -= juce::MathConstants<float>::twoPi;
            f_w1 = pitchShiftLUT[lutReadIdx][safeWheel] * std::exp2((vibratoDepth.load(std::memory_order_relaxed) / 1200.0f) * std::sin(vibratoLfoPhase));
        }

        float f_w2 = pitchShiftLUT[lutReadIdx][safeWheel] * harmRat;
        float f_w3 = pitchShiftLUT[lutReadIdx][safeWheel] * chRatio;
        float f_w4 = 1.0f; float f_w5 = 1.0f;

        if (chorus) {
            chorusLfoPhase += chSpeedInc; if (chorusLfoPhase >= juce::MathConstants<float>::twoPi) chorusLfoPhase -= juce::MathConstants<float>::twoPi;
            f_w3 *= std::exp2(chDepth * std::sin(chorusLfoPhase));
        }
        if (feedback || feedbackRamp > 0.0f) {
            feedbackLfoPhase += fbSpeedInc; if (feedbackLfoPhase >= juce::MathConstants<float>::twoPi) feedbackLfoPhase -= juce::MathConstants<float>::twoPi;
            float drift = std::exp2(fbDepthCents * std::sin(feedbackLfoPhase));
            f_w4 = 1.0f * drift; f_w5 = pitchShiftLUT[lutReadIdx][safeWheel] * fbTargetRatio * drift;
        }

        ratio_w1 += (f_w1 - ratio_w1) * wGlide + 1e-15f;
        ratio_w2 += (f_w2 - ratio_w2) * wGlide + 1e-15f;
        ratio_w3 += (f_w3 - ratio_w3) * wGlide + 1e-15f;
        ratio_w4 += (f_w4 - ratio_w4) * wGlide + 1e-15f;
        ratio_w5 += (f_w5 - ratio_w5) * wGlide + 1e-15f;

        auto getCenteringRate = [&](float tap) {
            float dist = tap; if (dist > currentWindowSize * 0.5f) dist -= currentWindowSize;
            return -dist * 0.0001f;
        };

        float r1 = 1.0f - ratio_w1; if (std::abs(r1) < 0.001f || feedback) r1 += getCenteringRate(tap_w1_1);
        float r2 = 1.0f - ratio_w2; if (std::abs(r2) < 0.001f) r2 += getCenteringRate(tap_w2_1);
        float r3 = 1.0f - ratio_w3; if (std::abs(r3) < 0.001f || chorus) r3 += getCenteringRate(tap_w3_1);
        float r4 = 1.0f - ratio_w4; if (std::abs(r4) < 0.001f || feedback) r4 += getCenteringRate(tap_w4_1);
        float r5 = 1.0f - ratio_w5; if (std::abs(r5) < 0.001f || feedback) r5 += getCenteringRate(tap_w5_1);

        float w1 = processEngine(tap_w1_1, tap_w1_2, r1);
        float w2 = harm ? processEngine(tap_w2_1, tap_w2_2, r2) : 0.0f;
        float w3 = chorus ? processEngine(tap_w3_1, tap_w3_2, r3) : 0.0f;
        float w4 = 0.0f, w5 = 0.0f;
        if (feedback || feedbackRamp > 0.0f) {
            w4 = processEngine(tap_w4_1, tap_w4_2, r4);
            w5 = processEngine(tap_w5_1, tap_w5_2, r5);
        }
        writeIndex = (writeIndex + 1) & BUFFER_MASK;

        float feedbackOut = 0.0f;
        if (feedback || feedbackRamp > 0.0f) {
            if (feedback) { if (inputEnvelope > fbGate) feedbackRamp = std::min(1.0f, feedbackRamp + fbSwellSpd); else feedbackRamp = std::max(0.0f, feedbackRamp - fbMuteRel); }
            else feedbackRamp = std::max(0.0f, feedbackRamp - fbBypassDec);
            float bloom = std::max(0.0f, std::min((feedbackRamp - fbBloomPt) * 2.0f, 1.0f));
            float bloomed = (currentFreezeTrigger && freezeRamp > 0.0f) ? freezeOut : (w4 * (1.0f - bloom)) + (w5 * bloom);
            fbHpfState += fbMudFilt * (bloomed - fbHpfState) + 1e-15f;
            float scream = std::clamp((bloomed - fbHpfState) * fbSatDrive, -1.0f, 1.0f);
            feedbackFilter = feedbackFilter * (1.0f - fbLpWarmth) + scream * fbLpWarmth + 1e-15f;
            float rawFb = feedbackFilter * std::pow(feedbackRamp, fbSwCurve) * fbMixLvl;
            int rIdx = (fbDelayWriteIdx - (int)(currentSampleRate * (fbAcDist / 1000.0f)) + FB_BUFFER_SIZE) & FB_BUFFER_MASK;
            fbDelayBuffer[fbDelayWriteIdx] = rawFb; fbDelayWriteIdx = (fbDelayWriteIdx + 1) & FB_BUFFER_MASK; feedbackOut = fbDelayBuffer[rIdx];
        }
        
        if (pad) padFilterL = padFilterL * 0.95f + w1 * 0.05f; else padFilterL = padFilterL * 0.95f;
        
        bool isAnyEffectActive = whammy || harm || chorus || feedback || synth || pad || currentFreezeTrigger || vibrato || capo;
        bool isDryBlendedEffect = chorus || pad || currentFreezeTrigger || feedback || (freezeRamp > 0.0f) || (feedbackRamp > 0.0f);
        bool isCoreReplacement = capo || synth || vibrato || pad || harm || whammy;
        
        float mixedSignal = 0.0f;
        if (!isAnyEffectActive && freezeRamp <= 0.0f && feedbackRamp <= 0.0f && padFilterL < 0.001f) {
            mixedSignal = input;
        } else {
            if (isDryBlendedEffect) {
                if (!isCoreReplacement) mixedSignal += (input * mDryA);
                mixedSignal += (w1 * 0.4f);
            } else if (harm) {
                mixedSignal += (w1 * 0.5f);
            } else {
                float vB = vibratoWetBlend.load(std::memory_order_relaxed);
                if (vibrato) mixedSignal += (input * (1.0f - vB)) + (w1 * vB);
                else if (synth) mixedSignal += (input * (1.0f - syBlend)) + (w1 * syBlend);
                else if (capo) mixedSignal += (input * (1.0f - cpBlend)) + (w1 * cpBlend);
                else if (whammy) mixedSignal += (input * (1.0f - wBlend)) + (w1 * wBlend);
                else mixedSignal += w1;
            }
            if (harm) mixedSignal += (w2 * 0.5f);
            if (chorus) mixedSignal += (w3 * 0.4f);
            if (pad || padFilterL > 0.001f) mixedSignal += (padFilterL * 1.5f);
            if (!currentFreezeTrigger && freezeRamp > 0.0f) mixedSignal += (freezeOut * 0.5f);
            if (feedback || feedbackRamp > 0.0f) mixedSignal += (feedbackOut * 0.6f);

            if (mixedSignal > cCeil) mixedSignal = cCeil; else if (mixedSignal < -cCeil) mixedSignal = -cCeil;
            mixedSignal = mixedSignal * (1.0f - (cDrive * mixedSignal * mixedSignal));
        }

        float finalOutL = std::clamp(mixedSignal * currentOutGain * swellGain * currentVolGain, -1.0f, 1.0f);
        float finalOutR = finalOutL;
        
        // Final Stereo Spread
        if (harm && hStereo) {
            finalOutR = std::clamp((w1 * hDryV) * currentOutGain * swellGain * currentVolGain, -1.0f, 1.0f);
        }

        channelDataL[i] = finalOutL; if (channelDataR) channelDataR[i] = finalOutR;
        outPeak = std::max({outPeak, std::abs(finalOutL), std::abs(finalOutR)});
    }
    
    oversampler->processSamplesDown (audioBlock);
    ui_audio_level.store(std::max(inPeak, (float)ui_audio_level.load(std::memory_order_relaxed) * 0.95f), std::memory_order_relaxed);
    ui_output_level.store(std::max(outPeak, (float)ui_output_level.load(std::memory_order_relaxed) * 0.95f), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* MultiFxProcessor::createEditor() { return new MultiFxEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MultiFxProcessor(); }

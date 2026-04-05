#include "PluginProcessor.h"
#include "PluginEditor.h"

MultiFxProcessor::MultiFxProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      juce::Thread("LUT_Builder_Thread")
{
    effectMemory[0].store(12.0f);
    effectMemory[1].store(12.0f);
    effectMemory[2].store(12.0f);
    effectMemory[3].store(5.0f);
    effectMemory[4].store(-2.0f);
    effectMemory[5].store(-12.0f);
    effectMemory[6].store(-12.0f);
    effectMemory[7].store(12.0f);
    effectMemory[8].store(0.0f);

    for (int i = 0; i < PITCH_LUT_SIZE; i++) {
        pitchShiftLUT[0][i] = 1.0f;
        pitchShiftLUT[1][i] = 1.0f;
        pitchShiftLUT[2][i] = 1.0f;
    }

    for (int i = 0; i < HANN_LUT_SIZE; i++) {
        hannLUT[i] = std::sin(juce::MathConstants<float>::pi * ((float)i / (float)(HANN_LUT_SIZE - 1)));
    }
    
    oversampler = std::make_unique<juce::dsp::Oversampling<float>>(2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true);
    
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
    for (int i = 0; i < 9; i++) stream.writeFloat(effectMemory[i].load());
    
    stream.writeFloat(inputGain.load());
    stream.writeFloat(outputGain.load());
    stream.writeInt(lastPitchWheelValue.load());
    
    stream.writeBool(isEffectOn.load());
    stream.writeBool(isSwellActive.load());
    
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
}

void MultiFxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (sizeInBytes < 200) return;

    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    if (sizeInBytes > 0) {
        
        activeEffectMode.store(std::clamp(stream.readInt(), 0, 8));
        
        for (int i = 0; i < 9; i++) effectMemory[i].store(std::clamp(stream.readFloat(), -24.0f, 24.0f));
        
        if (effectMemory[0].load() == 0.0f && effectMemory[5].load() == 0.0f) {
            effectMemory[0].store(12.0f);
            effectMemory[5].store(-12.0f);
        }
        
        inputGain.store(std::clamp(stream.readFloat(), 0.0f, 4.0f));
        outputGain.store(std::clamp(stream.readFloat(), 0.0f, 4.0f));
        lastPitchWheelValue.store(std::clamp(stream.readInt(), 0, 16383));
        
        isEffectOn.store(stream.readBool());
        isSwellActive.store(stream.readBool());
        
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
    int mode = activeEffectMode.load(std::memory_order_relaxed);
    float harmRatio = (mode == 3) ? std::pow(2.0f, effectMemory[3].load(std::memory_order_relaxed) / 12.0f) : 1.0f;
    harmonyRatio.store(harmRatio, std::memory_order_relaxed);

    int currentRead = currentlyReadingLut.load(std::memory_order_acquire);
    int currentActive = activeLutIndex.load(std::memory_order_acquire);
    
    int writeIdx = 0;
    while (writeIdx == currentRead || writeIdx == currentActive) {
        writeIdx++;
    }

    for (int i = 0; i < PITCH_LUT_SIZE; i++) {
        float totalShift = 0.0f;
        if (mode != 2) {
            
            float normalizedThrow;
            if (i >= 8192) {
                normalizedThrow = (float)(i - 8192) / 8191.0f;
            } else {
                normalizedThrow = (float)(i - 8192) / 8192.0f;
            }
            float dynamicBend = (normalizedThrow >= 0.0f) ? (effectMemory[0].load(std::memory_order_relaxed) * normalizedThrow) : (effectMemory[5].load(std::memory_order_relaxed) * std::abs(normalizedThrow));
            
            float basePitch = 0.0f;
            if (mode == 4) basePitch = effectMemory[4].load(std::memory_order_relaxed);
            else if (mode == 5) basePitch = effectMemory[6].load(std::memory_order_relaxed);
            else if (mode == 6) basePitch = effectMemory[7].load(std::memory_order_relaxed);
            
            totalShift = basePitch + dynamicBend;
        } else {
            float intervals[5] = { 0.0f, 12.0f, 19.0f, 24.0f, 28.0f };
            unsigned int safeIndex = (unsigned int)std::max(0, feedbackHarmonicIndex.load(std::memory_order_relaxed));
            totalShift = intervals[safeIndex % 5];
        }
        pitchShiftLUT[writeIdx][i] = std::pow(2.0f, totalShift / 12.0f);
    }
    
    activeLutIndex.store(writeIdx, std::memory_order_release);
}

void MultiFxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    oversampler->initProcessing(static_cast<size_t>(samplesPerBlock));
    oversampler->reset();
    
    // FIX: Report accurate oversampling latency to the host DAW for perfect Automatic Delay Compensation
    setLatencySamples(oversampler->getLatencyInSamples());
    
    currentSampleRate = (float)sampleRate * 4.0f;
    
    std::fill(delayBuffer, delayBuffer + MAX_BUFFER_SIZE, 0.0f);
    std::fill(freezeBuffer, freezeBuffer + MAX_BUFFER_SIZE, 0.0f);
    std::fill(apf1Buffer, apf1Buffer + 4036, 0.0f);
    std::fill(apf2Buffer, apf2Buffer + 3452, 0.0f);
    std::fill(fbDelayBuffer, fbDelayBuffer + 131072, 0.0f);
    
    writeIndex = 0;
    fbDelayWriteIdx = 0;
    freezeWriteIdx = 0;
    freezePlayCounter = 0;
    freezeStartIdx = 0;
    
    currentWindowSize = (float)targetWindowSize.load() * 4.0f;
    tap1 = 0.0f; tap2 = currentWindowSize * 0.5f; ratio1 = 1.0f;
    tap1_2 = 0.0f; tap2_2 = currentWindowSize * 0.5f; ratio2 = 1.0f;
    tap1_dry = 0.0f; tap2_dry = currentWindowSize * 0.5f; ratioDry = 1.0f;

    dc_state_in = 0.0f;
    dc_state_out = 0.0f;
    padEnvelope = 0.0f;
    padFilter = 0.0f;
    synthFilter = 0.0f;
    synthEnvelope = 0.0f;
    feedbackFilter = 0.0f;
    chorusLfoPhase = 0.0f;
    feedbackLfoPhase = 0.0f;
    inputEnvelope = 0.0f;
    fbHpfState = 0.0f;
    swellGain = 0.0f;
    feedbackRamp = 0.0f;
    freezeRamp = 0.0f;
    wasFrozen = false;

    smoothedInputGain.reset(currentSampleRate, 0.05);
    smoothedInputGain.setCurrentAndTargetValue(inputGain.load());
    
    smoothedOutputGain.reset(currentSampleRate, 0.05);
    smoothedOutputGain.setCurrentAndTargetValue(outputGain.load());
    
    smoothedVolGain.reset(currentSampleRate, 0.05);
    smoothedVolGain.setCurrentAndTargetValue(volumePedalGain.load());
    
    smoothedWBlend.reset(currentSampleRate, 0.05);
    smoothedWBlend.setCurrentAndTargetValue(whammyWetBlend.load());
    
    smoothedFBlend.reset(currentSampleRate, 0.05);
    smoothedFBlend.setCurrentAndTargetValue(freezeWetBlend.load());
    
    smoothedCpBlend.reset(currentSampleRate, 0.05);
    smoothedCpBlend.setCurrentAndTargetValue(capoWetBlend.load());
    
    smoothedSyBlend.reset(currentSampleRate, 0.05);
    smoothedSyBlend.setCurrentAndTargetValue(synthWetBlend.load());
    
    smoothedPdBlend.reset(currentSampleRate, 0.05);
    smoothedPdBlend.setCurrentAndTargetValue(padWetBlend.load());
}

void MultiFxProcessor::releaseResources() {}

void MultiFxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    if (buffer.getNumChannels() == 0 || buffer.getNumSamples() == 0) return;

    for (int i = 2; i < buffer.getNumChannels(); ++i) {
        buffer.clear(i, 0, buffer.getNumSamples());
    }

    juce::ScopedNoDenormals noDenormals;

    int mode = activeEffectMode.load(std::memory_order_relaxed);
    bool effectOn = isEffectOn.load(std::memory_order_relaxed);
    bool swellActive = isSwellActive.load(std::memory_order_relaxed) || (mode == 8 && effectOn);
    int pWheel = lastPitchWheelValue.load(std::memory_order_relaxed);
    
    int lutReadIdx = activeLutIndex.load(std::memory_order_acquire);
    currentlyReadingLut.store(lutReadIdx, std::memory_order_release);

    for (const auto midiMessage : midiMessages) {
        auto msg = midiMessage.getMessage();
        if (msg.isPitchWheel()) {
            pWheel = msg.getPitchWheelValue();
            lastPitchWheelValue.store(pWheel, std::memory_order_relaxed);
        } else if (msg.isController()) {
            int ccNum = msg.getControllerNumber();
            int ccVal = msg.getControllerValue();
            
            if (ccNum == 20) {
                isVolumeMode.store(ccVal >= 64);
                if (ccVal < 64) volumePedalGain.store(1.0f);
            } else if (ccNum == 8 && mode == 1) {
                isEffectOn.store(ccVal >= 64);
                effectOn = (ccVal >= 64);
            } else if (ccNum == 9 && mode == 2) {
                isEffectOn.store(ccVal >= 64);
                effectOn = (ccVal >= 64);
            } else if (ccNum == 10 && mode == 3) {
                isEffectOn.store(ccVal >= 64);
                effectOn = (ccVal >= 64);
            } else if (ccNum == 12 && mode == 4) {
                isEffectOn.store(ccVal >= 64);
                effectOn = (ccVal >= 64);
            } else if (ccNum == 13 && mode == 5) {
                isEffectOn.store(ccVal >= 64);
                effectOn = (ccVal >= 64);
            } else if (ccNum == 14 && mode == 6) {
                isEffectOn.store(ccVal >= 64);
                effectOn = (ccVal >= 64);
            } else if (ccNum == 15 && mode == 7) {
                isEffectOn.store(ccVal >= 64);
                effectOn = (ccVal >= 64);
            } else if (ccNum == 16 && mode == 8) {
                isSwellActive.store(ccVal >= 64);
                swellActive = (ccVal >= 64) || (mode == 8 && effectOn);
            } else if (ccNum == 7) {
                if (ccVal >= 64) {
                    isEffectOn.store(false);
                    effectOn = false;
                } else {
                    activeEffectMode.store(0);
                    mode = 0;
                    isEffectOn.store(true);
                    effectOn = true;
                }
                triggerLutUpdate();
            } else if (ccNum == 11) {
                int m = juce::jmap(ccVal, 0, 127, 0, 16383);
                pWheel = m;
                lastPitchWheelValue.store(m, std::memory_order_relaxed);
            } else if (ccNum == 17) {
                if (mode == 0 || mode == 1) {
                    float val = effectMemory[5].load();
                    effectMemory[5].store(std::clamp(val + (ccVal < 64 ? 1.0f : -1.0f), -24.0f, 24.0f));
                } else if (mode == 4) {
                    float val = effectMemory[4].load();
                    effectMemory[4].store(std::clamp(val + (ccVal < 64 ? 0.01f : -0.01f), -24.0f, 24.0f));
                } else if (mode == 2) {
                    int currentFb = feedbackHarmonicIndex.load();
                    feedbackHarmonicIndex.store((currentFb + (ccVal < 64 ? 1 : 4)) % 5);
                } else {
                    int slot = mode;
                    if (mode == 5) slot = 6;
                    else if (mode == 6) slot = 7;
                    else if (mode == 7) slot = 8;
                    if (slot != 8) {
                        float val = effectMemory[slot].load();
                        effectMemory[slot].store(std::clamp(val + (ccVal < 64 ? 1.0f : -1.0f), -24.0f, 24.0f));
                    }
                }
                triggerLutUpdate();
            } else if (ccNum == 18) {
                if (mode == 0 || mode == 1) {
                    float val = effectMemory[0].load();
                    effectMemory[0].store(std::clamp(val + (ccVal < 64 ? 1.0f : -1.0f), -24.0f, 24.0f));
                } else if (mode == 4) {
                    float val = effectMemory[4].load();
                    effectMemory[4].store(std::clamp(val + (ccVal < 64 ? 1.0f : -1.0f), -24.0f, 24.0f));
                } else if (mode == 2) {
                    int currentFb = feedbackHarmonicIndex.load();
                    feedbackHarmonicIndex.store((currentFb + (ccVal < 64 ? 1 : 4)) % 5);
                } else {
                    int slot = mode;
                    if (mode == 5) slot = 6;
                    else if (mode == 6) slot = 7;
                    else if (mode == 7) slot = 8;
                    if (slot != 8) {
                        float val = effectMemory[slot].load();
                        effectMemory[slot].store(std::clamp(val + (ccVal < 64 ? 1.0f : -1.0f), -24.0f, 24.0f));
                    }
                }
                triggerLutUpdate();
            } else if (ccNum == 4 && ccVal >= 64) {
                mode = (mode == 0) ? 8 : (mode - 1);
                activeEffectMode.store(mode);
                effectOn = (mode != 1);
                isEffectOn.store(effectOn);
                triggerLutUpdate();
            } else if (ccNum == 5 && ccVal >= 64) {
                mode = (mode + 1) % 9;
                activeEffectMode.store(mode);
                effectOn = (mode != 1);
                isEffectOn.store(effectOn);
                triggerLutUpdate();
            }
        }
    }
    
    if (isVolumeMode.load(std::memory_order_relaxed)) {
        volumePedalGain.store((float)pWheel / 16383.0f, std::memory_order_relaxed);
    }
    
    smoothedInputGain.setTargetValue(inputGain.load(std::memory_order_relaxed));
    smoothedOutputGain.setTargetValue(outputGain.load(std::memory_order_relaxed));
    float targetVol = isVolumeMode.load(std::memory_order_relaxed) ? volumePedalGain.load(std::memory_order_relaxed) : 1.0f;
    smoothedVolGain.setTargetValue(targetVol);
    smoothedWBlend.setTargetValue(whammyWetBlend.load(std::memory_order_relaxed));
    smoothedFBlend.setTargetValue(freezeWetBlend.load(std::memory_order_relaxed));
    smoothedCpBlend.setTargetValue(capoWetBlend.load(std::memory_order_relaxed));
    smoothedSyBlend.setTargetValue(synthWetBlend.load(std::memory_order_relaxed));
    smoothedPdBlend.setTargetValue(padWetBlend.load(std::memory_order_relaxed));

    float osInv = 0.25f;

    float wGlide = whammyGlide.load(std::memory_order_relaxed) * osInv;
    float sens = swellSensitivity.load(std::memory_order_relaxed);
    float sAtt = swellAttack.load(std::memory_order_relaxed) * osInv;
    float sRel = swellRelease.load(std::memory_order_relaxed) * osInv;
    
    float sDrive = synthDrive.load(std::memory_order_relaxed);
    float sAtt2 = synthAttack.load(std::memory_order_relaxed) * osInv;
    float sRel2 = synthRelease.load(std::memory_order_relaxed) * osInv;
    float sCut = synthFilterCutoff.load(std::memory_order_relaxed) * osInv;
    
    // FIX: Scaled the Synth Envelope Depth by osInv so it doesn't violently blow out the 4x filter
    float sEnvD = synthFilterEnvDepth.load(std::memory_order_relaxed) * osInv;
    
    float sBoost = synthVolumeBoost.load(std::memory_order_relaxed);
    
    float pAtt = padAttack.load(std::memory_order_relaxed) * osInv;
    float pRel = padRelease.load(std::memory_order_relaxed) * osInv;
    float pCut = padFilterCutoff.load(std::memory_order_relaxed) * osInv;
    float pBoost = padVolumeBoost.load(std::memory_order_relaxed);
    
    bool fPadBends = freezePadBends.load(std::memory_order_relaxed);
    float fFadeIn = freezeFadeIn.load(std::memory_order_relaxed) * osInv;
    float fFadeOut = freezeFadeOut.load(std::memory_order_relaxed) * osInv;
    
    float harmRat = harmonyRatio.load(std::memory_order_relaxed);
    bool hStereo = harmonizerStereo.load(std::memory_order_relaxed);
    float hDryV = harmonyDryVol.load(std::memory_order_relaxed);
    float hWetV = harmonyWetVol.load(std::memory_order_relaxed);
    
    float fbGate = feedbackGateThreshold.load(std::memory_order_relaxed);
    float fbSwellSpd = feedbackSwellSpeed.load(std::memory_order_relaxed) * osInv;
    float fbMuteRel = feedbackMuteRelease.load(std::memory_order_relaxed) * osInv;
    float fbBypassDec = feedbackBypassDecay.load(std::memory_order_relaxed) * osInv;
    float fbBloomPt = feedbackBloomPoint.load(std::memory_order_relaxed);
    float fbMudFilt = feedbackMudFilter.load(std::memory_order_relaxed) * osInv;
    float fbSatDrive = feedbackSaturationDrive.load(std::memory_order_relaxed);
    float fbLpWarmth = feedbackLowPassWarmth.load(std::memory_order_relaxed) * osInv;
    float fbSwCurve = feedbackSwellCurve.load(std::memory_order_relaxed);
    float fbMixLvl = feedbackMixLevel.load(std::memory_order_relaxed);
    float fbAcDist = feedbackAcousticDistance.load(std::memory_order_relaxed);
    
    float chRatio = std::pow(2.0f, effectMemory[8].load(std::memory_order_relaxed) / 12.0f);
    float chDepth = chorusLfoDepth.load(std::memory_order_relaxed) / 1200.0f;
    float chSpeedInc = (chorusLfoSpeed.load(std::memory_order_relaxed) * juce::MathConstants<float>::twoPi) / currentSampleRate;
    float chPhaseSep = chorusVoiceSeparation.load(std::memory_order_relaxed) * juce::MathConstants<float>::pi / 180.0f;
    float chMix = chorusMixLevel.load(std::memory_order_relaxed);
    
    float fbDepthCents = feedbackLfoDepth.load(std::memory_order_relaxed) / 1200.0f;
    float fbSpeedInc = (feedbackLfoSpeed.load(std::memory_order_relaxed) * juce::MathConstants<float>::twoPi) / currentSampleRate;

    int newTarget = targetWindowSize.load(std::memory_order_relaxed) * 4;
    if ((float)newTarget != currentWindowSize) {
        currentWindowSize = (float)newTarget;
        tap1 = std::fmod(tap1, currentWindowSize); tap2 = std::fmod(tap1 + (currentWindowSize * 0.5f), currentWindowSize);
        tap1_2 = std::fmod(tap1_2, currentWindowSize); tap2_2 = std::fmod(tap1_2 + (currentWindowSize * 0.5f), currentWindowSize);
        tap1_dry = std::fmod(tap1_dry, currentWindowSize); tap2_dry = std::fmod(tap1_dry + (currentWindowSize * 0.5f), currentWindowSize);
    }

    bool currentFreezeTrigger = (mode == 1 && effectOn);
    
    if (currentFreezeTrigger && !wasFrozen) {
        freezePlayCounter = 0;
        freezeStartIdx = freezeWriteIdx;
    }
    wasFrozen = currentFreezeTrigger;

    juce::dsp::AudioBlock<float> audioBlock (buffer);
    juce::dsp::AudioBlock<float> osBlock = oversampler->processSamplesUp (audioBlock);

    auto* channelDataL = osBlock.getChannelPointer(0);
    auto* channelDataR = osBlock.getNumChannels() > 1 ? osBlock.getChannelPointer(1) : nullptr;
    int numSamples = (int) osBlock.getNumSamples();
    
    float inPeak = 0.0f, outPeak = 0.0f;

    auto processEngine = [&](float& t1, float& t2, float rate) {
        auto get16PointSample = [&](float tapPos) {
            int iTap = (int)tapPos;
            float frac = tapPos - (float)iTap;
            float out = 0.0f;
            
            for (int j = -7; j <= 8; j++) {
                int idx = (writeIndex - iTap + j + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
                float x = frac - (float)j;
                if (x == 0.0f) {
                    out += delayBuffer[idx];
                } else {
                    float piX = juce::MathConstants<float>::pi * x;
                    float sinc = std::sin(piX) / piX;
                    // FIX: Re-centered the Hann window directly over x = 0 to restore perfect 16-point symmetry and prevent phase smearing
                    float window = 0.5f + 0.5f * std::cos(juce::MathConstants<float>::pi * x / 8.0f);
                    out += delayBuffer[idx] * sinc * window;
                }
            }
            return out;
        };

        float s1 = get16PointSample(t1 + 9.0f);
        float s2 = get16PointSample(t2 + 9.0f);
        
        int idx1 = std::clamp((int)((t1 / currentWindowSize) * (HANN_LUT_SIZE - 1)), 0, HANN_LUT_SIZE - 1);
        int idx2 = std::clamp((int)((t2 / currentWindowSize) * (HANN_LUT_SIZE - 1)), 0, HANN_LUT_SIZE - 1);
        
        t1 += rate;
        if (t1 >= currentWindowSize) t1 -= currentWindowSize;
        else if (t1 < 0.0f) t1 += currentWindowSize;

        t2 += rate;
        if (t2 >= currentWindowSize) t2 -= currentWindowSize;
        else if (t2 < 0.0f) t2 += currentWindowSize;
        
        return (s1 * hannLUT[idx1]) + (s2 * hannLUT[idx2]);
    };

    for (int i = 0; i < numSamples; ++i) {
        float currentInGain = smoothedInputGain.getNextValue();
        float currentOutGain = smoothedOutputGain.getNextValue();
        float currentVolGain = smoothedVolGain.getNextValue();
        float wBlend = smoothedWBlend.getNextValue();
        float fBlend = smoothedFBlend.getNextValue();
        float cpBlend = smoothedCpBlend.getNextValue();
        float syBlend = smoothedSyBlend.getNextValue();
        float pdBlend = smoothedPdBlend.getNextValue();
        
        int safeWheel = std::clamp(pWheel, 0, PITCH_LUT_SIZE - 1);

        float raw_input;
        if (channelDataR) {
            raw_input = (channelDataL[i] + channelDataR[i]) * 0.5f * currentInGain;
        } else {
            raw_input = channelDataL[i] * currentInGain;
        }
        
        float input = raw_input - dc_state_in + 0.995f * dc_state_out + 1e-15f;
        dc_state_in = raw_input;
        dc_state_out = input;
        
        inPeak = std::max(inPeak, std::abs(input));
        
        float absIn = std::abs(input);
        if (absIn > inputEnvelope) {
            inputEnvelope = inputEnvelope * 0.9457f + absIn * 0.0543f + 1e-15f;
        } else {
            inputEnvelope = inputEnvelope * 0.99975f + absIn * 0.00025f + 1e-15f;
        }
        
        if (swellActive) {
            if (inputEnvelope > sens) swellGain = std::min(1.0f, swellGain + sAtt);
            else swellGain = std::max(0.0f, swellGain - sRel);
        } else {
            swellGain = std::min(1.0f, swellGain + 0.00125f);
        }

        float writeVal = input;

        if (!currentFreezeTrigger) {
            freezeLength = targetFreezeLength.load(std::memory_order_relaxed) * 4;
            freezeBuffer[freezeWriteIdx] = writeVal;
            freezeWriteIdx++;
            if (freezeWriteIdx >= freezeLength) freezeWriteIdx = 0;
        }

        bool synth = (mode == 5);
        bool pad = (mode == 6);
        bool harm = (mode == 3);
        bool chorus = (mode == 7 && effectOn);
        bool feedback = (mode == 2 && effectOn);

        if (synth) {
            synthEnvelope = (inputEnvelope > 0.005f) ? std::min(1.0f, synthEnvelope + sAtt2) : std::max(0.0f, synthEnvelope - sRel2);
            writeVal = std::sin(writeVal * sDrive);
            
            float currentCutoff = std::min(0.99f, sCut + (sEnvD * synthEnvelope));
            synthFilter = synthFilter + currentCutoff * (writeVal - synthFilter) + 1e-15f;
            
            writeVal = synthFilter * sBoost;
        } else if (pad) {
            padEnvelope = (inputEnvelope > 0.005f) ? std::min(1.0f, padEnvelope + pAtt) : std::max(0.0f, padEnvelope - pRel);
            writeVal *= padEnvelope;
        }

        if (currentFreezeTrigger) freezeRamp = std::min(1.0f, freezeRamp + fFadeIn);
        else freezeRamp = std::max(0.0f, freezeRamp - fFadeOut);

        float freezeOut = 0.0f;
        if (freezeRamp > 0.0f) {
            float phase = (float)freezePlayCounter / (float)freezeLength;
            
            int i1 = (freezeStartIdx + freezePlayCounter) % freezeLength;
            int i2 = (freezeStartIdx + freezePlayCounter + freezeLength / 2) % freezeLength;
            
            float phase2 = phase + 0.5f;
            if (phase2 >= 1.0f) phase2 -= 1.0f;
            
            int l1 = std::clamp((int)(phase * (HANN_LUT_SIZE - 1)), 0, HANN_LUT_SIZE - 1);
            int l2 = std::clamp((int)(phase2 * (HANN_LUT_SIZE - 1)), 0, HANN_LUT_SIZE - 1);
            float rawFreeze = (freezeBuffer[i1] * hannLUT[l1]) + (freezeBuffer[i2] * hannLUT[l2]);
            
            float d1 = apf1Buffer[apf1Idx];
            float a1 = -0.6f * rawFreeze + d1;
            apf1Buffer[apf1Idx] = rawFreeze + 0.6f * d1 + 1e-15f;
            apf1Idx = (apf1Idx + 1) % 4036;
            
            float d2 = apf2Buffer[apf2Idx];
            float a2 = -0.6f * a1 + d2;
            apf2Buffer[apf2Idx] = a1 + 0.6f * d2 + 1e-15f;
            apf2Idx = (apf2Idx + 1) % 3452;
            
            freezeOut = a2 * freezeRamp;
            
            freezePlayCounter++;
            if (freezePlayCounter >= freezeLength) freezePlayCounter = 0;
        }

        float valToWrite = writeVal;
        if (currentFreezeTrigger && freezeRamp > 0.0f && fPadBends) {
            valToWrite = (writeVal * (1.0f - freezeRamp)) + freezeOut;
        }
        
        delayBuffer[writeIndex] = std::clamp(valToWrite, -1.0f, 1.0f);

        float currentTargetRatio1 = pitchShiftLUT[lutReadIdx][safeWheel];
        float currentTargetRatio2 = currentTargetRatio1 * harmRat;

        if (chorus) {
            chorusLfoPhase += chSpeedInc;
            if (chorusLfoPhase >= juce::MathConstants<float>::twoPi) chorusLfoPhase -= juce::MathConstants<float>::twoPi;
            float lfo1 = std::sin(chorusLfoPhase);
            float phase2 = chorusLfoPhase + chPhaseSep;
            float lfo2 = std::sin(phase2);
            
            currentTargetRatio1 = pitchShiftLUT[lutReadIdx][safeWheel] * chRatio * std::exp2(chDepth * lfo1);
            currentTargetRatio2 = pitchShiftLUT[lutReadIdx][safeWheel] * chRatio * std::exp2(chDepth * lfo2);
        } else if (feedback) {
            feedbackLfoPhase += fbSpeedInc;
            if (feedbackLfoPhase >= juce::MathConstants<float>::twoPi) feedbackLfoPhase -= juce::MathConstants<float>::twoPi;
            
            float driftMultiplier = std::exp2(fbDepthCents * std::sin(feedbackLfoPhase));
            currentTargetRatio1 = 1.0f * driftMultiplier;
            currentTargetRatio2 = pitchShiftLUT[lutReadIdx][8192] * driftMultiplier;
        }

        ratio1 += (currentTargetRatio1 - ratio1) * wGlide + 1e-15f;
        ratio2 += (currentTargetRatio2 - ratio2) * wGlide + 1e-15f;
        
        float rate1 = 1.0f - ratio1;
        float rate2 = 1.0f - ratio2;

        float out1 = processEngine(tap1, tap2, rate1);
        float out2 = 0.0f;
        
        if (feedback || feedbackRamp > 0.0f || harm || chorus) {
            out2 = processEngine(tap1_2, tap2_2, rate2);
        }
        
        float currentTargetRatioDry = pitchShiftLUT[lutReadIdx][safeWheel];
        ratioDry += (currentTargetRatioDry - ratioDry) * wGlide + 1e-15f;
        float rateDry = 1.0f - ratioDry;
        float bentDry = processEngine(tap1_dry, tap2_dry, rateDry);
        
        writeIndex = (writeIndex + 1) % MAX_BUFFER_SIZE;

        float feedbackOut = 0.0f;
        
        if (feedback) {
            if (inputEnvelope > fbGate) feedbackRamp = std::min(1.0f, feedbackRamp + fbSwellSpd);
            else feedbackRamp = std::max(0.0f, feedbackRamp - fbMuteRel);
        } else {
            feedbackRamp = std::max(0.0f, feedbackRamp - fbBypassDec);
        }
        
        float bloom = std::max(0.0f, std::min((feedbackRamp - fbBloomPt) * 2.0f, 1.0f));
        float bloomed = (out1 * (1.0f - bloom)) + (out2 * bloom);
        
        fbHpfState += fbMudFilt * (bloomed - fbHpfState) + 1e-15f;
        float driven = (bloomed - fbHpfState) * fbSatDrive;
        float scream = std::clamp(driven, -1.0f, 1.0f);
        
        feedbackFilter = feedbackFilter * (1.0f - fbLpWarmth) + scream * fbLpWarmth + 1e-15f;
        float rawFb = feedbackFilter * std::pow(feedbackRamp, fbSwCurve) * fbMixLvl;
        
        int offset = (int)(currentSampleRate * (fbAcDist / 1000.0f));
        if (offset > 131071) offset = 131071;
        int rIdx = (fbDelayWriteIdx - offset + 131072) % 131072;
        fbDelayBuffer[fbDelayWriteIdx] = rawFb;
        fbDelayWriteIdx = (fbDelayWriteIdx + 1) % 131072;
        feedbackOut = fbDelayBuffer[rIdx];
        
        float shiftedOutputL = out1;
        float shiftedOutputR = out1;

        if (!effectOn) {
            shiftedOutputL = (input * 0.8f) + (feedbackOut * 0.8f);
            shiftedOutputR = shiftedOutputL;
        } else if (harm) {
            if (hStereo) {
                shiftedOutputL = out2 * hWetV;
                shiftedOutputR = bentDry * hDryV;
            } else {
                shiftedOutputL = (bentDry * 0.6f * hDryV) + (out2 * 0.5f * hWetV);
                shiftedOutputR = shiftedOutputL;
            }
        } else if (chorus) {
            shiftedOutputL = (bentDry * 0.6f * (1.0f - chMix)) + (out1 * 0.5f * chMix);
            shiftedOutputR = (bentDry * 0.6f * (1.0f - chMix)) + (out2 * 0.5f * chMix);
        } else if (feedback) {
            shiftedOutputL = (input * 0.8f) + (feedbackOut * 0.8f);
            shiftedOutputR = shiftedOutputL;
        } else if (mode == 1) {
            if (fPadBends) {
                shiftedOutputL = (input * 0.5f) + (out1 * fBlend * 0.5f);
            } else {
                shiftedOutputL = (input * (1.0f - fBlend)) + (bentDry * fBlend);
            }
            shiftedOutputR = shiftedOutputL;
        } else if (pad) {
            padFilter = padFilter * (1.0f - pCut) + out1 * pCut + 1e-15f;
            float wetPad = padFilter * pBoost * pdBlend;
            shiftedOutputL = (input * 0.5f) + (wetPad * 0.5f);
            shiftedOutputR = shiftedOutputL;
        } else {
            float cBlend = wBlend;
            if (mode == 4) cBlend = cpBlend;
            else if (mode == 5) cBlend = syBlend;
            
            shiftedOutputL = (input * (1.0f - cBlend)) + (out1 * cBlend);
            shiftedOutputR = shiftedOutputL;
        }

        if (freezeRamp > 0.0f && (mode != 1 || !effectOn || !fPadBends)) {
            float ducking = 1.0f - (0.4f * freezeRamp);
            shiftedOutputL = (shiftedOutputL * ducking) + (freezeOut * 0.7f * fBlend);
            shiftedOutputR = (shiftedOutputR * ducking) + (freezeOut * 0.7f * fBlend);
        }

        float finalOutL = std::clamp(shiftedOutputL * currentOutGain * swellGain * currentVolGain, -1.0f, 1.0f);
        float finalOutR = std::clamp(shiftedOutputR * currentOutGain * swellGain * currentVolGain, -1.0f, 1.0f);
        
        channelDataL[i] = finalOutL;
        if (channelDataR) channelDataR[i] = finalOutR;
        
        outPeak = std::max({outPeak, std::abs(finalOutL), std::abs(finalOutR)});
    }
    
    oversampler->processSamplesDown (audioBlock);
    
    ui_audio_level.store(std::max(inPeak, (float)ui_audio_level.load(std::memory_order_relaxed) * 0.95f), std::memory_order_relaxed);
    ui_output_level.store(std::max(outPeak, (float)ui_output_level.load(std::memory_order_relaxed) * 0.95f), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* MultiFxProcessor::createEditor() { return new MultiFxEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MultiFxProcessor(); }

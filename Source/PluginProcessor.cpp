#include "PluginProcessor.h"
#include "PluginEditor.h"

MultiFxProcessor::MultiFxProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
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
    }

    for (int i = 0; i < HANN_LUT_SIZE; i++) hannLUT[i] = std::sin(juce::MathConstants<float>::pi * ((float)i / (float)(HANN_LUT_SIZE - 1)));
    updateLUT();
}

MultiFxProcessor::~MultiFxProcessor() {}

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
    stream.writeBool(isVolumeMode.load());
    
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
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    if (sizeInBytes > 0) {
        activeEffectMode.store(stream.readInt());
        for (int i = 0; i < 9; i++) effectMemory[i].store(stream.readFloat());
        
        inputGain.store(stream.readFloat());
        outputGain.store(stream.readFloat());
        lastPitchWheelValue.store(stream.readInt());
        
        isEffectOn.store(stream.readBool());
        isSwellActive.store(stream.readBool());
        isVolumeMode.store(stream.readBool());
        
        whammyWetBlend.store(stream.readFloat());
        whammyGlide.store(stream.readFloat());
        freezeWetBlend.store(stream.readFloat());
        capoWetBlend.store(stream.readFloat());
        synthWetBlend.store(stream.readFloat());
        padWetBlend.store(stream.readFloat());

        synthDrive.store(stream.readFloat());
        synthAttack.store(stream.readFloat());
        synthRelease.store(stream.readFloat());
        synthFilterCutoff.store(stream.readFloat());
        synthFilterEnvDepth.store(stream.readFloat());
        synthVolumeBoost.store(stream.readFloat());

        padAttack.store(stream.readFloat());
        padRelease.store(stream.readFloat());
        padFilterCutoff.store(stream.readFloat());
        padVolumeBoost.store(stream.readFloat());

        freezePadBends.store(stream.readBool());
        targetFreezeLength.store(stream.readInt());
        freezeFadeIn.store(stream.readFloat());
        freezeFadeOut.store(stream.readFloat());

        harmonizerStereo.store(stream.readBool());
        harmonyDryVol.store(stream.readFloat());
        harmonyWetVol.store(stream.readFloat());

        feedbackHarmonicIndex.store(stream.readInt());
        feedbackGateThreshold.store(stream.readFloat());
        feedbackAcousticDistance.store(stream.readFloat());
        feedbackBloomPoint.store(stream.readFloat());
        feedbackMudFilter.store(stream.readFloat());
        feedbackSwellSpeed.store(stream.readFloat());
        feedbackSwellCurve.store(stream.readFloat());
        feedbackLfoSpeed.store(stream.readFloat());
        feedbackLfoDepth.store(stream.readFloat());
        feedbackSaturationDrive.store(stream.readFloat());
        feedbackLowPassWarmth.store(stream.readFloat());
        feedbackMixLevel.store(stream.readFloat());
        feedbackMuteRelease.store(stream.readFloat());
        feedbackBypassDecay.store(stream.readFloat());

        chorusLfoSpeed.store(stream.readFloat());
        chorusLfoDepth.store(stream.readFloat());
        chorusMixLevel.store(stream.readFloat());
        chorusVoiceSeparation.store(stream.readFloat());

        swellSensitivity.store(stream.readFloat());
        swellAttack.store(stream.readFloat());
        swellRelease.store(stream.readFloat());

        targetWindowSize.store(stream.readInt());
        latencyMode.store(stream.readInt());

        lutNeedsUpdate.store(true, std::memory_order_release);
    }
}

void MultiFxProcessor::updateLUT()
{
    int mode = activeEffectMode.load(std::memory_order_relaxed);
    float harmRatio = (mode == 3) ? std::pow(2.0f, effectMemory[3].load(std::memory_order_relaxed) / 12.0f) : 1.0f;
    harmonyRatio.store(harmRatio, std::memory_order_relaxed);

    int writeIdx = 1 - activeLutIndex.load(std::memory_order_relaxed);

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
    
    activeLutIndex.store(writeIdx, std::memory_order_relaxed);
}

void MultiFxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = (float)sampleRate;
    std::fill(delayBuffer, delayBuffer + MAX_BUFFER_SIZE, 0.0f);
    std::fill(freezeBuffer, freezeBuffer + MAX_BUFFER_SIZE, 0.0f);
    std::fill(apf1Buffer, apf1Buffer + 1009, 0.0f);
    std::fill(apf2Buffer, apf2Buffer + 863, 0.0f);
    std::fill(fbDelayBuffer, fbDelayBuffer + 32768, 0.0f);
    writeIndex = 0; fbDelayWriteIdx = 0;
    freezeWriteIdx = 0; freezePlayCounter = 0; freezeStartIdx = 0;
    currentWindowSize = (float)targetWindowSize.load();
    tap1 = 0.0f; tap2 = currentWindowSize * 0.5f; ratio1 = 1.0f;
    tap1_2 = 0.0f; tap2_2 = currentWindowSize * 0.5f; ratio2 = 1.0f;
    tap1_dry = 0.0f; tap2_dry = currentWindowSize * 0.5f; ratioDry = 1.0f;
}

void MultiFxProcessor::releaseResources() {}

void MultiFxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    if (buffer.getNumChannels() == 0 || buffer.getNumSamples() == 0) return;

    juce::ScopedNoDenormals noDenormals;

    int mode = activeEffectMode.load(std::memory_order_relaxed);
    bool effectOn = isEffectOn.load(std::memory_order_relaxed);
    bool swellActive = isSwellActive.load(std::memory_order_relaxed) || (mode == 8 && effectOn);
    int pWheel = lastPitchWheelValue.load(std::memory_order_relaxed);
    
    bool updateNeeded = lutNeedsUpdate.exchange(false, std::memory_order_acquire);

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
                updateNeeded = true;
            } else if (ccNum == 11) {
                int m = juce::jmap(ccVal, 0, 127, 0, 16383);
                pWheel = m;
                lastPitchWheelValue.store(m, std::memory_order_relaxed);
            } else if (ccNum == 4 && ccVal >= 64) {
                mode = (mode == 0) ? 8 : (mode - 1);
                activeEffectMode.store(mode);
                effectOn = (mode != 1);
                isEffectOn.store(effectOn);
                updateNeeded = true;
            } else if (ccNum == 5 && ccVal >= 64) {
                mode = (mode + 1) % 9;
                activeEffectMode.store(mode);
                effectOn = (mode != 1);
                isEffectOn.store(effectOn);
                updateNeeded = true;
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
                updateNeeded = true;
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
                updateNeeded = true;
            }
        }
    }
    
    // FIX: Safely and exclusively build the LUT arrays in the audio thread when prompted
    if (updateNeeded) {
        updateLUT();
    }
    
    int lutReadIdx = activeLutIndex.load(std::memory_order_relaxed);
    
    if (isVolumeMode.load(std::memory_order_relaxed)) {
        volumePedalGain.store((float)pWheel / 16383.0f, std::memory_order_relaxed);
    }
    
    float inGain = inputGain.load(std::memory_order_relaxed);
    float outGain = outputGain.load(std::memory_order_relaxed);
    float wGlide = whammyGlide.load(std::memory_order_relaxed);
    float volGain = isVolumeMode.load(std::memory_order_relaxed) ? volumePedalGain.load(std::memory_order_relaxed) : 1.0f;
    
    float sens = swellSensitivity.load(std::memory_order_relaxed);
    float sAtt = swellAttack.load(std::memory_order_relaxed);
    float sRel = swellRelease.load(std::memory_order_relaxed);
    
    float sDrive = synthDrive.load(std::memory_order_relaxed);
    float sAtt2 = synthAttack.load(std::memory_order_relaxed);
    float sRel2 = synthRelease.load(std::memory_order_relaxed);
    float sCut = synthFilterCutoff.load(std::memory_order_relaxed);
    float sEnvD = synthFilterEnvDepth.load(std::memory_order_relaxed);
    float sBoost = synthVolumeBoost.load(std::memory_order_relaxed);
    
    float pAtt = padAttack.load(std::memory_order_relaxed);
    float pRel = padRelease.load(std::memory_order_relaxed);
    float pCut = padFilterCutoff.load(std::memory_order_relaxed);
    float pBoost = padVolumeBoost.load(std::memory_order_relaxed);
    
    bool fPadBends = freezePadBends.load(std::memory_order_relaxed);
    float fFadeIn = freezeFadeIn.load(std::memory_order_relaxed);
    float fFadeOut = freezeFadeOut.load(std::memory_order_relaxed);
    
    float harmRat = harmonyRatio.load(std::memory_order_relaxed);
    bool hStereo = harmonizerStereo.load(std::memory_order_relaxed);
    float hDryV = harmonyDryVol.load(std::memory_order_relaxed);
    float hWetV = harmonyWetVol.load(std::memory_order_relaxed);
    
    float fbGate = feedbackGateThreshold.load(std::memory_order_relaxed);
    float fbSwellSpd = feedbackSwellSpeed.load(std::memory_order_relaxed);
    float fbMuteRel = feedbackMuteRelease.load(std::memory_order_relaxed);
    float fbBypassDec = feedbackBypassDecay.load(std::memory_order_relaxed);
    float fbBloomPt = feedbackBloomPoint.load(std::memory_order_relaxed);
    float fbMudFilt = feedbackMudFilter.load(std::memory_order_relaxed);
    float fbSatDrive = feedbackSaturationDrive.load(std::memory_order_relaxed);
    float fbLpWarmth = feedbackLowPassWarmth.load(std::memory_order_relaxed);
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
    
    float wBlend = whammyWetBlend.load(std::memory_order_relaxed);
    float fBlend = freezeWetBlend.load(std::memory_order_relaxed);
    float cpBlend = capoWetBlend.load(std::memory_order_relaxed);
    float syBlend = synthWetBlend.load(std::memory_order_relaxed);
    float pdBlend = padWetBlend.load(std::memory_order_relaxed);

    int newTarget = targetWindowSize.load(std::memory_order_relaxed);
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

    auto* channelDataL = buffer.getWritePointer(0);
    auto* channelDataR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    int numSamples = buffer.getNumSamples();
    float inPeak = 0.0f, outPeak = 0.0f;

    auto processEngine = [&](float& t1, float& t2, float rate) {
        auto getHermiteSample = [&](float tapPos) {
            int iTap = (int)tapPos;
            float frac = tapPos - iTap;
            int idx0 = (writeIndex - iTap + 1 + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
            int idx1 = (writeIndex - iTap + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
            int idx2 = (writeIndex - iTap - 1 + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
            int idx3 = (writeIndex - iTap - 2 + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
            float y0 = delayBuffer[idx0];
            float y1 = delayBuffer[idx1];
            float y2 = delayBuffer[idx2];
            float y3 = delayBuffer[idx3];
            float c0 = y1;
            float c1 = 0.5f * (y2 - y0);
            float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            float c3 = -0.5f * y0 + 1.5f * y1 - 1.5f * y2 + 0.5f * y3;
            return ((c3 * frac + c2) * frac + c1) * frac + c0;
        };

        float s1 = getHermiteSample(t1 + 1.0f);
        float s2 = getHermiteSample(t2 + 1.0f);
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
        
        float raw_input;
        if (channelDataR) {
            raw_input = (channelDataL[i] + channelDataR[i]) * 0.5f * inGain;
        } else {
            raw_input = channelDataL[i] * inGain;
        }
        
        float input = raw_input - dc_state_in + 0.995f * dc_state_out;
        dc_state_in = raw_input;
        dc_state_out = input;
        
        inPeak = std::max(inPeak, std::abs(input));
        inputEnvelope = inputEnvelope * 0.99f + std::abs(input) * 0.01f;
        
        if (swellActive) {
            if (inputEnvelope > sens) swellGain = std::min(1.0f, swellGain + sAtt);
            else swellGain = std::max(0.0f, swellGain - sRel);
        } else {
            swellGain = 1.0f;
        }

        float writeVal = input;

        if (!currentFreezeTrigger) {
            freezeLength = targetFreezeLength.load(std::memory_order_relaxed);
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
            synthFilter = synthFilter + (sCut + (sEnvD * synthEnvelope)) * (writeVal - synthFilter);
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
            apf1Buffer[apf1Idx] = rawFreeze + 0.6f * d1;
            apf1Idx = (apf1Idx + 1) % 1009;
            
            float d2 = apf2Buffer[apf2Idx];
            float a2 = -0.6f * a1 + d2;
            apf2Buffer[apf2Idx] = a1 + 0.6f * d2;
            apf2Idx = (apf2Idx + 1) % 863;
            
            freezeOut = a2 * freezeRamp;
            
            freezePlayCounter++;
            if (freezePlayCounter >= freezeLength) freezePlayCounter = 0;
        }

        float valToWrite = (currentFreezeTrigger && freezeRamp > 0.0f && fPadBends) ? freezeOut : writeVal;
        
        delayBuffer[writeIndex] = std::clamp(valToWrite, -1.0f, 1.0f);

        float currentTargetRatio1 = pitchShiftLUT[lutReadIdx][pWheel];
        float currentTargetRatio2 = currentTargetRatio1 * harmRat;

        if (chorus) {
            chorusLfoPhase += chSpeedInc;
            if (chorusLfoPhase >= juce::MathConstants<float>::twoPi) chorusLfoPhase -= juce::MathConstants<float>::twoPi;
            float lfo1 = std::sin(chorusLfoPhase);
            float phase2 = chorusLfoPhase + chPhaseSep;
            float lfo2 = std::sin(phase2);
            
            currentTargetRatio1 = pitchShiftLUT[lutReadIdx][pWheel] * chRatio * std::exp2(chDepth * lfo1);
            currentTargetRatio2 = pitchShiftLUT[lutReadIdx][pWheel] * chRatio * std::exp2(chDepth * lfo2);
        } else if (feedback) {
            feedbackLfoPhase += fbSpeedInc;
            if (feedbackLfoPhase >= juce::MathConstants<float>::twoPi) feedbackLfoPhase -= juce::MathConstants<float>::twoPi;
            
            float driftMultiplier = std::exp2(fbDepthCents * std::sin(feedbackLfoPhase));
            currentTargetRatio1 = 1.0f * driftMultiplier;
            currentTargetRatio2 = pitchShiftLUT[lutReadIdx][8192] * driftMultiplier;
        }

        ratio1 += (currentTargetRatio1 - ratio1) * wGlide;
        ratio2 += (currentTargetRatio2 - ratio2) * wGlide;
        
        float rate1 = 1.0f - ratio1;
        float rate2 = 1.0f - ratio2;

        float out1 = processEngine(tap1, tap2, rate1);
        float out2 = 0.0f;
        if (feedback || harm || chorus) {
            out2 = processEngine(tap1_2, tap2_2, rate2);
        }
        
        float currentTargetRatioDry = pitchShiftLUT[lutReadIdx][pWheel];
        ratioDry += (currentTargetRatioDry - ratioDry) * wGlide;
        float rateDry = 1.0f - ratioDry;
        float bentDry = processEngine(tap1_dry, tap2_dry, rateDry);
        
        writeIndex = (writeIndex + 1) % MAX_BUFFER_SIZE;

        float feedbackOut = 0.0f;
        if (feedback || feedbackRamp > 0.0f) {
            if (feedback) {
                if (inputEnvelope > fbGate) feedbackRamp = std::min(1.0f, feedbackRamp + fbSwellSpd);
                else feedbackRamp = std::max(0.0f, feedbackRamp - fbMuteRel);
            } else {
                feedbackRamp = std::max(0.0f, feedbackRamp - fbBypassDec);
            }
            
            float bloom = std::max(0.0f, std::min((feedbackRamp - fbBloomPt) * 2.0f, 1.0f));
            float bloomed = (out1 * (1.0f - bloom)) + (out2 * bloom);
            fbHpfState += fbMudFilt * (bloomed - fbHpfState);
            float driven = (bloomed - fbHpfState) * fbSatDrive;
            float scream = std::clamp(driven, -1.0f, 1.0f);
            feedbackFilter = feedbackFilter * (1.0f - fbLpWarmth) + scream * fbLpWarmth;
            float rawFb = feedbackFilter * std::pow(feedbackRamp, fbSwCurve) * fbMixLvl;
            
            int offset = (int)(currentSampleRate * (fbAcDist / 1000.0f));
            if (offset > 32767) offset = 32767;
            int rIdx = (fbDelayWriteIdx - offset + 32768) % 32768;
            fbDelayBuffer[fbDelayWriteIdx] = rawFb;
            fbDelayWriteIdx = (fbDelayWriteIdx + 1) % 32768;
            feedbackOut = fbDelayBuffer[rIdx];
        }
        
        float shiftedOutputL = out1;
        float shiftedOutputR = out1;

        float currentWetBlend = 1.0f;
        if (mode == 0 || mode == 8) currentWetBlend = wBlend;
        else if (mode == 1) currentWetBlend = fBlend;
        else if (mode == 4) currentWetBlend = cpBlend;
        else if (mode == 5) currentWetBlend = syBlend;
        else if (mode == 6) currentWetBlend = pdBlend;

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
                shiftedOutputL = (input * 0.5f) + (out1 * currentWetBlend * 0.5f);
            } else {
                shiftedOutputL = (input * (1.0f - currentWetBlend)) + (bentDry * currentWetBlend);
            }
            shiftedOutputR = shiftedOutputL;
        } else if (pad) {
            padFilter = padFilter * (1.0f - pCut) + out1 * pCut;
            float wetPad = padFilter * pBoost * currentWetBlend;
            shiftedOutputL = (input * 0.5f) + (wetPad * 0.5f);
            shiftedOutputR = shiftedOutputL;
        } else {
            shiftedOutputL = (input * (1.0f - currentWetBlend)) + (out1 * currentWetBlend);
            shiftedOutputR = shiftedOutputL;
        }

        if (freezeRamp > 0.0f && (mode != 1 || !effectOn || !fPadBends)) {
            shiftedOutputL = (shiftedOutputL * 0.6f) + (freezeOut * 0.7f * fBlend);
            shiftedOutputR = (shiftedOutputR * 0.6f) + (freezeOut * 0.7f * fBlend);
        }

        float finalOutL = std::clamp(shiftedOutputL * outGain * swellGain * volGain, -1.0f, 1.0f);
        float finalOutR = std::clamp(shiftedOutputR * outGain * swellGain * volGain, -1.0f, 1.0f);
        
        channelDataL[i] = finalOutL;
        if (channelDataR) channelDataR[i] = finalOutR;
        
        outPeak = std::max({outPeak, std::abs(finalOutL), std::abs(finalOutR)});
    }
    
    ui_audio_level.store(std::max(inPeak, (float)ui_audio_level.load(std::memory_order_relaxed) * 0.95f), std::memory_order_relaxed);
    ui_output_level.store(std::max(outPeak, (float)ui_output_level.load(std::memory_order_relaxed) * 0.95f), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* MultiFxProcessor::createEditor() { return new MultiFxEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MultiFxProcessor(); }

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
            totalShift = intervals[feedbackHarmonicIndex.load(std::memory_order_relaxed) % 5];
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
    int lutReadIdx = activeLutIndex.load(std::memory_order_relaxed);
    
    float inGain = inputGain.load(std::memory_order_relaxed);
    float outGain = outputGain.load(std::memory_order_relaxed);
    float wGlide = whammyGlide.load(std::memory_order_relaxed);
    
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

    for (const auto midiMessage : midiMessages) {
        auto msg = midiMessage.getMessage();
        if (msg.isPitchWheel()) {
            pWheel = msg.getPitchWheelValue();
            lastPitchWheelValue.store(pWheel, std::memory_order_relaxed);
        }
    }
    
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
        
        t1 = std::fmod(t1 + rate + currentWindowSize, currentWindowSize);
        t2 = std::fmod(t2 + rate + currentWindowSize, currentWindowSize);
        
        return (s1 * hannLUT[idx1]) + (s2 * hannLUT[idx2]);
    };

    for (int i = 0; i < numSamples; ++i) {
        
        float inputR = channelDataR ? channelDataR[i] : 0.0f;
        float raw_input = (channelDataL[i] + inputR) * 0.5f * inGain;
        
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

        float finalOutL = std::clamp(shiftedOutputL * outGain * swellGain, -1.0f, 1.0f);
        float finalOutR = std::clamp(shiftedOutputR * outGain * swellGain, -1.0f, 1.0f);
        
        channelDataL[i] = finalOutL;
        if (channelDataR) channelDataR[i] = finalOutR;
        
        outPeak = std::max({outPeak, std::abs(finalOutL), std::abs(finalOutR)});
    }
    
    ui_audio_level.store(std::max(inPeak, (float)ui_audio_level.load(std::memory_order_relaxed) * 0.95f), std::memory_order_relaxed);
    ui_output_level.store(std::max(outPeak, (float)ui_output_level.load(std::memory_order_relaxed) * 0.95f), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* MultiFxProcessor::createEditor() { return new MultiFxEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MultiFxProcessor(); }

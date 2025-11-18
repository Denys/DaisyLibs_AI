/**
 * @file VibReverb.h
 * @brief Algorithmic reverb effect
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Simple delay line for reverb
 */
template<size_t MaxSize>
class DelayLine {
public:
    DelayLine() : writeIdx_(0), size_(MaxSize) {}

    void Init() {
        Clear();
        size_ = MaxSize;
    }

    void Clear() {
        for (size_t i = 0; i < MaxSize; i++) {
            buffer_[i] = 0.0f;
        }
    }

    void SetDelay(size_t samples) {
        size_ = (samples < MaxSize) ? samples : MaxSize;
    }

    float Read() const {
        size_t readIdx = (writeIdx_ - size_ + MaxSize) % MaxSize;
        return buffer_[readIdx];
    }

    float ReadInterp(float samples) const {
        float readIdxF = (float)writeIdx_ - samples;
        while (readIdxF < 0) readIdxF += MaxSize;

        size_t idx0 = (size_t)readIdxF % MaxSize;
        size_t idx1 = (idx0 + 1) % MaxSize;
        float frac = readIdxF - floorf(readIdxF);

        return buffer_[idx0] * (1.0f - frac) + buffer_[idx1] * frac;
    }

    void Write(float sample) {
        buffer_[writeIdx_] = sample;
        writeIdx_ = (writeIdx_ + 1) % MaxSize;
    }

private:
    float buffer_[MaxSize];
    size_t writeIdx_;
    size_t size_;
};

/**
 * @brief Algorithmic stereo reverb
 *
 * VibeCoding examples:
 * - "A lush hall reverb with long decay"
 * - "Tight room reverb for drums"
 * - "Shimmering reverb with modulation"
 */
class VibReverb : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibReverb, ComponentCategory::Effect)

    VibReverb() : lpFreq_(0.0f) {
        SetName("VibReverb");
        SetDescription("Algorithmic stereo reverb");
        category_ = ComponentCategory::Effect;

        AddInput("in_l", SignalType::Audio);
        AddInput("in_r", SignalType::Audio);
        AddOutput("out_l", SignalType::Audio);
        AddOutput("out_r", SignalType::Audio);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        mix_.Init("Mix", 0.0f, 1.0f, 0.3f);
        decay_.Init("Decay", 0.1f, 0.99f, 0.7f);
        damping_.Init("Damping", 0.0f, 1.0f, 0.5f);
        size_.Init("Size", 0.1f, 2.0f, 1.0f);

        // Initialize delay lines
        for (int i = 0; i < 4; i++) {
            combL_[i].Init();
            combR_[i].Init();
        }
        for (int i = 0; i < 2; i++) {
            apL_[i].Init();
            apR_[i].Init();
        }

        // Set delay times (in samples at 48kHz)
        combTimesL_[0] = 1116; combTimesL_[1] = 1188;
        combTimesL_[2] = 1277; combTimesL_[3] = 1356;
        combTimesR_[0] = 1139; combTimesR_[1] = 1211;
        combTimesR_[2] = 1300; combTimesR_[3] = 1379;

        apTimes_[0] = 225; apTimes_[1] = 556;

        lpFreq_ = 0.0f;
    }

    void Process(float** in, float** out, size_t size) override {
        float mixVal = mix_.Get();
        float decayVal = decay_.Get();
        float dampVal = damping_.Get();
        float sizeVal = size_.Get();

        for (size_t i = 0; i < size; i++) {
            float inL = in[0][i];
            float inR = in[1][i];

            float input = (inL + inR) * 0.5f;

            // Parallel comb filters
            float combOutL = 0.0f;
            float combOutR = 0.0f;

            for (int c = 0; c < 4; c++) {
                // Left channel combs
                float delayedL = combL_[c].ReadInterp(combTimesL_[c] * sizeVal);
                float filteredL = lpFreq_ + (delayedL - lpFreq_) * (1.0f - dampVal);
                lpFreq_ = filteredL;
                combL_[c].Write(input + filteredL * decayVal);
                combOutL += delayedL;

                // Right channel combs
                float delayedR = combR_[c].ReadInterp(combTimesR_[c] * sizeVal);
                float filteredR = lpFreq_ + (delayedR - lpFreq_) * (1.0f - dampVal);
                combR_[c].Write(input + filteredR * decayVal);
                combOutR += delayedR;
            }

            combOutL *= 0.25f;
            combOutR *= 0.25f;

            // Series allpass filters
            for (int a = 0; a < 2; a++) {
                float delayedL = apL_[a].ReadInterp(apTimes_[a] * sizeVal);
                float newL = combOutL + delayedL * 0.5f;
                apL_[a].Write(newL);
                combOutL = delayedL - newL * 0.5f;

                float delayedR = apR_[a].ReadInterp(apTimes_[a] * sizeVal);
                float newR = combOutR + delayedR * 0.5f;
                apR_[a].Write(newR);
                combOutR = delayedR - newR * 0.5f;
            }

            // Mix dry/wet
            out[0][i] = inL * (1.0f - mixVal) + combOutL * mixVal;
            out[1][i] = inR * (1.0f - mixVal) + combOutR * mixVal;
        }
    }

    // Parameter setters
    void SetMix(float mix) { mix_.SetValue(mix); }
    void SetDecay(float decay) { decay_.SetValue(decay); }
    void SetDamping(float damp) { damping_.SetValue(damp); }
    void SetSize(float size) { size_.SetValue(size); }

    // Parameter access
    Parameter* GetMixParam() { return &mix_; }
    Parameter* GetDecayParam() { return &decay_; }
    Parameter* GetDampingParam() { return &damping_; }
    Parameter* GetSizeParam() { return &size_; }

    void Reset() override {
        for (int i = 0; i < 4; i++) {
            combL_[i].Clear();
            combR_[i].Clear();
        }
        for (int i = 0; i < 2; i++) {
            apL_[i].Clear();
            apR_[i].Clear();
        }
        lpFreq_ = 0.0f;
    }

private:
    Parameter mix_;
    Parameter decay_;
    Parameter damping_;
    Parameter size_;

    DelayLine<4096> combL_[4];
    DelayLine<4096> combR_[4];
    DelayLine<1024> apL_[2];
    DelayLine<1024> apR_[2];

    size_t combTimesL_[4];
    size_t combTimesR_[4];
    size_t apTimes_[2];

    float lpFreq_;
};

} // namespace DaisyVibe

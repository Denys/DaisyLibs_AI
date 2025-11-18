/**
 * @file VibLadder.h
 * @brief Moog-style ladder filter
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Moog-style 4-pole ladder filter
 *
 * VibeCoding examples:
 * - "Classic Moog filter with high resonance"
 * - "Self-oscillating ladder filter"
 * - "Warm analog lowpass filter"
 */
class VibLadder : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibLadder, ComponentCategory::Filter)

    VibLadder() {
        SetName("VibLadder");
        SetDescription("Moog-style 4-pole ladder filter");
        category_ = ComponentCategory::Filter;

        AddInput("in", SignalType::Audio);
        AddInput("cutoff_cv", SignalType::Control);
        AddOutput("out", SignalType::Audio);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        cutoff_.Init("Cutoff", 20.0f, 20000.0f, 1000.0f, ParamScale::Exponential);
        resonance_.Init("Resonance", 0.0f, 1.0f, 0.0f);
        drive_.Init("Drive", 1.0f, 4.0f, 1.0f);

        cutoff_.SetSmoothing(0.001f);

        Reset();
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            out[0][i] = ProcessSample(in[0][i]);
        }
    }

    float ProcessSample(float in) {
        float freq = cutoff_.GetSmoothed();
        float res = resonance_.Get();
        float drv = drive_.Get();

        // Frequency to coefficient (with thermal compensation)
        float f = 2.0f * freq / sampleRate_;
        f = f * (1.8f - 0.8f * f); // Attempt to linearize

        // Resonance scaling (k = 4 for self-oscillation)
        float k = res * 4.0f;

        // Apply drive and feedback
        float input = tanhf(in * drv - k * stage_[3]);

        // Four cascaded one-pole filters
        for (int i = 0; i < 4; i++) {
            float prev = (i == 0) ? input : stage_[i - 1];
            stage_[i] += f * (tanhf(prev) - tanhf(stage_[i]));
        }

        return stage_[3];
    }

    // Parameter setters
    void SetCutoff(float freq) { cutoff_.SetValue(freq); }
    void SetResonance(float res) { resonance_.SetValue(res); }
    void SetDrive(float drv) { drive_.SetValue(drv); }

    // Parameter access
    Parameter* GetCutoffParam() { return &cutoff_; }
    Parameter* GetResonanceParam() { return &resonance_; }
    Parameter* GetDriveParam() { return &drive_; }

    // Get intermediate outputs for different slopes
    float Get6dB() const { return stage_[0]; }
    float Get12dB() const { return stage_[1]; }
    float Get18dB() const { return stage_[2]; }
    float Get24dB() const { return stage_[3]; }

    void Reset() override {
        for (int i = 0; i < 4; i++) {
            stage_[i] = 0.0f;
        }
    }

private:
    Parameter cutoff_;
    Parameter resonance_;
    Parameter drive_;

    float stage_[4];
};

} // namespace DaisyVibe

/**
 * @file VibCrossfade.h
 * @brief Crossfade utility for mixing signals
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include "../../core/SignalFlow.h"

namespace DaisyVibe {

/**
 * @brief Crossfade between two signals
 */
class VibCrossfade : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibCrossfade, ComponentCategory::Utility)

    VibCrossfade()
        : equalPower_(true) {
        SetName("VibCrossfade");
        SetDescription("Crossfade between two signals");
        category_ = ComponentCategory::Utility;

        AddInput("in_a", SignalType::Audio);
        AddInput("in_b", SignalType::Audio);
        AddInput("mix_cv", SignalType::Control);
        AddOutput("out", SignalType::Audio);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);
        mix_.Init("Mix", 0.0f, 1.0f, 0.5f);
        mix_.SetSmoothing(0.01f);
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            float a = in[0][i];
            float b = in[1][i];
            float m = mix_.GetSmoothed();

            if (equalPower_) {
                out[0][i] = SignalFlow::CrossfadeEqualPower(a, b, m);
            } else {
                out[0][i] = SignalFlow::Mix(a, b, m);
            }
        }
    }

    void SetMix(float mix) { mix_.SetValue(mix); }
    void SetEqualPower(bool ep) { equalPower_ = ep; }

    Parameter* GetMixParam() { return &mix_; }

private:
    Parameter mix_;
    bool equalPower_;
};

} // namespace DaisyVibe

/**
 * @file VibSampleHold.h
 * @brief Sample and Hold utility
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"

namespace DaisyVibe {

/**
 * @brief Sample and Hold
 */
class VibSampleHold : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibSampleHold, ComponentCategory::Utility)

    VibSampleHold()
        : heldValue_(0.0f)
        , lastTrigger_(false) {
        SetName("VibSampleHold");
        SetDescription("Sample and Hold");
        category_ = ComponentCategory::Utility;

        AddInput("in", SignalType::Audio);
        AddInput("trigger", SignalType::Gate);
        AddOutput("out", SignalType::Control);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);
        Reset();
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            bool trigger = in[1][i] > 0.5f;
            if (trigger && !lastTrigger_) {
                heldValue_ = in[0][i];
            }
            lastTrigger_ = trigger;
            out[0][i] = heldValue_;
        }
    }

    float GetValue() const { return heldValue_; }

    void Reset() override {
        heldValue_ = 0.0f;
        lastTrigger_ = false;
    }

private:
    float heldValue_;
    bool lastTrigger_;
};

} // namespace DaisyVibe

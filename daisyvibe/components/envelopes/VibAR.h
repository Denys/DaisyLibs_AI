/**
 * @file VibAR.h
 * @brief Attack-Release envelope for simple control
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Simple Attack-Release envelope
 *
 * VibeCoding examples:
 * - "Fast AR envelope for percussion"
 * - "Slow attack AR for pads"
 */
class VibAR : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibAR, ComponentCategory::Envelope)

    VibAR()
        : output_(0.0f)
        , stage_(0)
        , gateState_(false) {
        SetName("VibAR");
        SetDescription("Attack-Release envelope");
        category_ = ComponentCategory::Envelope;

        AddInput("gate", SignalType::Gate);
        AddOutput("out", SignalType::Control);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        attack_.Init("Attack", 0.001f, 10.0f, 0.01f, ParamScale::Exponential);
        release_.Init("Release", 0.001f, 10.0f, 0.1f, ParamScale::Exponential);

        Reset();
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            bool gate = in[0][i] > 0.5f;
            if (gate != gateState_) {
                stage_ = gate ? 1 : 2;
            }
            gateState_ = gate;
            out[0][i] = ProcessSample();
        }
    }

    float ProcessSample() {
        float rate;

        if (stage_ == 1) { // Attack
            rate = 1.0f / (attack_.Get() * sampleRate_);
            output_ += rate;
            if (output_ >= 1.0f) {
                output_ = 1.0f;
                stage_ = 0;
            }
        } else if (stage_ == 2) { // Release
            rate = 1.0f / (release_.Get() * sampleRate_);
            output_ -= rate;
            if (output_ <= 0.0f) {
                output_ = 0.0f;
                stage_ = 0;
            }
        }

        return output_;
    }

    void Trigger() {
        stage_ = 1;
    }

    void SetAttack(float time) { attack_.SetValue(time); }
    void SetRelease(float time) { release_.SetValue(time); }

    Parameter* GetAttackParam() { return &attack_; }
    Parameter* GetReleaseParam() { return &release_; }

    float GetOutput() const { return output_; }
    bool IsActive() const { return output_ > 0.0001f; }

    void Reset() override {
        output_ = 0.0f;
        stage_ = 0;
        gateState_ = false;
    }

private:
    Parameter attack_;
    Parameter release_;
    float output_;
    int stage_;
    bool gateState_;
};

} // namespace DaisyVibe

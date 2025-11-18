/**
 * @file VibLFO.h
 * @brief Low Frequency Oscillator for modulation
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief LFO waveform shapes
 */
enum class LFOShape {
    Sine,
    Triangle,
    Saw,
    Ramp,
    Square,
    SampleHold,
    Smooth
};

/**
 * @brief Low Frequency Oscillator for modulation
 *
 * VibeCoding examples:
 * - "Slow sine LFO for vibrato"
 * - "Random sample-and-hold modulation"
 * - "Triangle LFO synced to tempo"
 */
class VibLFO : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibLFO, ComponentCategory::Modulation)

    VibLFO()
        : phase_(0.0f)
        , shValue_(0.0f)
        , smoothValue_(0.0f)
        , shape_(LFOShape::Sine)
        , bipolar_(true) {
        SetName("VibLFO");
        SetDescription("Low Frequency Oscillator for modulation");
        category_ = ComponentCategory::Modulation;

        AddInput("sync", SignalType::Gate);
        AddOutput("out", SignalType::Control);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        rate_.Init("Rate", 0.01f, 100.0f, 1.0f, ParamScale::Exponential);
        depth_.Init("Depth", 0.0f, 1.0f, 1.0f);
        offset_.Init("Offset", -1.0f, 1.0f, 0.0f);

        Reset();
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            // Check sync input
            if (in[0][i] > 0.5f) {
                Sync();
            }
            out[0][i] = ProcessSample();
        }
    }

    float ProcessSample() {
        float phaseInc = rate_.Get() / sampleRate_;
        float sample = 0.0f;

        switch (shape_) {
            case LFOShape::Sine:
                sample = sinf(phase_ * 6.28318530718f);
                break;

            case LFOShape::Triangle:
                sample = 2.0f * fabsf(2.0f * phase_ - 1.0f) - 1.0f;
                break;

            case LFOShape::Saw:
                sample = 2.0f * phase_ - 1.0f;
                break;

            case LFOShape::Ramp:
                sample = 1.0f - 2.0f * phase_;
                break;

            case LFOShape::Square:
                sample = (phase_ < 0.5f) ? 1.0f : -1.0f;
                break;

            case LFOShape::SampleHold:
                if (phase_ < phaseInc) {
                    shValue_ = (float)rand() / RAND_MAX * 2.0f - 1.0f;
                }
                sample = shValue_;
                break;

            case LFOShape::Smooth:
                if (phase_ < phaseInc) {
                    float newTarget = (float)rand() / RAND_MAX * 2.0f - 1.0f;
                    shValue_ = newTarget;
                }
                smoothValue_ += (shValue_ - smoothValue_) * 0.01f;
                sample = smoothValue_;
                break;
        }

        // Advance phase
        phase_ += phaseInc;
        if (phase_ >= 1.0f) phase_ -= 1.0f;

        // Apply depth and offset
        float output = sample * depth_.Get() + offset_.Get();

        // Convert to unipolar if needed
        if (!bipolar_) {
            output = (output + 1.0f) * 0.5f;
        }

        return output;
    }

    // Parameter setters
    void SetRate(float hz) { rate_.SetValue(hz); }
    void SetDepth(float depth) { depth_.SetValue(depth); }
    void SetOffset(float offset) { offset_.SetValue(offset); }
    void SetShape(LFOShape shape) { shape_ = shape; }
    void SetBipolar(bool bipolar) { bipolar_ = bipolar; }

    // Parameter access
    Parameter* GetRateParam() { return &rate_; }
    Parameter* GetDepthParam() { return &depth_; }
    Parameter* GetOffsetParam() { return &offset_; }

    float GetOutput() const { return ProcessSampleConst(); }
    float GetPhase() const { return phase_; }

    void Sync() { phase_ = 0.0f; }

    void Reset() override {
        phase_ = 0.0f;
        shValue_ = 0.0f;
        smoothValue_ = 0.0f;
    }

private:
    float ProcessSampleConst() const {
        float sample = 0.0f;
        switch (shape_) {
            case LFOShape::Sine:
                sample = sinf(phase_ * 6.28318530718f);
                break;
            case LFOShape::Triangle:
                sample = 2.0f * fabsf(2.0f * phase_ - 1.0f) - 1.0f;
                break;
            default:
                sample = sinf(phase_ * 6.28318530718f);
                break;
        }
        return sample * depth_.Get() + offset_.Get();
    }

    Parameter rate_;
    Parameter depth_;
    Parameter offset_;

    float phase_;
    float shValue_;
    float smoothValue_;
    LFOShape shape_;
    bool bipolar_;
};

} // namespace DaisyVibe

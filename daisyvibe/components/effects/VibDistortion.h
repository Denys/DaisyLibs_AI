/**
 * @file VibDistortion.h
 * @brief Multi-mode distortion/overdrive effect
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Distortion algorithm types
 */
enum class DistortionType {
    SoftClip,
    HardClip,
    Foldback,
    BitCrush,
    Tube,
    Fuzz
};

/**
 * @brief Multi-mode distortion effect
 *
 * VibeCoding examples:
 * - "Warm tube overdrive"
 * - "Aggressive fuzz distortion"
 * - "Subtle tape saturation"
 */
class VibDistortion : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibDistortion, ComponentCategory::Effect)

    VibDistortion()
        : type_(DistortionType::SoftClip) {
        SetName("VibDistortion");
        SetDescription("Multi-mode distortion effect");
        category_ = ComponentCategory::Effect;

        AddInput("in", SignalType::Audio);
        AddOutput("out", SignalType::Audio);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        drive_.Init("Drive", 1.0f, 100.0f, 10.0f, ParamScale::Exponential);
        tone_.Init("Tone", 0.0f, 1.0f, 0.5f);
        mix_.Init("Mix", 0.0f, 1.0f, 1.0f);
        output_.Init("Output", 0.0f, 1.0f, 0.5f);

        lpState_ = 0.0f;
        hpState_ = 0.0f;
    }

    void Process(float** in, float** out, size_t size) override {
        float driveVal = drive_.Get();
        float toneVal = tone_.Get();
        float mixVal = mix_.Get();
        float outVal = output_.Get();

        // Tone filter coefficients
        float lpCoeff = toneVal;
        float hpCoeff = 1.0f - toneVal;

        for (size_t i = 0; i < size; i++) {
            float dry = in[0][i];
            float wet = dry * driveVal;

            // Apply distortion
            wet = ApplyDistortion(wet);

            // Tone control (lowpass/highpass mix)
            lpState_ += lpCoeff * (wet - lpState_);
            hpState_ += hpCoeff * (wet - hpState_);
            wet = lpState_ * lpCoeff + (wet - hpState_) * hpCoeff;

            // Mix and output level
            out[0][i] = (dry * (1.0f - mixVal) + wet * mixVal) * outVal;
        }
    }

    float ApplyDistortion(float x) {
        switch (type_) {
            case DistortionType::SoftClip:
                return tanhf(x);

            case DistortionType::HardClip:
                return (x > 1.0f) ? 1.0f : ((x < -1.0f) ? -1.0f : x);

            case DistortionType::Foldback: {
                while (x > 1.0f || x < -1.0f) {
                    if (x > 1.0f) x = 2.0f - x;
                    if (x < -1.0f) x = -2.0f - x;
                }
                return x;
            }

            case DistortionType::BitCrush: {
                float bits = 8.0f;
                float steps = powf(2.0f, bits);
                return roundf(x * steps) / steps;
            }

            case DistortionType::Tube: {
                // Asymmetric tube-like saturation
                if (x >= 0.0f) {
                    return 1.0f - expf(-x);
                } else {
                    return -1.0f + expf(x);
                }
            }

            case DistortionType::Fuzz: {
                // Heavy saturation with odd harmonics
                float sign = (x >= 0.0f) ? 1.0f : -1.0f;
                return sign * (1.0f - expf(-fabsf(x) * 3.0f));
            }

            default:
                return tanhf(x);
        }
    }

    // Parameter setters
    void SetDrive(float drive) { drive_.SetValue(drive); }
    void SetTone(float tone) { tone_.SetValue(tone); }
    void SetMix(float mix) { mix_.SetValue(mix); }
    void SetOutput(float out) { output_.SetValue(out); }
    void SetType(DistortionType type) { type_ = type; }

    // Parameter access
    Parameter* GetDriveParam() { return &drive_; }
    Parameter* GetToneParam() { return &tone_; }
    Parameter* GetMixParam() { return &mix_; }
    Parameter* GetOutputParam() { return &output_; }

    void Reset() override {
        lpState_ = 0.0f;
        hpState_ = 0.0f;
    }

private:
    Parameter drive_;
    Parameter tone_;
    Parameter mix_;
    Parameter output_;

    DistortionType type_;
    float lpState_;
    float hpState_;
};

} // namespace DaisyVibe

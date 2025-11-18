/**
 * @file VibKick.h
 * @brief Analog-style kick drum synthesizer
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Analog-style kick drum synthesizer
 *
 * VibeCoding examples:
 * - "A deep 808 kick with long decay"
 * - "Punchy acoustic-style kick"
 * - "Short techno kick with click"
 */
class VibKick : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibKick, ComponentCategory::Drum)

    VibKick()
        : phase_(0.0f)
        , pitchEnv_(0.0f)
        , ampEnv_(0.0f)
        , clickEnv_(0.0f)
        , noiseVal_(0.0f) {
        SetName("VibKick");
        SetDescription("Analog-style kick drum synthesizer");
        category_ = ComponentCategory::Drum;

        AddInput("trigger", SignalType::Gate);
        AddOutput("out", SignalType::Audio);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        frequency_.Init("Frequency", 30.0f, 200.0f, 50.0f, ParamScale::Exponential);
        pitchDecay_.Init("PitchDecay", 0.01f, 0.5f, 0.1f);
        pitchAmount_.Init("PitchAmount", 0.0f, 10.0f, 4.0f);
        decay_.Init("Decay", 0.05f, 2.0f, 0.5f);
        click_.Init("Click", 0.0f, 1.0f, 0.3f);
        drive_.Init("Drive", 1.0f, 5.0f, 1.0f);

        Reset();
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            // Check trigger
            if (in[0][i] > 0.5f && !triggered_) {
                Trigger();
                triggered_ = true;
            } else if (in[0][i] < 0.5f) {
                triggered_ = false;
            }

            out[0][i] = ProcessSample();
        }
    }

    float ProcessSample() {
        // Pitch envelope (exponential decay)
        float pitchDecayCoeff = expf(-1.0f / (pitchDecay_.Get() * sampleRate_));
        pitchEnv_ *= pitchDecayCoeff;

        // Amplitude envelope
        float ampDecayCoeff = expf(-1.0f / (decay_.Get() * sampleRate_));
        ampEnv_ *= ampDecayCoeff;

        // Click envelope (very fast)
        clickEnv_ *= 0.95f;

        // Calculate frequency with pitch envelope
        float freq = frequency_.Get() * (1.0f + pitchEnv_ * pitchAmount_.Get());

        // Oscillator
        float phaseInc = freq / sampleRate_;
        phase_ += phaseInc;
        if (phase_ >= 1.0f) phase_ -= 1.0f;

        // Sine wave body
        float body = sinf(phase_ * 6.28318530718f);

        // Click transient (noise burst)
        noiseVal_ = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        float clickSound = noiseVal_ * clickEnv_ * click_.Get();

        // Combine and shape
        float output = body * ampEnv_ + clickSound;

        // Apply drive (soft saturation)
        float driveVal = drive_.Get();
        output = tanhf(output * driveVal);

        return output;
    }

    void Trigger() {
        pitchEnv_ = 1.0f;
        ampEnv_ = 1.0f;
        clickEnv_ = 1.0f;
        phase_ = 0.0f;
    }

    // Parameter setters
    void SetFrequency(float freq) { frequency_.SetValue(freq); }
    void SetPitchDecay(float decay) { pitchDecay_.SetValue(decay); }
    void SetPitchAmount(float amount) { pitchAmount_.SetValue(amount); }
    void SetDecay(float decay) { decay_.SetValue(decay); }
    void SetClick(float click) { click_.SetValue(click); }
    void SetDrive(float drive) { drive_.SetValue(drive); }

    // Preset configurations
    void Set808() {
        SetFrequency(45.0f);
        SetPitchDecay(0.15f);
        SetPitchAmount(5.0f);
        SetDecay(1.0f);
        SetClick(0.2f);
        SetDrive(1.5f);
    }

    void Set909() {
        SetFrequency(60.0f);
        SetPitchDecay(0.08f);
        SetPitchAmount(3.0f);
        SetDecay(0.4f);
        SetClick(0.5f);
        SetDrive(2.0f);
    }

    void SetAcoustic() {
        SetFrequency(80.0f);
        SetPitchDecay(0.05f);
        SetPitchAmount(2.0f);
        SetDecay(0.3f);
        SetClick(0.7f);
        SetDrive(1.2f);
    }

    // Parameter access
    Parameter* GetFrequencyParam() { return &frequency_; }
    Parameter* GetDecayParam() { return &decay_; }
    Parameter* GetClickParam() { return &click_; }

    void Reset() override {
        phase_ = 0.0f;
        pitchEnv_ = 0.0f;
        ampEnv_ = 0.0f;
        clickEnv_ = 0.0f;
        triggered_ = false;
    }

private:
    Parameter frequency_;
    Parameter pitchDecay_;
    Parameter pitchAmount_;
    Parameter decay_;
    Parameter click_;
    Parameter drive_;

    float phase_;
    float pitchEnv_;
    float ampEnv_;
    float clickEnv_;
    float noiseVal_;
    bool triggered_;
};

} // namespace DaisyVibe

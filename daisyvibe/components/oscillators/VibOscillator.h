/**
 * @file VibOscillator.h
 * @brief Multi-waveform oscillator component
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Oscillator waveform types
 */
enum class Waveform {
    Sine,
    Triangle,
    Saw,
    Square,
    Pulse,
    Noise
};

/**
 * @brief Multi-waveform oscillator with anti-aliasing
 *
 * VibeCoding examples:
 * - "A warm saw oscillator at 440Hz"
 * - "Square wave with pulse width modulation"
 * - "Triangle oscillator tracking pitch CV"
 */
class VibOscillator : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibOscillator, ComponentCategory::Oscillator)

    VibOscillator()
        : phase_(0.0f)
        , phaseInc_(0.0f)
        , pulseWidth_(0.5f)
        , waveform_(Waveform::Saw) {
        SetName("VibOscillator");
        SetDescription("Multi-waveform oscillator with anti-aliasing");
        category_ = ComponentCategory::Oscillator;

        AddOutput("out", SignalType::Audio);
        AddInput("pitch", SignalType::Pitch);
        AddInput("pw", SignalType::Control);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        frequency_.Init("Frequency", 20.0f, 20000.0f, 440.0f, ParamScale::Exponential);
        amplitude_.Init("Amplitude", 0.0f, 1.0f, 0.8f);
        pulseWidthParam_.Init("PulseWidth", 0.05f, 0.95f, 0.5f);
        detune_.Init("Detune", -100.0f, 100.0f, 0.0f);

        UpdateFrequency();
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            out[0][i] = ProcessSample(0.0f) * amplitude_.Get();
        }
    }

    float ProcessSample(float pitchMod = 0.0f) {
        // Apply frequency modulation
        float freq = frequency_.Get() * powf(2.0f, pitchMod + detune_.Get() / 1200.0f);
        phaseInc_ = freq / sampleRate_;

        float sample = 0.0f;

        switch (waveform_) {
            case Waveform::Sine:
                sample = sinf(phase_ * 6.28318530718f);
                break;

            case Waveform::Triangle:
                sample = 2.0f * fabsf(2.0f * phase_ - 1.0f) - 1.0f;
                break;

            case Waveform::Saw:
                sample = PolyBlepSaw(phase_, phaseInc_);
                break;

            case Waveform::Square:
                sample = PolyBlepSquare(phase_, phaseInc_, 0.5f);
                break;

            case Waveform::Pulse:
                sample = PolyBlepSquare(phase_, phaseInc_, pulseWidthParam_.Get());
                break;

            case Waveform::Noise:
                sample = (float)rand() / RAND_MAX * 2.0f - 1.0f;
                break;
        }

        // Advance phase
        phase_ += phaseInc_;
        if (phase_ >= 1.0f) phase_ -= 1.0f;

        return sample;
    }

    // Parameter setters
    void SetFrequency(float freq) { frequency_.SetValue(freq); UpdateFrequency(); }
    void SetAmplitude(float amp) { amplitude_.SetValue(amp); }
    void SetWaveform(Waveform wf) { waveform_ = wf; }
    void SetPulseWidth(float pw) { pulseWidthParam_.SetValue(pw); }
    void SetDetune(float cents) { detune_.SetValue(cents); }

    // Parameter getters
    float GetFrequency() const { return frequency_.Get(); }
    float GetAmplitude() const { return amplitude_.Get(); }
    Waveform GetWaveform() const { return waveform_; }
    float GetPhase() const { return phase_; }

    // Parameter access for modulation
    Parameter* GetFrequencyParam() { return &frequency_; }
    Parameter* GetAmplitudeParam() { return &amplitude_; }
    Parameter* GetPulseWidthParam() { return &pulseWidthParam_; }
    Parameter* GetDetuneParam() { return &detune_; }

    void Reset() override {
        phase_ = 0.0f;
    }

    void Sync() { phase_ = 0.0f; }

private:
    void UpdateFrequency() {
        phaseInc_ = frequency_.Get() / sampleRate_;
    }

    // PolyBLEP anti-aliasing
    float PolyBlep(float t, float dt) {
        if (t < dt) {
            t /= dt;
            return t + t - t * t - 1.0f;
        } else if (t > 1.0f - dt) {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    float PolyBlepSaw(float phase, float inc) {
        float saw = 2.0f * phase - 1.0f;
        saw -= PolyBlep(phase, inc);
        return saw;
    }

    float PolyBlepSquare(float phase, float inc, float pw) {
        float square = (phase < pw) ? 1.0f : -1.0f;
        square += PolyBlep(phase, inc);
        square -= PolyBlep(fmodf(phase + 1.0f - pw, 1.0f), inc);
        return square;
    }

    Parameter frequency_;
    Parameter amplitude_;
    Parameter pulseWidthParam_;
    Parameter detune_;

    float phase_;
    float phaseInc_;
    float pulseWidth_;
    Waveform waveform_;
};

} // namespace DaisyVibe

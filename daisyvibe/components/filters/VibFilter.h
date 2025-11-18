/**
 * @file VibFilter.h
 * @brief State Variable Filter component
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Filter types
 */
enum class FilterType {
    Lowpass,
    Highpass,
    Bandpass,
    Notch,
    Peak,
    Allpass
};

/**
 * @brief State Variable Filter with multiple outputs
 *
 * VibeCoding examples:
 * - "A resonant lowpass filter with cutoff at 1kHz"
 * - "Bandpass filter following envelope"
 * - "High resonance filter for acid bass"
 */
class VibFilter : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibFilter, ComponentCategory::Filter)

    VibFilter()
        : low_(0.0f)
        , band_(0.0f)
        , high_(0.0f)
        , notch_(0.0f)
        , filterType_(FilterType::Lowpass) {
        SetName("VibFilter");
        SetDescription("State Variable Filter with multiple modes");
        category_ = ComponentCategory::Filter;

        AddInput("in", SignalType::Audio);
        AddInput("cutoff_cv", SignalType::Control);
        AddInput("resonance_cv", SignalType::Control);
        AddOutput("out", SignalType::Audio);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        cutoff_.Init("Cutoff", 20.0f, 20000.0f, 1000.0f, ParamScale::Exponential);
        resonance_.Init("Resonance", 0.0f, 1.0f, 0.0f);
        drive_.Init("Drive", 1.0f, 10.0f, 1.0f);

        Reset();
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            out[0][i] = ProcessSample(in[0][i]);
        }
    }

    float ProcessSample(float in) {
        // Calculate coefficients
        float freq = cutoff_.GetSmoothed();
        float res = resonance_.Get();
        float drv = drive_.Get();

        // Frequency to coefficient
        float f = 2.0f * sinf(3.14159265359f * freq / sampleRate_);
        f = fminf(f, 0.99f); // Stability

        // Resonance scaling (0 to self-oscillation)
        float q = 1.0f - res;
        q = fmaxf(q, 0.01f);

        // Apply drive (soft saturation on input)
        float input = tanhf(in * drv);

        // State Variable Filter algorithm
        high_ = input - low_ - q * band_;
        band_ += f * high_;
        low_ += f * band_;
        notch_ = high_ + low_;

        // Select output based on filter type
        switch (filterType_) {
            case FilterType::Lowpass:
                return low_;
            case FilterType::Highpass:
                return high_;
            case FilterType::Bandpass:
                return band_;
            case FilterType::Notch:
                return notch_;
            case FilterType::Peak:
                return low_ - high_;
            case FilterType::Allpass:
                return low_ + high_ - band_;
            default:
                return low_;
        }
    }

    // Get all outputs simultaneously
    void ProcessMultiMode(float in, float& lp, float& hp, float& bp, float& notch) {
        float freq = cutoff_.GetSmoothed();
        float res = resonance_.Get();

        float f = 2.0f * sinf(3.14159265359f * freq / sampleRate_);
        f = fminf(f, 0.99f);
        float q = 1.0f - res;
        q = fmaxf(q, 0.01f);

        high_ = in - low_ - q * band_;
        band_ += f * high_;
        low_ += f * band_;
        notch_ = high_ + low_;

        lp = low_;
        hp = high_;
        bp = band_;
        notch = notch_;
    }

    // Parameter setters
    void SetCutoff(float freq) { cutoff_.SetValue(freq); }
    void SetResonance(float res) { resonance_.SetValue(res); }
    void SetDrive(float drv) { drive_.SetValue(drv); }
    void SetFilterType(FilterType type) { filterType_ = type; }

    // Parameter access for modulation
    Parameter* GetCutoffParam() { return &cutoff_; }
    Parameter* GetResonanceParam() { return &resonance_; }
    Parameter* GetDriveParam() { return &drive_; }

    void Reset() override {
        low_ = 0.0f;
        band_ = 0.0f;
        high_ = 0.0f;
        notch_ = 0.0f;
    }

private:
    Parameter cutoff_;
    Parameter resonance_;
    Parameter drive_;

    float low_;
    float band_;
    float high_;
    float notch_;
    FilterType filterType_;
};

} // namespace DaisyVibe

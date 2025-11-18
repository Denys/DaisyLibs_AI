/**
 * @file VibCompressor.h
 * @brief Dynamic range compressor
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include "../../core/SignalFlow.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Dynamic range compressor
 */
class VibCompressor : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibCompressor, ComponentCategory::Dynamics)

    VibCompressor()
        : envelope_(0.0f) {
        SetName("VibCompressor");
        SetDescription("Dynamic range compressor");
        category_ = ComponentCategory::Dynamics;

        AddInput("in", SignalType::Audio);
        AddInput("sidechain", SignalType::Audio);
        AddOutput("out", SignalType::Audio);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        threshold_.Init("Threshold", -60.0f, 0.0f, -20.0f);
        ratio_.Init("Ratio", 1.0f, 20.0f, 4.0f);
        attack_.Init("Attack", 0.1f, 100.0f, 10.0f);
        release_.Init("Release", 10.0f, 1000.0f, 100.0f);
        makeupGain_.Init("Makeup", 0.0f, 24.0f, 0.0f);

        Reset();
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            out[0][i] = ProcessSample(in[0][i]);
        }
    }

    float ProcessSample(float in) {
        // Get level in dB
        float level = fabsf(in);
        float levelDb = SignalFlow::LinearToDb(level);

        // Envelope follower
        float targetEnv = levelDb;
        float attackCoeff = expf(-1.0f / (attack_.Get() * 0.001f * sampleRate_));
        float releaseCoeff = expf(-1.0f / (release_.Get() * 0.001f * sampleRate_));

        if (targetEnv > envelope_) {
            envelope_ = attackCoeff * envelope_ + (1.0f - attackCoeff) * targetEnv;
        } else {
            envelope_ = releaseCoeff * envelope_ + (1.0f - releaseCoeff) * targetEnv;
        }

        // Calculate gain reduction
        float threshDb = threshold_.Get();
        float ratioVal = ratio_.Get();
        float gainReduction = 0.0f;

        if (envelope_ > threshDb) {
            float excess = envelope_ - threshDb;
            gainReduction = excess - (excess / ratioVal);
        }

        // Apply gain reduction and makeup
        float outputGain = SignalFlow::DbToLinear(-gainReduction + makeupGain_.Get());

        return in * outputGain;
    }

    void SetThreshold(float db) { threshold_.SetValue(db); }
    void SetRatio(float ratio) { ratio_.SetValue(ratio); }
    void SetAttack(float ms) { attack_.SetValue(ms); }
    void SetRelease(float ms) { release_.SetValue(ms); }
    void SetMakeupGain(float db) { makeupGain_.SetValue(db); }

    Parameter* GetThresholdParam() { return &threshold_; }
    Parameter* GetRatioParam() { return &ratio_; }
    Parameter* GetAttackParam() { return &attack_; }
    Parameter* GetReleaseParam() { return &release_; }

    float GetGainReduction() const { return envelope_ - threshold_.Get(); }

    void Reset() override {
        envelope_ = -60.0f;
    }

private:
    Parameter threshold_;
    Parameter ratio_;
    Parameter attack_;
    Parameter release_;
    Parameter makeupGain_;

    float envelope_;
};

} // namespace DaisyVibe

/**
 * @file VibADSR.h
 * @brief ADSR envelope generator component
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Envelope stages
 */
enum class EnvelopeStage {
    Idle,
    Attack,
    Decay,
    Sustain,
    Release
};

/**
 * @brief ADSR envelope generator
 *
 * VibeCoding examples:
 * - "A punchy envelope with fast attack and decay"
 * - "Slow attack pad envelope"
 * - "Plucky envelope with no sustain"
 */
class VibADSR : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibADSR, ComponentCategory::Envelope)

    VibADSR()
        : stage_(EnvelopeStage::Idle)
        , output_(0.0f)
        , gateState_(false) {
        SetName("VibADSR");
        SetDescription("ADSR envelope generator");
        category_ = ComponentCategory::Envelope;

        AddInput("gate", SignalType::Gate);
        AddOutput("out", SignalType::Control);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        attack_.Init("Attack", 0.001f, 10.0f, 0.01f, ParamScale::Exponential);
        decay_.Init("Decay", 0.001f, 10.0f, 0.1f, ParamScale::Exponential);
        sustain_.Init("Sustain", 0.0f, 1.0f, 0.7f);
        release_.Init("Release", 0.001f, 10.0f, 0.3f, ParamScale::Exponential);
        curve_.Init("Curve", -4.0f, 4.0f, -2.0f);

        Reset();
    }

    void Process(float** in, float** out, size_t size) override {
        for (size_t i = 0; i < size; i++) {
            // Check gate input
            bool gate = in[0][i] > 0.5f;
            if (gate && !gateState_) {
                Gate(true);
            } else if (!gate && gateState_) {
                Gate(false);
            }
            gateState_ = gate;

            out[0][i] = ProcessSample();
        }
    }

    float ProcessSample() {
        float target = 0.0f;
        float rate = 0.0f;

        switch (stage_) {
            case EnvelopeStage::Attack:
                target = 1.0f;
                rate = 1.0f / (attack_.Get() * sampleRate_);
                output_ += rate;
                if (output_ >= 1.0f) {
                    output_ = 1.0f;
                    stage_ = EnvelopeStage::Decay;
                }
                break;

            case EnvelopeStage::Decay:
                target = sustain_.Get();
                rate = 1.0f / (decay_.Get() * sampleRate_);
                output_ = ApplyCurve(output_, target, rate);
                if (output_ <= target + 0.0001f) {
                    output_ = target;
                    stage_ = EnvelopeStage::Sustain;
                }
                break;

            case EnvelopeStage::Sustain:
                output_ = sustain_.Get();
                break;

            case EnvelopeStage::Release:
                target = 0.0f;
                rate = 1.0f / (release_.Get() * sampleRate_);
                output_ = ApplyCurve(output_, target, rate);
                if (output_ <= 0.0001f) {
                    output_ = 0.0f;
                    stage_ = EnvelopeStage::Idle;
                }
                break;

            case EnvelopeStage::Idle:
            default:
                output_ = 0.0f;
                break;
        }

        return output_;
    }

    /**
     * @brief Trigger gate on/off
     */
    void Gate(bool on) {
        if (on) {
            stage_ = EnvelopeStage::Attack;
        } else {
            if (stage_ != EnvelopeStage::Idle) {
                stage_ = EnvelopeStage::Release;
            }
        }
    }

    /**
     * @brief Trigger envelope (for drum-style)
     */
    void Trigger() {
        output_ = 0.0f;
        stage_ = EnvelopeStage::Attack;
    }

    /**
     * @brief Retrigger without going to zero
     */
    void Retrigger() {
        stage_ = EnvelopeStage::Attack;
    }

    // Parameter setters
    void SetAttack(float time) { attack_.SetValue(time); }
    void SetDecay(float time) { decay_.SetValue(time); }
    void SetSustain(float level) { sustain_.SetValue(level); }
    void SetRelease(float time) { release_.SetValue(time); }
    void SetCurve(float curve) { curve_.SetValue(curve); }

    // Preset configurations
    void SetPlucky() {
        SetAttack(0.001f);
        SetDecay(0.15f);
        SetSustain(0.0f);
        SetRelease(0.1f);
    }

    void SetPad() {
        SetAttack(0.5f);
        SetDecay(0.3f);
        SetSustain(0.8f);
        SetRelease(1.0f);
    }

    void SetPercussive() {
        SetAttack(0.001f);
        SetDecay(0.3f);
        SetSustain(0.0f);
        SetRelease(0.3f);
    }

    // Parameter access
    Parameter* GetAttackParam() { return &attack_; }
    Parameter* GetDecayParam() { return &decay_; }
    Parameter* GetSustainParam() { return &sustain_; }
    Parameter* GetReleaseParam() { return &release_; }

    float GetOutput() const { return output_; }
    EnvelopeStage GetStage() const { return stage_; }
    bool IsActive() const { return stage_ != EnvelopeStage::Idle; }

    void Reset() override {
        stage_ = EnvelopeStage::Idle;
        output_ = 0.0f;
        gateState_ = false;
    }

private:
    float ApplyCurve(float current, float target, float rate) {
        float curveVal = curve_.Get();
        if (fabsf(curveVal) < 0.01f) {
            // Linear
            if (current > target) {
                return current - rate;
            } else {
                return current + rate;
            }
        } else {
            // Exponential curve
            float coeff = expf(-rate * fabsf(curveVal));
            return target + (current - target) * coeff;
        }
    }

    Parameter attack_;
    Parameter decay_;
    Parameter sustain_;
    Parameter release_;
    Parameter curve_;

    EnvelopeStage stage_;
    float output_;
    bool gateState_;
};

} // namespace DaisyVibe

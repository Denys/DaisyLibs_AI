/**
 * @file VibDelay.h
 * @brief Stereo delay with feedback and filtering
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Maximum delay buffer size (2 seconds at 48kHz)
 */
constexpr size_t MAX_DELAY_SAMPLES = 96000;

/**
 * @brief Stereo delay with filtering
 *
 * VibeCoding examples:
 * - "Ping-pong delay at 1/4 note"
 * - "Tape delay with high feedback"
 * - "Dotted eighth delay for guitar"
 */
class VibDelay : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibDelay, ComponentCategory::Effect)

    VibDelay()
        : writeIdxL_(0)
        , writeIdxR_(0)
        , feedbackL_(0.0f)
        , feedbackR_(0.0f)
        , pingPong_(false) {
        SetName("VibDelay");
        SetDescription("Stereo delay with feedback");
        category_ = ComponentCategory::Effect;

        AddInput("in_l", SignalType::Audio);
        AddInput("in_r", SignalType::Audio);
        AddOutput("out_l", SignalType::Audio);
        AddOutput("out_r", SignalType::Audio);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        time_.Init("Time", 0.001f, 2.0f, 0.3f, ParamScale::Exponential);
        feedback_.Init("Feedback", 0.0f, 0.95f, 0.5f);
        mix_.Init("Mix", 0.0f, 1.0f, 0.5f);
        tone_.Init("Tone", 200.0f, 10000.0f, 5000.0f, ParamScale::Exponential);

        time_.SetSmoothing(0.001f);

        Reset();
    }

    void Process(float** in, float** out, size_t size) override {
        float timeVal = time_.Get();
        float fbVal = feedback_.Get();
        float mixVal = mix_.Get();

        // Calculate delay in samples
        size_t delaySamples = (size_t)(timeVal * sampleRate_);
        if (delaySamples >= MAX_DELAY_SAMPLES) {
            delaySamples = MAX_DELAY_SAMPLES - 1;
        }

        // Lowpass coefficient for tone control
        float toneFreq = tone_.Get();
        float lpCoeff = 1.0f - expf(-6.28318530718f * toneFreq / sampleRate_);

        for (size_t i = 0; i < size; i++) {
            float inL = in[0][i];
            float inR = in[1][i];

            // Read from delay buffers
            size_t readIdxL = (writeIdxL_ - delaySamples + MAX_DELAY_SAMPLES) % MAX_DELAY_SAMPLES;
            size_t readIdxR = (writeIdxR_ - delaySamples + MAX_DELAY_SAMPLES) % MAX_DELAY_SAMPLES;

            float delayedL = bufferL_[readIdxL];
            float delayedR = bufferR_[readIdxR];

            // Apply tone filtering to feedback
            feedbackL_ += (delayedL - feedbackL_) * lpCoeff;
            feedbackR_ += (delayedR - feedbackR_) * lpCoeff;

            // Write to delay buffers
            if (pingPong_) {
                bufferL_[writeIdxL_] = inL + feedbackR_ * fbVal;
                bufferR_[writeIdxR_] = inR + feedbackL_ * fbVal;
            } else {
                bufferL_[writeIdxL_] = inL + feedbackL_ * fbVal;
                bufferR_[writeIdxR_] = inR + feedbackR_ * fbVal;
            }

            // Advance write indices
            writeIdxL_ = (writeIdxL_ + 1) % MAX_DELAY_SAMPLES;
            writeIdxR_ = (writeIdxR_ + 1) % MAX_DELAY_SAMPLES;

            // Mix dry/wet
            out[0][i] = inL * (1.0f - mixVal) + delayedL * mixVal;
            out[1][i] = inR * (1.0f - mixVal) + delayedR * mixVal;
        }
    }

    // Parameter setters
    void SetTime(float seconds) { time_.SetValue(seconds); }
    void SetFeedback(float fb) { feedback_.SetValue(fb); }
    void SetMix(float mix) { mix_.SetValue(mix); }
    void SetTone(float freq) { tone_.SetValue(freq); }
    void SetPingPong(bool pp) { pingPong_ = pp; }

    // Tempo sync helper
    void SetTimeFromBPM(float bpm, float division = 1.0f) {
        float beatTime = 60.0f / bpm;
        time_.SetValue(beatTime * division);
    }

    // Parameter access
    Parameter* GetTimeParam() { return &time_; }
    Parameter* GetFeedbackParam() { return &feedback_; }
    Parameter* GetMixParam() { return &mix_; }
    Parameter* GetToneParam() { return &tone_; }

    void Reset() override {
        for (size_t i = 0; i < MAX_DELAY_SAMPLES; i++) {
            bufferL_[i] = 0.0f;
            bufferR_[i] = 0.0f;
        }
        writeIdxL_ = 0;
        writeIdxR_ = 0;
        feedbackL_ = 0.0f;
        feedbackR_ = 0.0f;
    }

private:
    Parameter time_;
    Parameter feedback_;
    Parameter mix_;
    Parameter tone_;

    float bufferL_[MAX_DELAY_SAMPLES];
    float bufferR_[MAX_DELAY_SAMPLES];
    size_t writeIdxL_;
    size_t writeIdxR_;
    float feedbackL_;
    float feedbackR_;
    bool pingPong_;
};

} // namespace DaisyVibe

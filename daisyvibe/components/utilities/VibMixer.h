/**
 * @file VibMixer.h
 * @brief Multi-channel audio mixer
 */

#pragma once

#include "../../core/Component.h"
#include "../../core/Parameter.h"
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Maximum mixer channels
 */
constexpr size_t MAX_MIXER_CHANNELS = 8;

/**
 * @brief Multi-channel audio mixer with pan
 *
 * VibeCoding examples:
 * - "A 4-channel mixer with panning"
 * - "Simple stereo mixer"
 * - "Mixer with mute and solo"
 */
class VibMixer : public Component {
public:
    DAISYVIBE_REGISTER_COMPONENT(VibMixer, ComponentCategory::Utility)

    VibMixer()
        : numChannels_(4) {
        SetName("VibMixer");
        SetDescription("Multi-channel audio mixer");
        category_ = ComponentCategory::Utility;

        // Add inputs
        for (size_t i = 0; i < MAX_MIXER_CHANNELS; i++) {
            char name[16];
            snprintf(name, 16, "in_%zu", i + 1);
            AddInput(name, SignalType::Audio);
        }

        AddOutput("out_l", SignalType::Audio);
        AddOutput("out_r", SignalType::Audio);
    }

    void Init(float sampleRate, size_t blockSize) override {
        Component::Init(sampleRate, blockSize);

        for (size_t i = 0; i < MAX_MIXER_CHANNELS; i++) {
            char name[16];
            snprintf(name, 16, "Level %zu", i + 1);
            levels_[i].Init(name, 0.0f, 1.0f, 0.8f);
            levels_[i].SetSmoothing(0.01f);

            snprintf(name, 16, "Pan %zu", i + 1);
            pans_[i].Init(name, -1.0f, 1.0f, 0.0f);

            muted_[i] = false;
        }

        masterLevel_.Init("Master", 0.0f, 1.0f, 1.0f);
        masterLevel_.SetSmoothing(0.01f);
    }

    void Process(float** in, float** out, size_t size) override {
        float master = masterLevel_.GetSmoothed();

        for (size_t i = 0; i < size; i++) {
            float sumL = 0.0f;
            float sumR = 0.0f;

            for (size_t ch = 0; ch < numChannels_; ch++) {
                if (muted_[ch]) continue;

                float sample = in[ch][i];
                float level = levels_[ch].GetSmoothed();
                float pan = pans_[ch].Get();

                // Equal power panning
                float angle = (pan + 1.0f) * 0.25f * 3.14159265359f;
                float gainL = cosf(angle);
                float gainR = sinf(angle);

                sumL += sample * level * gainL;
                sumR += sample * level * gainR;
            }

            out[0][i] = sumL * master;
            out[1][i] = sumR * master;
        }
    }

    // Channel control
    void SetChannelLevel(size_t ch, float level) {
        if (ch < MAX_MIXER_CHANNELS) {
            levels_[ch].SetValue(level);
        }
    }

    void SetChannelPan(size_t ch, float pan) {
        if (ch < MAX_MIXER_CHANNELS) {
            pans_[ch].SetValue(pan);
        }
    }

    void SetChannelMuted(size_t ch, bool muted) {
        if (ch < MAX_MIXER_CHANNELS) {
            muted_[ch] = muted;
        }
    }

    void SetMasterLevel(float level) {
        masterLevel_.SetValue(level);
    }

    void SetNumChannels(size_t num) {
        numChannels_ = (num <= MAX_MIXER_CHANNELS) ? num : MAX_MIXER_CHANNELS;
    }

    // Parameter access
    Parameter* GetChannelLevelParam(size_t ch) {
        return (ch < MAX_MIXER_CHANNELS) ? &levels_[ch] : nullptr;
    }

    Parameter* GetChannelPanParam(size_t ch) {
        return (ch < MAX_MIXER_CHANNELS) ? &pans_[ch] : nullptr;
    }

    Parameter* GetMasterLevelParam() {
        return &masterLevel_;
    }

    void Reset() override {
        for (size_t i = 0; i < MAX_MIXER_CHANNELS; i++) {
            levels_[i].Reset();
            pans_[i].Reset();
            muted_[i] = false;
        }
        masterLevel_.Reset();
    }

private:
    size_t numChannels_;
    Parameter levels_[MAX_MIXER_CHANNELS];
    Parameter pans_[MAX_MIXER_CHANNELS];
    bool muted_[MAX_MIXER_CHANNELS];
    Parameter masterLevel_;
};

} // namespace DaisyVibe

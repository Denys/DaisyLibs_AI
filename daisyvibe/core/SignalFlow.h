/**
 * @file SignalFlow.h
 * @brief Signal routing and mixing utilities
 */

#pragma once

#include <cstddef>
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Signal routing and mixing utilities
 */
class SignalFlow {
public:
    /**
     * @brief Mix two signals
     * @param a First signal
     * @param b Second signal
     * @param mix Mix amount (0 = a, 1 = b)
     */
    static float Mix(float a, float b, float mix) {
        return a * (1.0f - mix) + b * mix;
    }

    /**
     * @brief Crossfade between signals with equal power curve
     */
    static float CrossfadeEqualPower(float a, float b, float mix) {
        float angle = mix * 1.5707963267949f; // PI/2
        return a * cosf(angle) + b * sinf(angle);
    }

    /**
     * @brief Sum signals
     */
    static float Sum(float a, float b) {
        return a + b;
    }

    /**
     * @brief Multiply signals (ring modulation)
     */
    static float Multiply(float a, float b) {
        return a * b;
    }

    /**
     * @brief Soft clip a signal
     */
    static float SoftClip(float x) {
        if (x > 1.0f) return 1.0f;
        if (x < -1.0f) return -1.0f;
        return 1.5f * x - 0.5f * x * x * x;
    }

    /**
     * @brief Hard clip a signal
     */
    static float HardClip(float x, float threshold = 1.0f) {
        if (x > threshold) return threshold;
        if (x < -threshold) return -threshold;
        return x;
    }

    /**
     * @brief Apply gain with soft knee
     */
    static float Gain(float x, float gain) {
        return SoftClip(x * gain);
    }

    /**
     * @brief Pan signal to stereo
     * @param mono Mono input signal
     * @param pan Pan position (-1 = left, 0 = center, 1 = right)
     * @param left Output left channel
     * @param right Output right channel
     */
    static void Pan(float mono, float pan, float& left, float& right) {
        float angle = (pan + 1.0f) * 0.25f * 3.14159265359f;
        left = mono * cosf(angle);
        right = mono * sinf(angle);
    }

    /**
     * @brief Convert decibels to linear gain
     */
    static float DbToLinear(float db) {
        return powf(10.0f, db / 20.0f);
    }

    /**
     * @brief Convert linear gain to decibels
     */
    static float LinearToDb(float linear) {
        return 20.0f * log10f(linear + 1e-20f);
    }

    /**
     * @brief Convert MIDI note to frequency
     */
    static float MidiToFreq(float note) {
        return 440.0f * powf(2.0f, (note - 69.0f) / 12.0f);
    }

    /**
     * @brief Convert frequency to MIDI note
     */
    static float FreqToMidi(float freq) {
        return 69.0f + 12.0f * log2f(freq / 440.0f);
    }

    /**
     * @brief Convert V/Oct to frequency (1V = C4)
     */
    static float VOctToFreq(float voct) {
        return 261.63f * powf(2.0f, voct);
    }

    /**
     * @brief Slew limiter
     */
    static float Slew(float current, float target, float rise, float fall) {
        float delta = target - current;
        if (delta > 0) {
            return current + fminf(delta, rise);
        } else {
            return current + fmaxf(delta, -fall);
        }
    }

    /**
     * @brief One-pole lowpass filter for smoothing
     */
    static float Smooth(float current, float target, float coeff) {
        return current + (target - current) * coeff;
    }

    /**
     * @brief DC blocking filter
     */
    class DCBlocker {
    public:
        DCBlocker() : x1_(0.0f), y1_(0.0f), coeff_(0.995f) {}

        void Init(float coeff = 0.995f) {
            coeff_ = coeff;
            Reset();
        }

        float Process(float in) {
            float out = in - x1_ + coeff_ * y1_;
            x1_ = in;
            y1_ = out;
            return out;
        }

        void Reset() {
            x1_ = 0.0f;
            y1_ = 0.0f;
        }

    private:
        float x1_, y1_, coeff_;
    };
};

} // namespace DaisyVibe

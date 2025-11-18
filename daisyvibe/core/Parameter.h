/**
 * @file Parameter.h
 * @brief Parameter system for component control with modulation support
 */

#pragma once

#include <cstdint>
#include <cmath>

namespace DaisyVibe {

/**
 * @brief Parameter scaling types
 */
enum class ParamScale {
    Linear,         ///< Linear scaling
    Exponential,    ///< Exponential scaling (good for frequencies)
    Logarithmic,    ///< Logarithmic scaling (good for volume)
    Squared,        ///< Squared scaling
    Cubed           ///< Cubed scaling
};

/**
 * @brief Parameter with range, scaling, and modulation support
 */
class Parameter {
public:
    Parameter()
        : value_(0.0f)
        , min_(0.0f)
        , max_(1.0f)
        , defaultValue_(0.0f)
        , scale_(ParamScale::Linear)
        , modAmount_(0.0f)
        , modValue_(0.0f)
        , smoothing_(0.0f)
        , smoothedValue_(0.0f) {
        name_[0] = '\0';
    }

    /**
     * @brief Initialize parameter
     * @param name Parameter name
     * @param min Minimum value
     * @param max Maximum value
     * @param defaultVal Default value
     * @param scale Scaling type
     */
    void Init(const char* name, float min, float max,
              float defaultVal, ParamScale scale = ParamScale::Linear) {
        strncpy(name_, name, 31);
        name_[31] = '\0';
        min_ = min;
        max_ = max;
        defaultValue_ = defaultVal;
        value_ = defaultVal;
        smoothedValue_ = defaultVal;
        scale_ = scale;
    }

    /**
     * @brief Set raw value (0-1 normalized)
     */
    void SetNormalized(float normalized) {
        value_ = ApplyScale(Clamp(normalized, 0.0f, 1.0f));
    }

    /**
     * @brief Set scaled value
     */
    void SetValue(float value) {
        value_ = Clamp(value, min_, max_);
    }

    /**
     * @brief Get the current value with modulation applied
     */
    float Get() const {
        float modulated = value_ + (modValue_ * modAmount_ * (max_ - min_));
        return Clamp(modulated, min_, max_);
    }

    /**
     * @brief Get smoothed value (call each sample)
     */
    float GetSmoothed() {
        if (smoothing_ > 0.0f) {
            smoothedValue_ += (Get() - smoothedValue_) * smoothing_;
            return smoothedValue_;
        }
        return Get();
    }

    /**
     * @brief Get raw unmodulated value
     */
    float GetRaw() const { return value_; }

    /**
     * @brief Get normalized value (0-1)
     */
    float GetNormalized() const {
        return (value_ - min_) / (max_ - min_);
    }

    /**
     * @brief Set modulation amount (-1 to 1)
     */
    void SetModAmount(float amount) {
        modAmount_ = Clamp(amount, -1.0f, 1.0f);
    }

    /**
     * @brief Set modulation value (-1 to 1)
     */
    void SetModValue(float value) {
        modValue_ = value;
    }

    /**
     * @brief Set smoothing coefficient (0 = no smoothing, 1 = maximum)
     */
    void SetSmoothing(float coeff) {
        smoothing_ = Clamp(coeff, 0.0f, 1.0f);
    }

    /**
     * @brief Reset to default value
     */
    void Reset() {
        value_ = defaultValue_;
        smoothedValue_ = defaultValue_;
        modValue_ = 0.0f;
    }

    // Getters
    const char* GetName() const { return name_; }
    float GetMin() const { return min_; }
    float GetMax() const { return max_; }
    float GetDefault() const { return defaultValue_; }

private:
    float ApplyScale(float normalized) const {
        float scaled;
        switch (scale_) {
            case ParamScale::Exponential:
                scaled = min_ * powf(max_ / min_, normalized);
                break;
            case ParamScale::Logarithmic:
                scaled = min_ + (max_ - min_) * logf(1.0f + normalized * 9.0f) / logf(10.0f);
                break;
            case ParamScale::Squared:
                scaled = min_ + (max_ - min_) * normalized * normalized;
                break;
            case ParamScale::Cubed:
                scaled = min_ + (max_ - min_) * normalized * normalized * normalized;
                break;
            case ParamScale::Linear:
            default:
                scaled = min_ + (max_ - min_) * normalized;
                break;
        }
        return scaled;
    }

    static float Clamp(float value, float min, float max) {
        return value < min ? min : (value > max ? max : value);
    }

    char name_[32];
    float value_;
    float min_;
    float max_;
    float defaultValue_;
    ParamScale scale_;
    float modAmount_;
    float modValue_;
    float smoothing_;
    float smoothedValue_;
};

} // namespace DaisyVibe

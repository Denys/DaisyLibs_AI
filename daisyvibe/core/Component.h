/**
 * @file Component.h
 * @brief Base component class for all DaisyVibe audio processing modules
 */

#pragma once

#include <cstdint>
#include <cstddef>
#include <cstring>

namespace DaisyVibe {

// Forward declarations
class Parameter;
class ModulationSource;

/**
 * @brief Maximum number of inputs/outputs per component
 */
constexpr size_t MAX_COMPONENT_IO = 8;
constexpr size_t MAX_PARAMETERS = 32;
constexpr size_t MAX_MOD_SOURCES = 16;
constexpr size_t MAX_NAME_LENGTH = 32;

/**
 * @brief Component categories for organization
 */
enum class ComponentCategory {
    Oscillator,
    Filter,
    Effect,
    Envelope,
    Modulation,
    Dynamics,
    Utility,
    Drum,
    PhysicalModel,
    Custom
};

/**
 * @brief Signal type for routing
 */
enum class SignalType {
    Audio,      ///< Audio rate signal (-1.0 to 1.0)
    Control,    ///< Control rate signal (0.0 to 1.0)
    Gate,       ///< Gate/trigger signal (0 or 1)
    Pitch       ///< Pitch signal (V/Oct or MIDI note)
};

/**
 * @brief Input/Output port descriptor
 */
struct Port {
    char name[MAX_NAME_LENGTH];
    SignalType type;
    bool connected;
    float* buffer;
    size_t bufferSize;

    Port() : type(SignalType::Audio), connected(false), buffer(nullptr), bufferSize(0) {
        name[0] = '\0';
    }
};

/**
 * @brief Base class for all DaisyVibe audio components
 *
 * Components are the building blocks of DaisyVibe audio graphs.
 * Each component can have multiple inputs, outputs, and parameters.
 */
class Component {
public:
    Component()
        : sampleRate_(48000.0f)
        , blockSize_(48)
        , enabled_(true)
        , numInputs_(0)
        , numOutputs_(0)
        , numParameters_(0)
        , category_(ComponentCategory::Custom) {
        name_[0] = '\0';
        description_[0] = '\0';
    }

    virtual ~Component() = default;

    /**
     * @brief Initialize the component
     * @param sampleRate Audio sample rate
     * @param blockSize Processing block size
     */
    virtual void Init(float sampleRate, size_t blockSize) {
        sampleRate_ = sampleRate;
        blockSize_ = blockSize;
    }

    /**
     * @brief Process a block of audio
     * @param in Input buffer array
     * @param out Output buffer array
     * @param size Number of samples to process
     */
    virtual void Process(float** in, float** out, size_t size) = 0;

    /**
     * @brief Process a single sample (for control rate)
     * @return Processed sample value
     */
    virtual float ProcessSample(float in) { return in; }

    /**
     * @brief Reset component state
     */
    virtual void Reset() {}

    /**
     * @brief Update parameters (called at control rate)
     */
    virtual void UpdateParameters() {}

    // Getters
    const char* GetName() const { return name_; }
    const char* GetDescription() const { return description_; }
    ComponentCategory GetCategory() const { return category_; }
    size_t GetNumInputs() const { return numInputs_; }
    size_t GetNumOutputs() const { return numOutputs_; }
    size_t GetNumParameters() const { return numParameters_; }
    bool IsEnabled() const { return enabled_; }
    float GetSampleRate() const { return sampleRate_; }
    size_t GetBlockSize() const { return blockSize_; }

    // Setters
    void SetEnabled(bool enabled) { enabled_ = enabled; }

    /**
     * @brief Get input port by index
     */
    Port* GetInput(size_t index) {
        return (index < numInputs_) ? &inputs_[index] : nullptr;
    }

    /**
     * @brief Get output port by index
     */
    Port* GetOutput(size_t index) {
        return (index < numOutputs_) ? &outputs_[index] : nullptr;
    }

protected:
    /**
     * @brief Set component name
     */
    void SetName(const char* name) {
        strncpy(name_, name, MAX_NAME_LENGTH - 1);
        name_[MAX_NAME_LENGTH - 1] = '\0';
    }

    /**
     * @brief Set component description
     */
    void SetDescription(const char* desc) {
        strncpy(description_, desc, 127);
        description_[127] = '\0';
    }

    /**
     * @brief Add an input port
     */
    size_t AddInput(const char* name, SignalType type = SignalType::Audio) {
        if (numInputs_ >= MAX_COMPONENT_IO) return SIZE_MAX;
        strncpy(inputs_[numInputs_].name, name, MAX_NAME_LENGTH - 1);
        inputs_[numInputs_].type = type;
        return numInputs_++;
    }

    /**
     * @brief Add an output port
     */
    size_t AddOutput(const char* name, SignalType type = SignalType::Audio) {
        if (numOutputs_ >= MAX_COMPONENT_IO) return SIZE_MAX;
        strncpy(outputs_[numOutputs_].name, name, MAX_NAME_LENGTH - 1);
        outputs_[numOutputs_].type = type;
        return numOutputs_++;
    }

    float sampleRate_;
    size_t blockSize_;
    bool enabled_;

    char name_[MAX_NAME_LENGTH];
    char description_[128];
    ComponentCategory category_;

    Port inputs_[MAX_COMPONENT_IO];
    Port outputs_[MAX_COMPONENT_IO];
    size_t numInputs_;
    size_t numOutputs_;
    size_t numParameters_;
};

/**
 * @brief Helper macro for registering components with the framework
 */
#define DAISYVIBE_REGISTER_COMPONENT(ClassName, CategoryType) \
    static const char* GetComponentName() { return #ClassName; } \
    static ComponentCategory GetComponentCategory() { return CategoryType; }

} // namespace DaisyVibe

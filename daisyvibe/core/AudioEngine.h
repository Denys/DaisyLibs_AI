/**
 * @file AudioEngine.h
 * @brief Main audio engine for managing component graphs and audio processing
 */

#pragma once

#include "Component.h"
#include "SignalFlow.h"

namespace DaisyVibe {

/**
 * @brief Maximum components in the audio graph
 */
constexpr size_t MAX_COMPONENTS = 64;
constexpr size_t MAX_CONNECTIONS = 128;

/**
 * @brief Connection between component ports
 */
struct Connection {
    Component* source;
    size_t sourcePort;
    Component* destination;
    size_t destPort;
    bool active;
};

/**
 * @brief Main audio processing engine
 *
 * The AudioEngine manages components, connections, and audio processing.
 * It handles the component graph, routing, and audio callback integration.
 */
class AudioEngine {
public:
    AudioEngine()
        : sampleRate_(48000.0f)
        , blockSize_(48)
        , numComponents_(0)
        , numConnections_(0)
        , processingEnabled_(true) {
    }

    /**
     * @brief Initialize the audio engine
     * @param sampleRate Audio sample rate
     * @param blockSize Processing block size
     */
    void Init(float sampleRate, size_t blockSize) {
        sampleRate_ = sampleRate;
        blockSize_ = blockSize;

        // Initialize all components
        for (size_t i = 0; i < numComponents_; i++) {
            if (components_[i]) {
                components_[i]->Init(sampleRate, blockSize);
            }
        }
    }

    /**
     * @brief Add a component to the engine
     * @param component Pointer to component (engine takes ownership)
     * @return Component index or SIZE_MAX on failure
     */
    size_t AddComponent(Component* component) {
        if (numComponents_ >= MAX_COMPONENTS || !component) {
            return SIZE_MAX;
        }
        component->Init(sampleRate_, blockSize_);
        components_[numComponents_] = component;
        return numComponents_++;
    }

    /**
     * @brief Connect two components
     * @param sourceIdx Source component index
     * @param sourcePort Source output port
     * @param destIdx Destination component index
     * @param destPort Destination input port
     * @return Connection index or SIZE_MAX on failure
     */
    size_t Connect(size_t sourceIdx, size_t sourcePort,
                   size_t destIdx, size_t destPort) {
        if (numConnections_ >= MAX_CONNECTIONS) return SIZE_MAX;
        if (sourceIdx >= numComponents_ || destIdx >= numComponents_) return SIZE_MAX;

        Connection& conn = connections_[numConnections_];
        conn.source = components_[sourceIdx];
        conn.sourcePort = sourcePort;
        conn.destination = components_[destIdx];
        conn.destPort = destPort;
        conn.active = true;

        return numConnections_++;
    }

    /**
     * @brief Process audio through the component graph
     * @param in Input audio buffers
     * @param out Output audio buffers
     * @param size Number of samples
     */
    void Process(float** in, float** out, size_t size) {
        if (!processingEnabled_) {
            // Pass through when disabled
            for (size_t ch = 0; ch < 2; ch++) {
                for (size_t i = 0; i < size; i++) {
                    out[ch][i] = in[ch][i];
                }
            }
            return;
        }

        // Update parameters for all components
        for (size_t i = 0; i < numComponents_; i++) {
            if (components_[i] && components_[i]->IsEnabled()) {
                components_[i]->UpdateParameters();
            }
        }

        // Process each component in order
        for (size_t i = 0; i < numComponents_; i++) {
            if (components_[i] && components_[i]->IsEnabled()) {
                components_[i]->Process(in, out, size);
            }
        }
    }

    /**
     * @brief Get component by index
     */
    Component* GetComponent(size_t index) {
        return (index < numComponents_) ? components_[index] : nullptr;
    }

    /**
     * @brief Get number of components
     */
    size_t GetNumComponents() const { return numComponents_; }

    /**
     * @brief Enable/disable processing
     */
    void SetProcessingEnabled(bool enabled) { processingEnabled_ = enabled; }

    /**
     * @brief Reset all components
     */
    void Reset() {
        for (size_t i = 0; i < numComponents_; i++) {
            if (components_[i]) {
                components_[i]->Reset();
            }
        }
    }

    /**
     * @brief Get sample rate
     */
    float GetSampleRate() const { return sampleRate_; }

    /**
     * @brief Get block size
     */
    size_t GetBlockSize() const { return blockSize_; }

private:
    float sampleRate_;
    size_t blockSize_;

    Component* components_[MAX_COMPONENTS];
    size_t numComponents_;

    Connection connections_[MAX_CONNECTIONS];
    size_t numConnections_;

    bool processingEnabled_;
};

} // namespace DaisyVibe

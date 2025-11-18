/**
 * @file Modulation.h
 * @brief Modulation routing system for parameter control
 */

#pragma once

#include "Parameter.h"

namespace DaisyVibe {

/**
 * @brief Maximum modulation connections
 */
constexpr size_t MAX_MOD_CONNECTIONS = 64;

/**
 * @brief Modulation source descriptor
 */
struct ModSource {
    const char* name;
    float* valuePtr;
    bool bipolar;  // true = -1 to 1, false = 0 to 1
};

/**
 * @brief Modulation destination descriptor
 */
struct ModDest {
    const char* name;
    Parameter* param;
};

/**
 * @brief Modulation connection
 */
struct ModConnection {
    ModSource* source;
    ModDest* dest;
    float amount;
    bool active;
};

/**
 * @brief Modulation matrix for routing modulation sources to destinations
 */
class ModulationMatrix {
public:
    ModulationMatrix()
        : numSources_(0)
        , numDests_(0)
        , numConnections_(0) {
    }

    /**
     * @brief Add a modulation source
     * @param name Source name
     * @param valuePtr Pointer to source value
     * @param bipolar True if source is bipolar (-1 to 1)
     * @return Source index
     */
    size_t AddSource(const char* name, float* valuePtr, bool bipolar = true) {
        if (numSources_ >= MAX_MOD_SOURCES) return SIZE_MAX;
        sources_[numSources_].name = name;
        sources_[numSources_].valuePtr = valuePtr;
        sources_[numSources_].bipolar = bipolar;
        return numSources_++;
    }

    /**
     * @brief Add a modulation destination
     * @param name Destination name
     * @param param Parameter to modulate
     * @return Destination index
     */
    size_t AddDestination(const char* name, Parameter* param) {
        if (numDests_ >= MAX_PARAMETERS) return SIZE_MAX;
        dests_[numDests_].name = name;
        dests_[numDests_].param = param;
        return numDests_++;
    }

    /**
     * @brief Connect a source to a destination
     * @param sourceIdx Source index
     * @param destIdx Destination index
     * @param amount Modulation amount (-1 to 1)
     * @return Connection index
     */
    size_t Connect(size_t sourceIdx, size_t destIdx, float amount = 1.0f) {
        if (numConnections_ >= MAX_MOD_CONNECTIONS) return SIZE_MAX;
        if (sourceIdx >= numSources_ || destIdx >= numDests_) return SIZE_MAX;

        connections_[numConnections_].source = &sources_[sourceIdx];
        connections_[numConnections_].dest = &dests_[destIdx];
        connections_[numConnections_].amount = amount;
        connections_[numConnections_].active = true;
        return numConnections_++;
    }

    /**
     * @brief Set connection amount
     */
    void SetAmount(size_t connIdx, float amount) {
        if (connIdx < numConnections_) {
            connections_[connIdx].amount = amount;
        }
    }

    /**
     * @brief Process all modulation connections
     */
    void Process() {
        // Reset all destination modulation values
        for (size_t i = 0; i < numDests_; i++) {
            if (dests_[i].param) {
                dests_[i].param->SetModValue(0.0f);
            }
        }

        // Apply all active connections
        for (size_t i = 0; i < numConnections_; i++) {
            ModConnection& conn = connections_[i];
            if (conn.active && conn.source && conn.dest &&
                conn.source->valuePtr && conn.dest->param) {

                float modValue = *conn.source->valuePtr * conn.amount;
                conn.dest->param->SetModValue(
                    conn.dest->param->Get() + modValue
                );
                conn.dest->param->SetModAmount(1.0f);
            }
        }
    }

    /**
     * @brief Get number of sources
     */
    size_t GetNumSources() const { return numSources_; }

    /**
     * @brief Get number of destinations
     */
    size_t GetNumDestinations() const { return numDests_; }

    /**
     * @brief Get source by index
     */
    ModSource* GetSource(size_t idx) {
        return (idx < numSources_) ? &sources_[idx] : nullptr;
    }

    /**
     * @brief Get destination by index
     */
    ModDest* GetDestination(size_t idx) {
        return (idx < numDests_) ? &dests_[idx] : nullptr;
    }

private:
    ModSource sources_[MAX_MOD_SOURCES];
    size_t numSources_;

    ModDest dests_[MAX_PARAMETERS];
    size_t numDests_;

    ModConnection connections_[MAX_MOD_CONNECTIONS];
    size_t numConnections_;
};

} // namespace DaisyVibe

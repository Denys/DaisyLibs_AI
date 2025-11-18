/**
 * @file DaisyVibe.h
 * @brief DaisyVibe Framework - AI-Assisted Audio Development for Daisy Platform
 *
 * DaisyVibe introduces "vibecoding" - using natural language descriptions
 * to generate functional audio code for synthesizers, modules, pedals, and effects.
 *
 * @author DaisyVibe Framework
 * @version 1.0.0
 */

#pragma once

// Core Framework
#include "core/Component.h"
#include "core/AudioEngine.h"
#include "core/SignalFlow.h"
#include "core/Parameter.h"
#include "core/Modulation.h"

// Oscillators
#include "components/oscillators/VibOscillator.h"
#include "components/oscillators/VibWavetable.h"
#include "components/oscillators/VibFM.h"
#include "components/oscillators/VibNoise.h"

// Filters
#include "components/filters/VibFilter.h"
#include "components/filters/VibLadder.h"
#include "components/filters/VibSVF.h"
#include "components/filters/VibComb.h"

// Effects
#include "components/effects/VibReverb.h"
#include "components/effects/VibDelay.h"
#include "components/effects/VibChorus.h"
#include "components/effects/VibDistortion.h"
#include "components/effects/VibPhaser.h"
#include "components/effects/VibFlanger.h"

// Envelopes & Control
#include "components/envelopes/VibADSR.h"
#include "components/envelopes/VibLFO.h"
#include "components/envelopes/VibAR.h"

// Dynamics
#include "components/dynamics/VibCompressor.h"
#include "components/dynamics/VibLimiter.h"
#include "components/dynamics/VibGate.h"

// Utilities
#include "components/utilities/VibMixer.h"
#include "components/utilities/VibCrossfade.h"
#include "components/utilities/VibSampleHold.h"

// Drums
#include "components/drums/VibKick.h"
#include "components/drums/VibSnare.h"
#include "components/drums/VibHiHat.h"

// Physical Modeling
#include "components/physical_modeling/VibString.h"
#include "components/physical_modeling/VibModal.h"

// VibeCoding System
#include "vibecoding/VibeParser.h"
#include "vibecoding/VibeGenerator.h"

namespace DaisyVibe {

/**
 * @brief Framework version information
 */
constexpr const char* VERSION = "1.0.0";
constexpr int VERSION_MAJOR = 1;
constexpr int VERSION_MINOR = 0;
constexpr int VERSION_PATCH = 0;

/**
 * @brief Supported Daisy hardware platforms
 */
enum class Platform {
    Seed,       ///< Daisy Seed development board
    Patch,      ///< Daisy Patch Eurorack module
    Pod,        ///< Daisy Pod compact controller
    Petal,      ///< Daisy Petal guitar pedal
    Field,      ///< Daisy Field advanced controller
    PatchSM,    ///< Daisy Patch SM surface mount
    Versio,     ///< Noise Engineering Versio
    Legio       ///< Noise Engineering Legio
};

/**
 * @brief Development approach modes
 */
enum class DevMode {
    VibeCoding,     ///< Natural language to code generation
    ComponentBased, ///< Visual component assembly
    Traditional     ///< Direct C++ coding with framework utilities
};

/**
 * @brief Initialize the DaisyVibe framework
 * @param platform Target hardware platform
 * @param sampleRate Audio sample rate (default 48000)
 * @param blockSize Audio block size (default 48)
 */
void Init(Platform platform, float sampleRate = 48000.0f, size_t blockSize = 48);

/**
 * @brief Get the current sample rate
 */
float GetSampleRate();

/**
 * @brief Get the current block size
 */
size_t GetBlockSize();

/**
 * @brief Get the current platform
 */
Platform GetPlatform();

} // namespace DaisyVibe

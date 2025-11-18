/**
 * @file VibeParser.h
 * @brief VibeCoding DSL parser for natural language audio descriptions
 *
 * The VibeCoding system allows developers to describe audio behaviors
 * in natural language, which are then parsed and converted to functional code.
 */

#pragma once

#include <cstring>
#include <cstdlib>

namespace DaisyVibe {

/**
 * @brief Maximum tokens in a vibe description
 */
constexpr size_t MAX_VIBE_TOKENS = 64;
constexpr size_t MAX_TOKEN_LENGTH = 32;

/**
 * @brief Vibe component types that can be generated
 */
enum class VibeComponentType {
    Oscillator,
    Filter,
    Effect,
    Envelope,
    Drum,
    Modulator,
    Mixer,
    Unknown
};

/**
 * @brief Parsed vibe description
 */
struct VibeDescription {
    VibeComponentType type;
    char componentName[64];

    // Parameters extracted from natural language
    float frequency;
    float amplitude;
    float cutoff;
    float resonance;
    float attack;
    float decay;
    float sustain;
    float release;
    float rate;
    float depth;
    float mix;
    float feedback;
    float drive;

    // Qualitative descriptors
    bool warm;
    bool bright;
    bool aggressive;
    bool smooth;
    bool punchy;
    bool lush;
    bool fat;
    bool thin;

    // Waveform/mode
    int waveform;
    int filterMode;
    int effectType;

    VibeDescription() {
        Reset();
    }

    void Reset() {
        type = VibeComponentType::Unknown;
        componentName[0] = '\0';
        frequency = 440.0f;
        amplitude = 0.8f;
        cutoff = 1000.0f;
        resonance = 0.0f;
        attack = 0.01f;
        decay = 0.1f;
        sustain = 0.7f;
        release = 0.3f;
        rate = 1.0f;
        depth = 0.5f;
        mix = 0.5f;
        feedback = 0.5f;
        drive = 1.0f;
        warm = false;
        bright = false;
        aggressive = false;
        smooth = false;
        punchy = false;
        lush = false;
        fat = false;
        thin = false;
        waveform = 0;
        filterMode = 0;
        effectType = 0;
    }
};

/**
 * @brief Parser for VibeCoding natural language descriptions
 *
 * Parses natural language descriptions of audio components and
 * extracts parameters for code generation.
 *
 * Example descriptions:
 * - "A warm saw oscillator at 440Hz with slight detune"
 * - "Resonant lowpass filter with cutoff at 1kHz"
 * - "Lush hall reverb with long decay"
 * - "Punchy 808 kick with deep bass"
 */
class VibeParser {
public:
    /**
     * @brief Parse a natural language description
     * @param description The natural language description
     * @param result Parsed result structure
     * @return true if parsing succeeded
     */
    static bool Parse(const char* description, VibeDescription& result) {
        result.Reset();

        // Tokenize the description
        char tokens[MAX_VIBE_TOKENS][MAX_TOKEN_LENGTH];
        size_t numTokens = Tokenize(description, tokens);

        // Identify component type
        result.type = IdentifyComponentType(tokens, numTokens);

        // Extract parameters based on type
        switch (result.type) {
            case VibeComponentType::Oscillator:
                ParseOscillator(tokens, numTokens, result);
                break;
            case VibeComponentType::Filter:
                ParseFilter(tokens, numTokens, result);
                break;
            case VibeComponentType::Effect:
                ParseEffect(tokens, numTokens, result);
                break;
            case VibeComponentType::Envelope:
                ParseEnvelope(tokens, numTokens, result);
                break;
            case VibeComponentType::Drum:
                ParseDrum(tokens, numTokens, result);
                break;
            case VibeComponentType::Modulator:
                ParseModulator(tokens, numTokens, result);
                break;
            default:
                return false;
        }

        // Apply qualitative modifiers
        ApplyQualitativeModifiers(result);

        return true;
    }

private:
    /**
     * @brief Tokenize description into words
     */
    static size_t Tokenize(const char* desc, char tokens[][MAX_TOKEN_LENGTH]) {
        size_t numTokens = 0;
        size_t tokenLen = 0;

        while (*desc && numTokens < MAX_VIBE_TOKENS) {
            if (*desc == ' ' || *desc == '\t' || *desc == '\n' || *desc == ',') {
                if (tokenLen > 0) {
                    tokens[numTokens][tokenLen] = '\0';
                    numTokens++;
                    tokenLen = 0;
                }
            } else if (tokenLen < MAX_TOKEN_LENGTH - 1) {
                // Convert to lowercase
                tokens[numTokens][tokenLen] = (*desc >= 'A' && *desc <= 'Z')
                    ? (*desc + 32) : *desc;
                tokenLen++;
            }
            desc++;
        }

        if (tokenLen > 0) {
            tokens[numTokens][tokenLen] = '\0';
            numTokens++;
        }

        return numTokens;
    }

    /**
     * @brief Check if token matches a keyword
     */
    static bool TokenMatches(const char* token, const char* keyword) {
        return strcmp(token, keyword) == 0;
    }

    /**
     * @brief Check if any token matches
     */
    static bool HasToken(char tokens[][MAX_TOKEN_LENGTH], size_t numTokens, const char* keyword) {
        for (size_t i = 0; i < numTokens; i++) {
            if (TokenMatches(tokens[i], keyword)) return true;
        }
        return false;
    }

    /**
     * @brief Get numeric value after a keyword
     */
    static float GetValueAfter(char tokens[][MAX_TOKEN_LENGTH], size_t numTokens,
                               const char* keyword, float defaultVal) {
        for (size_t i = 0; i < numTokens - 1; i++) {
            if (TokenMatches(tokens[i], keyword) ||
                TokenMatches(tokens[i], "at") ||
                TokenMatches(tokens[i], "of")) {
                // Parse next token as number
                char* end;
                float val = strtof(tokens[i + 1], &end);
                if (end != tokens[i + 1]) {
                    // Check for units
                    if (strstr(tokens[i + 1], "khz") || strstr(tokens[i + 1], "k")) {
                        val *= 1000.0f;
                    }
                    if (strstr(tokens[i + 1], "ms")) {
                        val /= 1000.0f;
                    }
                    return val;
                }
            }
        }
        return defaultVal;
    }

    /**
     * @brief Identify the type of component from description
     */
    static VibeComponentType IdentifyComponentType(char tokens[][MAX_TOKEN_LENGTH], size_t numTokens) {
        // Check for oscillator keywords
        if (HasToken(tokens, numTokens, "oscillator") ||
            HasToken(tokens, numTokens, "osc") ||
            HasToken(tokens, numTokens, "vco") ||
            HasToken(tokens, numTokens, "saw") ||
            HasToken(tokens, numTokens, "sine") ||
            HasToken(tokens, numTokens, "square") ||
            HasToken(tokens, numTokens, "triangle")) {
            return VibeComponentType::Oscillator;
        }

        // Check for filter keywords
        if (HasToken(tokens, numTokens, "filter") ||
            HasToken(tokens, numTokens, "lowpass") ||
            HasToken(tokens, numTokens, "highpass") ||
            HasToken(tokens, numTokens, "bandpass") ||
            HasToken(tokens, numTokens, "vcf") ||
            HasToken(tokens, numTokens, "lpf") ||
            HasToken(tokens, numTokens, "hpf")) {
            return VibeComponentType::Filter;
        }

        // Check for effect keywords
        if (HasToken(tokens, numTokens, "reverb") ||
            HasToken(tokens, numTokens, "delay") ||
            HasToken(tokens, numTokens, "chorus") ||
            HasToken(tokens, numTokens, "distortion") ||
            HasToken(tokens, numTokens, "overdrive") ||
            HasToken(tokens, numTokens, "fuzz") ||
            HasToken(tokens, numTokens, "phaser") ||
            HasToken(tokens, numTokens, "flanger")) {
            return VibeComponentType::Effect;
        }

        // Check for envelope keywords
        if (HasToken(tokens, numTokens, "envelope") ||
            HasToken(tokens, numTokens, "adsr") ||
            HasToken(tokens, numTokens, "eg")) {
            return VibeComponentType::Envelope;
        }

        // Check for drum keywords
        if (HasToken(tokens, numTokens, "kick") ||
            HasToken(tokens, numTokens, "snare") ||
            HasToken(tokens, numTokens, "hihat") ||
            HasToken(tokens, numTokens, "hat") ||
            HasToken(tokens, numTokens, "drum") ||
            HasToken(tokens, numTokens, "808") ||
            HasToken(tokens, numTokens, "909")) {
            return VibeComponentType::Drum;
        }

        // Check for modulator keywords
        if (HasToken(tokens, numTokens, "lfo") ||
            HasToken(tokens, numTokens, "modulator") ||
            HasToken(tokens, numTokens, "vibrato") ||
            HasToken(tokens, numTokens, "tremolo")) {
            return VibeComponentType::Modulator;
        }

        return VibeComponentType::Unknown;
    }

    /**
     * @brief Parse oscillator-specific parameters
     */
    static void ParseOscillator(char tokens[][MAX_TOKEN_LENGTH], size_t numTokens,
                                VibeDescription& result) {
        strcpy(result.componentName, "VibOscillator");

        // Determine waveform
        if (HasToken(tokens, numTokens, "saw") ||
            HasToken(tokens, numTokens, "sawtooth")) {
            result.waveform = 2; // Saw
        } else if (HasToken(tokens, numTokens, "square")) {
            result.waveform = 3; // Square
        } else if (HasToken(tokens, numTokens, "triangle") ||
                   HasToken(tokens, numTokens, "tri")) {
            result.waveform = 1; // Triangle
        } else if (HasToken(tokens, numTokens, "pulse") ||
                   HasToken(tokens, numTokens, "pwm")) {
            result.waveform = 4; // Pulse
        } else {
            result.waveform = 0; // Sine
        }

        // Extract frequency
        result.frequency = GetValueAfter(tokens, numTokens, "hz", 440.0f);
        if (result.frequency < 20.0f) result.frequency = 440.0f;

        // Check for qualitative descriptors
        result.warm = HasToken(tokens, numTokens, "warm");
        result.bright = HasToken(tokens, numTokens, "bright");
        result.fat = HasToken(tokens, numTokens, "fat") || HasToken(tokens, numTokens, "thick");
        result.thin = HasToken(tokens, numTokens, "thin");
    }

    /**
     * @brief Parse filter-specific parameters
     */
    static void ParseFilter(char tokens[][MAX_TOKEN_LENGTH], size_t numTokens,
                            VibeDescription& result) {
        strcpy(result.componentName, "VibFilter");

        // Determine filter mode
        if (HasToken(tokens, numTokens, "highpass") ||
            HasToken(tokens, numTokens, "hpf")) {
            result.filterMode = 1; // Highpass
        } else if (HasToken(tokens, numTokens, "bandpass") ||
                   HasToken(tokens, numTokens, "bpf")) {
            result.filterMode = 2; // Bandpass
        } else if (HasToken(tokens, numTokens, "notch")) {
            result.filterMode = 3; // Notch
        } else {
            result.filterMode = 0; // Lowpass
        }

        // Extract cutoff frequency
        result.cutoff = GetValueAfter(tokens, numTokens, "cutoff", 1000.0f);
        if (result.cutoff < 20.0f) {
            result.cutoff = GetValueAfter(tokens, numTokens, "at", 1000.0f);
        }

        // Check for resonance descriptors
        if (HasToken(tokens, numTokens, "resonant") ||
            HasToken(tokens, numTokens, "resonance")) {
            result.resonance = GetValueAfter(tokens, numTokens, "resonance", 0.7f);
            if (result.resonance < 0.1f) result.resonance = 0.7f;
        }

        result.aggressive = HasToken(tokens, numTokens, "aggressive") ||
                           HasToken(tokens, numTokens, "acid");
        result.smooth = HasToken(tokens, numTokens, "smooth") ||
                       HasToken(tokens, numTokens, "creamy");
    }

    /**
     * @brief Parse effect-specific parameters
     */
    static void ParseEffect(char tokens[][MAX_TOKEN_LENGTH], size_t numTokens,
                            VibeDescription& result) {
        // Determine effect type
        if (HasToken(tokens, numTokens, "reverb")) {
            strcpy(result.componentName, "VibReverb");
            result.effectType = 0;

            // Reverb size
            if (HasToken(tokens, numTokens, "hall") ||
                HasToken(tokens, numTokens, "large")) {
                result.mix = 0.4f;
                result.decay = 0.85f;
            } else if (HasToken(tokens, numTokens, "room") ||
                       HasToken(tokens, numTokens, "small")) {
                result.mix = 0.25f;
                result.decay = 0.5f;
            } else if (HasToken(tokens, numTokens, "plate")) {
                result.mix = 0.35f;
                result.decay = 0.7f;
            }

            result.lush = HasToken(tokens, numTokens, "lush") ||
                         HasToken(tokens, numTokens, "shimmer");

        } else if (HasToken(tokens, numTokens, "delay")) {
            strcpy(result.componentName, "VibDelay");
            result.effectType = 1;

            // Delay time
            if (HasToken(tokens, numTokens, "short")) {
                result.rate = 0.1f; // Time in seconds
            } else if (HasToken(tokens, numTokens, "long")) {
                result.rate = 0.5f;
            }

            result.feedback = GetValueAfter(tokens, numTokens, "feedback", 0.5f);

        } else if (HasToken(tokens, numTokens, "distortion") ||
                   HasToken(tokens, numTokens, "overdrive") ||
                   HasToken(tokens, numTokens, "fuzz")) {
            strcpy(result.componentName, "VibDistortion");
            result.effectType = 2;

            result.aggressive = HasToken(tokens, numTokens, "aggressive") ||
                               HasToken(tokens, numTokens, "heavy");
            result.warm = HasToken(tokens, numTokens, "warm") ||
                         HasToken(tokens, numTokens, "tube");

            if (HasToken(tokens, numTokens, "fuzz")) {
                result.drive = 50.0f;
            } else if (HasToken(tokens, numTokens, "overdrive")) {
                result.drive = 20.0f;
            } else {
                result.drive = 30.0f;
            }
        }
    }

    /**
     * @brief Parse envelope-specific parameters
     */
    static void ParseEnvelope(char tokens[][MAX_TOKEN_LENGTH], size_t numTokens,
                              VibeDescription& result) {
        strcpy(result.componentName, "VibADSR");

        // Envelope character
        if (HasToken(tokens, numTokens, "plucky") ||
            HasToken(tokens, numTokens, "pluck")) {
            result.attack = 0.001f;
            result.decay = 0.15f;
            result.sustain = 0.0f;
            result.release = 0.1f;
        } else if (HasToken(tokens, numTokens, "pad") ||
                   HasToken(tokens, numTokens, "slow")) {
            result.attack = 0.5f;
            result.decay = 0.3f;
            result.sustain = 0.8f;
            result.release = 1.0f;
        } else if (HasToken(tokens, numTokens, "punchy") ||
                   HasToken(tokens, numTokens, "percussive")) {
            result.attack = 0.001f;
            result.decay = 0.3f;
            result.sustain = 0.0f;
            result.release = 0.3f;
        }

        result.punchy = HasToken(tokens, numTokens, "punchy");
        result.smooth = HasToken(tokens, numTokens, "smooth");
    }

    /**
     * @brief Parse drum-specific parameters
     */
    static void ParseDrum(char tokens[][MAX_TOKEN_LENGTH], size_t numTokens,
                          VibeDescription& result) {
        if (HasToken(tokens, numTokens, "kick")) {
            strcpy(result.componentName, "VibKick");

            // Kick style
            if (HasToken(tokens, numTokens, "808")) {
                result.frequency = 45.0f;
                result.decay = 1.0f;
            } else if (HasToken(tokens, numTokens, "909")) {
                result.frequency = 60.0f;
                result.decay = 0.4f;
            } else {
                result.frequency = 50.0f;
                result.decay = 0.5f;
            }

            if (HasToken(tokens, numTokens, "deep")) {
                result.frequency *= 0.8f;
            }
            if (HasToken(tokens, numTokens, "punchy")) {
                result.attack = 0.001f;
            }
        }

        result.punchy = HasToken(tokens, numTokens, "punchy");
        result.fat = HasToken(tokens, numTokens, "fat") || HasToken(tokens, numTokens, "deep");
    }

    /**
     * @brief Parse modulator-specific parameters
     */
    static void ParseModulator(char tokens[][MAX_TOKEN_LENGTH], size_t numTokens,
                               VibeDescription& result) {
        strcpy(result.componentName, "VibLFO");

        // LFO rate
        if (HasToken(tokens, numTokens, "slow")) {
            result.rate = 0.5f;
        } else if (HasToken(tokens, numTokens, "fast")) {
            result.rate = 8.0f;
        } else {
            result.rate = GetValueAfter(tokens, numTokens, "hz", 2.0f);
        }

        // Waveform
        if (HasToken(tokens, numTokens, "random") ||
            HasToken(tokens, numTokens, "sample")) {
            result.waveform = 5; // Sample & Hold
        } else if (HasToken(tokens, numTokens, "triangle")) {
            result.waveform = 1;
        } else if (HasToken(tokens, numTokens, "square")) {
            result.waveform = 4;
        } else {
            result.waveform = 0; // Sine
        }

        result.depth = GetValueAfter(tokens, numTokens, "depth", 0.5f);
    }

    /**
     * @brief Apply qualitative modifiers to parameters
     */
    static void ApplyQualitativeModifiers(VibeDescription& result) {
        // Warm = lower cutoff, softer
        if (result.warm) {
            result.cutoff *= 0.7f;
            result.drive *= 0.8f;
        }

        // Bright = higher cutoff
        if (result.bright) {
            result.cutoff *= 1.5f;
        }

        // Aggressive = higher resonance and drive
        if (result.aggressive) {
            result.resonance = fminf(result.resonance + 0.3f, 1.0f);
            result.drive *= 1.5f;
        }

        // Smooth = lower resonance
        if (result.smooth) {
            result.resonance *= 0.5f;
        }

        // Lush = more mix, longer decay
        if (result.lush) {
            result.mix = fminf(result.mix + 0.15f, 1.0f);
            result.decay = fminf(result.decay + 0.1f, 0.99f);
        }

        // Fat = boost low frequencies, more drive
        if (result.fat) {
            result.frequency *= 0.9f;
            result.drive *= 1.2f;
        }

        // Thin = opposite
        if (result.thin) {
            result.cutoff *= 1.3f;
        }
    }
};

} // namespace DaisyVibe

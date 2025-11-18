/**
 * @file fm_synth.cpp
 * @brief FM Synthesizer using traditional C++ with DaisyVibe utilities
 *
 * Demonstrates the traditional coding approach while still
 * leveraging DaisyVibe's utility functions and parameter system.
 */

#include "daisy_seed.h"
#include "daisyvibe/DaisyVibe.h"

using namespace daisy;
using namespace DaisyVibe;

// Hardware
DaisySeed hw;

// FM synthesis parameters
Parameter carrierFreq;
Parameter modulatorRatio;
Parameter modulatorIndex;
Parameter feedback;
Parameter attack;
Parameter decay;
Parameter sustain;
Parameter release;

// Oscillator state
float carrierPhase = 0.0f;
float modulatorPhase = 0.0f;
float feedbackSample = 0.0f;

// Envelope state
float envValue = 0.0f;
bool envGate = false;
int envStage = 0; // 0=idle, 1=attack, 2=decay, 3=sustain, 4=release

// Sample rate
float sampleRate = 48000.0f;

// Simple envelope processor
float ProcessEnvelope() {
    float rate;

    switch (envStage) {
        case 1: // Attack
            rate = 1.0f / (attack.Get() * sampleRate);
            envValue += rate;
            if (envValue >= 1.0f) {
                envValue = 1.0f;
                envStage = 2;
            }
            break;

        case 2: // Decay
            rate = 1.0f / (decay.Get() * sampleRate);
            envValue -= rate * (1.0f - sustain.Get());
            if (envValue <= sustain.Get()) {
                envValue = sustain.Get();
                envStage = 3;
            }
            break;

        case 3: // Sustain
            envValue = sustain.Get();
            break;

        case 4: // Release
            rate = 1.0f / (release.Get() * sampleRate);
            envValue -= rate;
            if (envValue <= 0.0f) {
                envValue = 0.0f;
                envStage = 0;
            }
            break;

        default:
            envValue = 0.0f;
            break;
    }

    return envValue;
}

void GateOn() {
    envStage = 1;
    envGate = true;
}

void GateOff() {
    if (envStage != 0) {
        envStage = 4;
    }
    envGate = false;
}

void AudioCallback(AudioHandle::InputBuffer in,
                   AudioHandle::OutputBuffer out,
                   size_t size) {
    // Read controls
    hw.ProcessAnalogControls();

    // Map knobs to parameters (example mapping)
    // carrierFreq.SetNormalized(hw.GetKnobValue(0));
    // modulatorRatio.SetNormalized(hw.GetKnobValue(1));
    // modulatorIndex.SetNormalized(hw.GetKnobValue(2));

    for (size_t i = 0; i < size; i++) {
        // Get smoothed parameter values
        float freq = carrierFreq.GetSmoothed();
        float ratio = modulatorRatio.Get();
        float index = modulatorIndex.Get();
        float fb = feedback.Get();

        // Calculate modulator frequency
        float modFreq = freq * ratio;

        // Phase increments
        float carrierInc = freq / sampleRate;
        float modInc = modFreq / sampleRate;

        // Modulator with feedback
        float modPhaseWithFB = modulatorPhase + feedbackSample * fb;
        float modulator = sinf(modPhaseWithFB * 6.28318530718f);
        feedbackSample = modulator;

        // Carrier with FM
        float fmAmount = modulator * index;
        float carrier = sinf((carrierPhase + fmAmount) * 6.28318530718f);

        // Apply envelope
        float env = ProcessEnvelope();
        float output = carrier * env * 0.5f;

        // Update phases
        carrierPhase += carrierInc;
        if (carrierPhase >= 1.0f) carrierPhase -= 1.0f;

        modulatorPhase += modInc;
        if (modulatorPhase >= 1.0f) modulatorPhase -= 1.0f;

        // Output
        out[0][i] = output;
        out[1][i] = output;
    }
}

int main(void) {
    // Initialize hardware
    hw.Init();
    hw.SetAudioBlockSize(48);
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);

    sampleRate = hw.AudioSampleRate();

    // Initialize parameters using DaisyVibe Parameter class
    carrierFreq.Init("Carrier", 20.0f, 2000.0f, 220.0f, ParamScale::Exponential);
    carrierFreq.SetSmoothing(0.01f);

    modulatorRatio.Init("Ratio", 0.5f, 8.0f, 2.0f);
    modulatorIndex.Init("Index", 0.0f, 10.0f, 3.0f);
    feedback.Init("Feedback", 0.0f, 1.0f, 0.0f);

    attack.Init("Attack", 0.001f, 2.0f, 0.01f, ParamScale::Exponential);
    decay.Init("Decay", 0.001f, 2.0f, 0.2f, ParamScale::Exponential);
    sustain.Init("Sustain", 0.0f, 1.0f, 0.5f);
    release.Init("Release", 0.001f, 5.0f, 0.5f, ParamScale::Exponential);

    // Start audio
    hw.StartAudio(AudioCallback);

    // Test note
    GateOn();

    // Main loop
    uint32_t lastTrigger = 0;
    while (1) {
        // Simple sequencer for testing
        uint32_t now = System::GetNow();
        if (now - lastTrigger > 500) { // Every 500ms
            if (envGate) {
                GateOff();
            } else {
                // Change frequency randomly for interest
                float newFreq = 110.0f * powf(2.0f, (rand() % 24) / 12.0f);
                carrierFreq.SetValue(newFreq);
                GateOn();
            }
            lastTrigger = now;
        }
    }
}

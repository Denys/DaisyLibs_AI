/**
 * @file effects_chain.cpp
 * @brief Audio effects processing chain using DaisyVibe components
 *
 * Demonstrates building a complete effects unit with
 * distortion, filter, delay, and reverb.
 */

#include "daisy_seed.h"
#include "daisyvibe/DaisyVibe.h"

using namespace daisy;
using namespace DaisyVibe;

// Hardware
DaisySeed hw;

// Effects components
VibDistortion drive;
VibFilter tone;
VibLFO modLFO;
VibDelay delay;
VibReverb reverb;

// Mixer for parallel processing
VibMixer mixer;

// Control parameters
float inputGain = 1.0f;
float outputGain = 0.8f;
bool driveEnabled = true;
bool delayEnabled = true;
bool reverbEnabled = true;

void AudioCallback(AudioHandle::InputBuffer in,
                   AudioHandle::OutputBuffer out,
                   size_t size) {
    hw.ProcessAnalogControls();

    // Read controls and update parameters
    // Example: Map ADC inputs to effect parameters
    // float knob1 = hw.adc.GetFloat(0);
    // drive.SetDrive(1.0f + knob1 * 49.0f);

    // Update modulation
    float lfoVal = modLFO.ProcessSample();

    // Modulate delay time slightly for chorus effect
    float baseDelay = delay.GetTimeParam()->Get();
    float modDelay = baseDelay + (lfoVal * 0.002f);
    delay.SetTime(modDelay);

    // Process audio
    for (size_t i = 0; i < size; i++) {
        float inL = in[0][i] * inputGain;
        float inR = in[1][i] * inputGain;

        // Mono sum for drive
        float mono = (inL + inR) * 0.5f;

        // Drive stage
        float driven = mono;
        if (driveEnabled) {
            driven = drive.ApplyDistortion(mono * drive.GetDriveParam()->Get());
            // Compensate gain
            driven *= 0.5f;
        }

        // Tone filter
        float filtered = tone.ProcessSample(driven);

        // Back to stereo with slight spread
        float outL = filtered;
        float outR = filtered;

        // Store for block processing
        out[0][i] = outL;
        out[1][i] = outR;
    }

    // Block-based effects
    float* outs[2] = {out[0], out[1]};

    // Delay
    if (delayEnabled) {
        delay.Process(outs, outs, size);
    }

    // Reverb
    if (reverbEnabled) {
        reverb.Process(outs, outs, size);
    }

    // Output gain
    for (size_t i = 0; i < size; i++) {
        out[0][i] = SignalFlow::SoftClip(out[0][i] * outputGain);
        out[1][i] = SignalFlow::SoftClip(out[1][i] * outputGain);
    }
}

int main(void) {
    // Initialize hardware
    hw.Init();
    hw.SetAudioBlockSize(48);
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);

    float sampleRate = hw.AudioSampleRate();
    size_t blockSize = hw.AudioBlockSize();

    // Initialize drive
    drive.Init(sampleRate, blockSize);
    drive.SetType(DistortionType::Tube);
    drive.SetDrive(15.0f);
    drive.SetTone(0.6f);
    drive.SetMix(1.0f);
    drive.SetOutput(0.7f);

    // Initialize tone filter
    tone.Init(sampleRate, blockSize);
    tone.SetFilterType(FilterType::Lowpass);
    tone.SetCutoff(4000.0f);
    tone.SetResonance(0.0f);

    // Initialize modulation LFO
    modLFO.Init(sampleRate, blockSize);
    modLFO.SetShape(LFOShape::Triangle);
    modLFO.SetRate(0.8f);
    modLFO.SetDepth(1.0f);

    // Initialize delay
    delay.Init(sampleRate, blockSize);
    delay.SetTime(0.35f);
    delay.SetFeedback(0.4f);
    delay.SetMix(0.35f);
    delay.SetTone(3500.0f);
    delay.SetPingPong(true);

    // Initialize reverb
    reverb.Init(sampleRate, blockSize);
    reverb.SetMix(0.25f);
    reverb.SetDecay(0.65f);
    reverb.SetDamping(0.45f);
    reverb.SetSize(1.0f);

    // Start audio
    hw.StartAudio(AudioCallback);

    // Main loop
    while (1) {
        // Add UI handling, MIDI, etc.

        // Example: Toggle effects with buttons
        // if (hw.GetSwitch(0).RisingEdge()) driveEnabled = !driveEnabled;
        // if (hw.GetSwitch(1).RisingEdge()) delayEnabled = !delayEnabled;
        // if (hw.GetSwitch(2).RisingEdge()) reverbEnabled = !reverbEnabled;
    }
}

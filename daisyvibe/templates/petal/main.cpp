/**
 * @file main.cpp
 * @brief DaisyVibe project template for Daisy Petal (Guitar Pedal)
 *
 * Daisy Petal features:
 * - Stereo audio I/O
 * - 6 knobs
 * - 7 footswitches
 * - 8 LEDs
 * - Expression pedal input
 */

#include "daisy_petal.h"
#include "daisyvibe/DaisyVibe.h"

using namespace daisy;
using namespace DaisyVibe;

// Hardware
DaisyPetal petal;

// Effects chain
VibDistortion drive;
VibFilter toneFilter;
VibDelay delay;
VibReverb reverb;

// Bypass states
bool driveEnabled = true;
bool delayEnabled = true;
bool reverbEnabled = true;

void AudioCallback(AudioHandle::InputBuffer in,
                   AudioHandle::OutputBuffer out,
                   size_t size) {
    petal.ProcessAnalogControls();
    petal.ProcessDigitalControls();

    // Read knobs
    float knob1 = petal.knob[0].Value(); // Drive amount
    float knob2 = petal.knob[1].Value(); // Tone
    float knob3 = petal.knob[2].Value(); // Delay time
    float knob4 = petal.knob[3].Value(); // Delay feedback
    float knob5 = petal.knob[4].Value(); // Reverb mix
    float knob6 = petal.knob[5].Value(); // Master level

    // Check footswitches for bypass
    if (petal.switches[0].RisingEdge()) driveEnabled = !driveEnabled;
    if (petal.switches[1].RisingEdge()) delayEnabled = !delayEnabled;
    if (petal.switches[2].RisingEdge()) reverbEnabled = !reverbEnabled;

    // Update LEDs
    petal.SetRingLed(static_cast<DaisyPetal::RingLed>(0),
                    driveEnabled ? 1.0f : 0.0f, 0.0f, 0.0f);
    petal.SetRingLed(static_cast<DaisyPetal::RingLed>(1),
                    0.0f, delayEnabled ? 1.0f : 0.0f, 0.0f);
    petal.SetRingLed(static_cast<DaisyPetal::RingLed>(2),
                    0.0f, 0.0f, reverbEnabled ? 1.0f : 0.0f);

    // Update parameters
    drive.SetDrive(1.0f + knob1 * 49.0f);
    drive.SetTone(knob2);
    delay.SetTime(0.01f + knob3 * 0.99f);
    delay.SetFeedback(knob4 * 0.9f);
    reverb.SetMix(knob5);

    // Process audio
    for (size_t i = 0; i < size; i++) {
        float inL = in[0][i];
        float inR = in[1][i];

        // Drive (mono sum for drive, then split back)
        float mono = (inL + inR) * 0.5f;
        if (driveEnabled) {
            mono = drive.ApplyDistortion(mono * drive.GetDriveParam()->Get());
        }

        // Tone filter
        float filtered = toneFilter.ProcessSample(mono);

        // Stereo output
        float outL = filtered;
        float outR = filtered;

        out[0][i] = outL;
        out[1][i] = outR;
    }

    // Block-based effects
    float* outs[2] = {out[0], out[1]};

    if (delayEnabled) {
        delay.Process(outs, outs, size);
    }

    if (reverbEnabled) {
        reverb.Process(outs, outs, size);
    }

    // Apply master level
    for (size_t i = 0; i < size; i++) {
        out[0][i] *= knob6;
        out[1][i] *= knob6;
    }

    petal.UpdateLeds();
}

int main(void) {
    // Initialize hardware
    petal.Init();
    petal.SetAudioBlockSize(48);

    float sampleRate = petal.AudioSampleRate();
    size_t blockSize = petal.AudioBlockSize();

    // Initialize effects
    drive.Init(sampleRate, blockSize);
    drive.SetType(DistortionType::Tube);
    drive.SetDrive(10.0f);
    drive.SetMix(1.0f);

    toneFilter.Init(sampleRate, blockSize);
    toneFilter.SetFilterType(FilterType::Lowpass);
    toneFilter.SetCutoff(5000.0f);
    toneFilter.SetResonance(0.0f);

    delay.Init(sampleRate, blockSize);
    delay.SetTime(0.3f);
    delay.SetFeedback(0.4f);
    delay.SetMix(0.3f);

    reverb.Init(sampleRate, blockSize);
    reverb.SetMix(0.2f);
    reverb.SetDecay(0.6f);
    reverb.SetDamping(0.5f);

    // Start audio
    petal.StartAudio(AudioCallback);

    // Main loop
    while (1) {
        // Can add tap tempo, MIDI handling, etc.
    }
}

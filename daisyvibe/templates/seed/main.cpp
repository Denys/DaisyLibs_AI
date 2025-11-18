/**
 * @file main.cpp
 * @brief DaisyVibe project template for Daisy Seed
 *
 * This template demonstrates the three development approaches:
 * 1. VibeCoding - Natural language descriptions
 * 2. Component-based - Modular assembly
 * 3. Traditional - Direct C++ coding
 */

#include "daisy_seed.h"
#include "daisyvibe/DaisyVibe.h"

using namespace daisy;
using namespace DaisyVibe;

// Hardware
DaisySeed hw;

// Audio Engine
AudioEngine engine;

// Components - choose your development approach
// ============================================

// Approach 1: VibeCoding (define in natural language)
// The VibeParser will interpret these descriptions
/*
 * "warm saw oscillator at 440Hz"
 * "resonant lowpass filter with cutoff at 1kHz"
 * "lush hall reverb with long decay"
 */

// Approach 2: Component-based (modular assembly)
VibOscillator osc;
VibFilter filter;
VibADSR ampEnv;
VibLFO lfo;
VibReverb reverb;

// Modulation matrix
ModulationMatrix modMatrix;

// Control values
float knob1, knob2, knob3, knob4;
bool gate;

void AudioCallback(AudioHandle::InputBuffer in,
                   AudioHandle::OutputBuffer out,
                   size_t size) {
    // Read controls at control rate
    hw.ProcessAnalogControls();

    // Get control values (map to your hardware)
    // knob1 = hw.GetKnobValue(0);

    // Update modulation
    modMatrix.Process();

    // Process audio
    for (size_t i = 0; i < size; i++) {
        // Get LFO value for modulation
        float lfoVal = lfo.ProcessSample();

        // Modulate filter cutoff with LFO
        filter.GetCutoffParam()->SetModValue(lfoVal);
        filter.GetCutoffParam()->SetModAmount(0.3f);

        // Generate oscillator
        float oscOut = osc.ProcessSample(0.0f);

        // Apply envelope
        float envVal = ampEnv.ProcessSample();
        oscOut *= envVal;

        // Filter the signal
        float filtered = filter.ProcessSample(oscOut);

        // Output (mono to stereo)
        out[0][i] = filtered;
        out[1][i] = filtered;
    }

    // Apply reverb (processes in blocks)
    float* outs[2] = {out[0], out[1]};
    reverb.Process(outs, outs, size);
}

int main(void) {
    // Initialize hardware
    hw.Init();
    hw.SetAudioBlockSize(48);
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);

    float sampleRate = hw.AudioSampleRate();
    size_t blockSize = hw.AudioBlockSize();

    // Initialize audio engine
    engine.Init(sampleRate, blockSize);

    // Initialize components
    osc.Init(sampleRate, blockSize);
    osc.SetWaveform(Waveform::Saw);
    osc.SetFrequency(220.0f);
    osc.SetAmplitude(0.8f);

    filter.Init(sampleRate, blockSize);
    filter.SetFilterType(FilterType::Lowpass);
    filter.SetCutoff(1000.0f);
    filter.SetResonance(0.3f);

    ampEnv.Init(sampleRate, blockSize);
    ampEnv.SetAttack(0.01f);
    ampEnv.SetDecay(0.2f);
    ampEnv.SetSustain(0.5f);
    ampEnv.SetRelease(0.5f);

    lfo.Init(sampleRate, blockSize);
    lfo.SetShape(LFOShape::Sine);
    lfo.SetRate(2.0f);
    lfo.SetDepth(0.5f);

    reverb.Init(sampleRate, blockSize);
    reverb.SetMix(0.25f);
    reverb.SetDecay(0.7f);

    // Start audio
    hw.StartAudio(AudioCallback);

    // Main loop
    while (1) {
        // Update display, handle MIDI, etc.

        // Example: Trigger envelope on button press
        // if (hw.GetSwitch(0).RisingEdge()) {
        //     ampEnv.Gate(true);
        // } else if (hw.GetSwitch(0).FallingEdge()) {
        //     ampEnv.Gate(false);
        // }
    }
}

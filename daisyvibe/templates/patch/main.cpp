/**
 * @file main.cpp
 * @brief DaisyVibe project template for Daisy Patch (Eurorack)
 *
 * Daisy Patch features:
 * - 4 audio inputs/outputs
 * - 4 CV inputs
 * - 2 gate inputs
 * - 4 knobs
 * - OLED display
 * - MIDI
 */

#include "daisy_patch.h"
#include "daisyvibe/DaisyVibe.h"

using namespace daisy;
using namespace DaisyVibe;

// Hardware
DaisyPatch patch;

// Components
VibOscillator osc1;
VibOscillator osc2;
VibFilter filter;
VibADSR ampEnv;
VibADSR filterEnv;
VibMixer mixer;

// State
float voct = 0.0f;
bool gateState = false;

void AudioCallback(AudioHandle::InputBuffer in,
                   AudioHandle::OutputBuffer out,
                   size_t size) {
    patch.ProcessAnalogControls();
    patch.ProcessDigitalControls();

    // Read CV inputs
    float cv1 = patch.GetKnobValue(DaisyPatch::CTRL_1); // Cutoff
    float cv2 = patch.GetKnobValue(DaisyPatch::CTRL_2); // Resonance
    float cv3 = patch.GetKnobValue(DaisyPatch::CTRL_3); // Osc Mix
    float cv4 = patch.GetKnobValue(DaisyPatch::CTRL_4); // Env Amount

    // Read V/Oct input (CV_1)
    // voct = patch.controls[DaisyPatch::CV_1].Value();

    // Read gate input
    // bool newGate = patch.gate_input[0].State();
    // if (newGate && !gateState) {
    //     ampEnv.Gate(true);
    //     filterEnv.Gate(true);
    // } else if (!newGate && gateState) {
    //     ampEnv.Gate(false);
    //     filterEnv.Gate(false);
    // }
    // gateState = newGate;

    // Update filter parameters from knobs
    filter.SetCutoff(20.0f + cv1 * 15000.0f);
    filter.SetResonance(cv2);

    // Calculate frequency from V/Oct
    float freq = SignalFlow::VOctToFreq(voct);
    osc1.SetFrequency(freq);
    osc2.SetFrequency(freq * 1.005f); // Slight detune

    for (size_t i = 0; i < size; i++) {
        // Get envelope values
        float ampEnvVal = ampEnv.ProcessSample();
        float filterEnvVal = filterEnv.ProcessSample();

        // Modulate filter with envelope
        float envMod = filterEnvVal * cv4 * 10000.0f;
        filter.GetCutoffParam()->SetModValue(envMod);

        // Mix oscillators
        float osc1Out = osc1.ProcessSample(0.0f);
        float osc2Out = osc2.ProcessSample(0.0f);
        float mixed = SignalFlow::Mix(osc1Out, osc2Out, cv3);

        // Filter
        float filtered = filter.ProcessSample(mixed);

        // Apply amplitude envelope
        float output = filtered * ampEnvVal;

        // Output to all 4 channels
        out[0][i] = output;
        out[1][i] = output;
        out[2][i] = output;
        out[3][i] = output;
    }
}

void UpdateDisplay() {
    patch.display.Fill(false);

    // Draw title
    patch.display.SetCursor(0, 0);
    patch.display.WriteString("DaisyVibe Synth", Font_6x8, true);

    // Draw parameter values
    char buf[32];

    patch.display.SetCursor(0, 12);
    snprintf(buf, 32, "Cut: %.0fHz", filter.GetCutoffParam()->Get());
    patch.display.WriteString(buf, Font_6x8, true);

    patch.display.SetCursor(0, 22);
    snprintf(buf, 32, "Res: %.0f%%", filter.GetResonanceParam()->Get() * 100);
    patch.display.WriteString(buf, Font_6x8, true);

    patch.display.Update();
}

int main(void) {
    // Initialize hardware
    patch.Init();
    patch.SetAudioBlockSize(48);

    float sampleRate = patch.AudioSampleRate();
    size_t blockSize = patch.AudioBlockSize();

    // Initialize oscillators
    osc1.Init(sampleRate, blockSize);
    osc1.SetWaveform(Waveform::Saw);
    osc1.SetAmplitude(0.5f);

    osc2.Init(sampleRate, blockSize);
    osc2.SetWaveform(Waveform::Saw);
    osc2.SetAmplitude(0.5f);

    // Initialize filter
    filter.Init(sampleRate, blockSize);
    filter.SetFilterType(FilterType::Lowpass);
    filter.SetCutoff(1000.0f);
    filter.SetResonance(0.3f);

    // Initialize envelopes
    ampEnv.Init(sampleRate, blockSize);
    ampEnv.SetAttack(0.005f);
    ampEnv.SetDecay(0.1f);
    ampEnv.SetSustain(0.8f);
    ampEnv.SetRelease(0.3f);

    filterEnv.Init(sampleRate, blockSize);
    filterEnv.SetAttack(0.01f);
    filterEnv.SetDecay(0.3f);
    filterEnv.SetSustain(0.2f);
    filterEnv.SetRelease(0.5f);

    // Start audio
    patch.StartAudio(AudioCallback);

    // Main loop
    uint32_t lastUpdate = 0;
    while (1) {
        // Update display at 30fps
        uint32_t now = System::GetNow();
        if (now - lastUpdate > 33) {
            UpdateDisplay();
            lastUpdate = now;
        }
    }
}

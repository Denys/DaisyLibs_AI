/**
 * @file polysynth.cpp
 * @brief 4-voice polyphonic synthesizer using DaisyVibe components
 *
 * Demonstrates the component-based development approach.
 */

#include "daisy_seed.h"
#include "daisyvibe/DaisyVibe.h"

using namespace daisy;
using namespace DaisyVibe;

// Number of polyphonic voices
constexpr int NUM_VOICES = 4;

// Hardware
DaisySeed hw;

// Voice structure
struct Voice {
    VibOscillator osc1;
    VibOscillator osc2;
    VibFilter filter;
    VibADSR ampEnv;
    VibADSR filterEnv;

    bool active;
    uint8_t note;
    float velocity;

    void Init(float sampleRate, size_t blockSize) {
        osc1.Init(sampleRate, blockSize);
        osc1.SetWaveform(Waveform::Saw);
        osc1.SetAmplitude(0.4f);

        osc2.Init(sampleRate, blockSize);
        osc2.SetWaveform(Waveform::Square);
        osc2.SetAmplitude(0.3f);
        osc2.SetDetune(7.0f); // 7 cents detune

        filter.Init(sampleRate, blockSize);
        filter.SetFilterType(FilterType::Lowpass);
        filter.SetCutoff(2000.0f);
        filter.SetResonance(0.25f);

        ampEnv.Init(sampleRate, blockSize);
        ampEnv.SetAttack(0.005f);
        ampEnv.SetDecay(0.2f);
        ampEnv.SetSustain(0.6f);
        ampEnv.SetRelease(0.4f);

        filterEnv.Init(sampleRate, blockSize);
        filterEnv.SetAttack(0.01f);
        filterEnv.SetDecay(0.3f);
        filterEnv.SetSustain(0.3f);
        filterEnv.SetRelease(0.5f);

        active = false;
        note = 0;
        velocity = 0.0f;
    }

    float Process() {
        if (!active && !ampEnv.IsActive()) {
            return 0.0f;
        }

        // Calculate frequency from MIDI note
        float freq = SignalFlow::MidiToFreq(note);
        osc1.SetFrequency(freq);
        osc2.SetFrequency(freq);

        // Process oscillators
        float osc1Out = osc1.ProcessSample(0.0f);
        float osc2Out = osc2.ProcessSample(0.0f);
        float mixed = (osc1Out + osc2Out) * 0.5f;

        // Filter envelope modulation
        float filterEnvVal = filterEnv.ProcessSample();
        float cutoffMod = filterEnvVal * 8000.0f;
        filter.SetCutoff(500.0f + cutoffMod);

        // Filter the signal
        float filtered = filter.ProcessSample(mixed);

        // Apply amplitude envelope
        float ampEnvVal = ampEnv.ProcessSample();

        return filtered * ampEnvVal * velocity;
    }

    void NoteOn(uint8_t noteNum, float vel) {
        note = noteNum;
        velocity = vel;
        active = true;
        ampEnv.Gate(true);
        filterEnv.Gate(true);
    }

    void NoteOff() {
        active = false;
        ampEnv.Gate(false);
        filterEnv.Gate(false);
    }
};

// Voices
Voice voices[NUM_VOICES];

// Global effects
VibReverb reverb;
VibLFO vibrato;

// Modulation matrix
ModulationMatrix modMatrix;

// Voice allocation
int FindFreeVoice() {
    // First, look for a completely free voice
    for (int i = 0; i < NUM_VOICES; i++) {
        if (!voices[i].active && !voices[i].ampEnv.IsActive()) {
            return i;
        }
    }
    // Then, steal the oldest voice
    return 0; // Simple voice stealing
}

void HandleNoteOn(uint8_t note, uint8_t velocity) {
    int voice = FindFreeVoice();
    voices[voice].NoteOn(note, velocity / 127.0f);
}

void HandleNoteOff(uint8_t note) {
    for (int i = 0; i < NUM_VOICES; i++) {
        if (voices[i].note == note && voices[i].active) {
            voices[i].NoteOff();
            break;
        }
    }
}

void AudioCallback(AudioHandle::InputBuffer in,
                   AudioHandle::OutputBuffer out,
                   size_t size) {
    // Process MIDI (simplified - implement proper MIDI handling)
    // MidiEvent event;
    // while (midi.HasEvents()) {
    //     event = midi.PopEvent();
    //     if (event.type == NoteOn) HandleNoteOn(event.data[0], event.data[1]);
    //     if (event.type == NoteOff) HandleNoteOff(event.data[0]);
    // }

    for (size_t i = 0; i < size; i++) {
        // Get vibrato LFO value
        float vibratoVal = vibrato.ProcessSample() * 0.005f; // Subtle pitch mod

        // Sum all voices
        float sum = 0.0f;
        for (int v = 0; v < NUM_VOICES; v++) {
            // Apply vibrato to oscillator pitch
            voices[v].osc1.GetDetuneParam()->SetModValue(vibratoVal * 100.0f);
            sum += voices[v].Process();
        }

        // Soft clip to prevent clipping
        sum = SignalFlow::SoftClip(sum);

        // Output mono
        out[0][i] = sum;
        out[1][i] = sum;
    }

    // Apply reverb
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

    // Initialize voices
    for (int i = 0; i < NUM_VOICES; i++) {
        voices[i].Init(sampleRate, blockSize);
    }

    // Initialize effects
    reverb.Init(sampleRate, blockSize);
    reverb.SetMix(0.2f);
    reverb.SetDecay(0.7f);
    reverb.SetDamping(0.4f);

    vibrato.Init(sampleRate, blockSize);
    vibrato.SetShape(LFOShape::Sine);
    vibrato.SetRate(5.0f);
    vibrato.SetDepth(1.0f);

    // Start audio
    hw.StartAudio(AudioCallback);

    // For testing - trigger some notes
    HandleNoteOn(60, 100); // C4
    HandleNoteOn(64, 90);  // E4
    HandleNoteOn(67, 85);  // G4

    // Main loop
    while (1) {
        // Handle controls, display, etc.
    }
}

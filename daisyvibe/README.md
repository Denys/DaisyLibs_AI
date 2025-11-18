# DaisyVibe Framework

**AI-Assisted Audio Development for the Electrosmith Daisy Platform**

DaisyVibe is a comprehensive framework for developing synthesizers, modules, pedals, and effects using the Electrosmith Daisy platform with libDaisy and DaisySP C++ libraries.

## Key Features

### VibeCoding - Natural Language Audio Development

DaisyVibe introduces **VibeCoding** - a revolutionary approach to audio development using natural language descriptions that are automatically converted to functional code.

```cpp
// Instead of writing complex DSP code, describe what you want:
"warm saw oscillator at 440Hz"
"resonant lowpass filter with cutoff at 1kHz"
"lush hall reverb with long decay"
"punchy 808 kick with deep bass"
```

The VibeCoding parser understands:
- Component types (oscillators, filters, effects, envelopes, drums)
- Qualitative descriptors (warm, bright, punchy, lush, aggressive)
- Parameter values (frequencies, times, percentages)
- Musical concepts (808, 909, acid, tape, tube)

### Component-Based Architecture

Modular, reusable audio processing components:

```cpp
#include "daisyvibe/DaisyVibe.h"

VibOscillator osc;
VibFilter filter;
VibADSR env;
VibReverb reverb;

// Initialize
osc.Init(sampleRate, blockSize);
osc.SetWaveform(Waveform::Saw);
osc.SetFrequency(440.0f);

// Process
float sample = osc.ProcessSample(0.0f);
sample = filter.ProcessSample(sample);
sample *= env.ProcessSample();
```

### Multiple Development Approaches

1. **VibeCoding** - Natural language descriptions
2. **Component-Based** - Visual/modular assembly
3. **Traditional** - Direct C++ with framework utilities

### Comprehensive Component Library

- **Oscillators**: VibOscillator, VibWavetable, VibFM, VibNoise
- **Filters**: VibFilter (SVF), VibLadder, VibComb
- **Effects**: VibReverb, VibDelay, VibChorus, VibDistortion, VibPhaser
- **Envelopes**: VibADSR, VibLFO, VibAR
- **Dynamics**: VibCompressor, VibLimiter, VibGate
- **Utilities**: VibMixer, VibCrossfade, VibSampleHold
- **Drums**: VibKick, VibSnare, VibHiHat
- **Physical Modeling**: VibString, VibModal

## Getting Started

### Installation

1. Clone DaisyVibe into your project:
```bash
git clone https://github.com/your-repo/daisyvibe
```

2. Include in your project:
```cpp
#include "daisyvibe/DaisyVibe.h"
```

3. Use the provided templates for your target platform.

### Quick Start - VibeCoding

```cpp
#include "daisyvibe/DaisyVibe.h"
#include "daisyvibe/vibecoding/VibeParser.h"
#include "daisyvibe/vibecoding/VibeGenerator.h"

// Parse a natural language description
VibeDescription desc;
VibeParser::Parse("warm saw oscillator at 220Hz", desc);

// The parser extracts:
// - Component type: Oscillator
// - Waveform: Saw
// - Frequency: 220Hz
// - Qualitative: warm (reduces brightness)

// Generate code
char code[4096];
VibeGenerator::Generate("warm saw oscillator at 220Hz", code, sizeof(code));
```

### Quick Start - Component Based

```cpp
#include "daisy_seed.h"
#include "daisyvibe/DaisyVibe.h"

using namespace daisy;
using namespace DaisyVibe;

DaisySeed hw;
VibOscillator osc;
VibFilter filter;
VibADSR env;

void AudioCallback(AudioHandle::InputBuffer in,
                   AudioHandle::OutputBuffer out,
                   size_t size) {
    for (size_t i = 0; i < size; i++) {
        float sample = osc.ProcessSample(0.0f);
        sample = filter.ProcessSample(sample);
        sample *= env.ProcessSample();
        out[0][i] = out[1][i] = sample;
    }
}

int main(void) {
    hw.Init();
    float sr = hw.AudioSampleRate();

    osc.Init(sr, 48);
    osc.SetWaveform(Waveform::Saw);
    osc.SetFrequency(440.0f);

    filter.Init(sr, 48);
    filter.SetCutoff(1000.0f);
    filter.SetResonance(0.3f);

    env.Init(sr, 48);
    env.SetPlucky();

    hw.StartAudio(AudioCallback);
    while(1) {}
}
```

## Project Structure

```
daisyvibe/
├── DaisyVibe.h              # Main include file
├── core/                    # Core framework
│   ├── Component.h          # Base component class
│   ├── AudioEngine.h        # Audio engine
│   ├── Parameter.h          # Parameter system
│   ├── SignalFlow.h         # Signal utilities
│   └── Modulation.h         # Modulation matrix
├── components/              # Audio components
│   ├── oscillators/         # VibOscillator, etc.
│   ├── filters/             # VibFilter, VibLadder
│   ├── effects/             # VibReverb, VibDelay
│   ├── envelopes/           # VibADSR, VibLFO
│   ├── dynamics/            # VibCompressor
│   ├── utilities/           # VibMixer
│   ├── drums/               # VibKick, VibSnare
│   └── physical_modeling/   # VibString
├── vibecoding/              # VibeCoding system
│   ├── VibeParser.h         # NL parser
│   └── VibeGenerator.h      # Code generator
├── templates/               # Project templates
│   ├── seed/                # Daisy Seed
│   ├── patch/               # Daisy Patch
│   ├── pod/                 # Daisy Pod
│   └── petal/               # Daisy Petal
└── build/                   # Build configs
    ├── platformio/          # PlatformIO
    ├── cmake/               # CMake
    └── vscode/              # VSCode
```

## Supported Platforms

- Daisy Seed
- Daisy Patch (Eurorack)
- Daisy Pod
- Daisy Petal (Guitar Pedal)
- Daisy Field
- Daisy Patch SM

## VibeCoding Reference

### Component Keywords

| Type | Keywords |
|------|----------|
| Oscillator | oscillator, osc, vco, saw, sine, square, triangle |
| Filter | filter, lowpass, highpass, bandpass, vcf, lpf, hpf |
| Effect | reverb, delay, chorus, distortion, overdrive, phaser |
| Envelope | envelope, adsr, eg |
| Drum | kick, snare, hihat, 808, 909 |
| Modulator | lfo, modulator, vibrato, tremolo |

### Qualitative Descriptors

| Descriptor | Effect |
|------------|--------|
| warm | Lower cutoff, softer character |
| bright | Higher cutoff, more presence |
| aggressive | Higher resonance, more drive |
| smooth | Lower resonance |
| punchy | Fast attack |
| lush | More wet mix, longer decay |
| fat/thick | Boost low end, more drive |
| thin | Higher cutoff |

### Parameter Values

```
"filter at 1kHz"       // Cutoff at 1000Hz
"delay 300ms"          // Delay time 300ms
"lfo 2hz"              // LFO rate 2Hz
"resonance 0.7"        // Resonance at 70%
```

## Development Tools

### VSCode Integration

Copy the files from `build/vscode/` to your project's `.vscode/` directory:
- `settings.json` - Editor settings and IntelliSense
- `tasks.json` - Build tasks
- `launch.json` - Debug configurations

### PlatformIO

Copy `build/platformio/platformio.ini` to your project root.

### CMake

Include DaisyVibe in your CMakeLists.txt:
```cmake
include(${DAISYVIBE_PATH}/build/cmake/DaisyVibeConfig.cmake)
daisyvibe_project(MyProject
    PLATFORM seed
    SOURCES src/main.cpp
)
```

## Examples

See the `examples/` directory for:
- `vibecoding/` - VibeCoding approach examples
- `component_based/` - Component assembly examples
- `traditional/` - Traditional C++ examples

## API Reference

### Component Base Class

```cpp
class Component {
public:
    virtual void Init(float sampleRate, size_t blockSize);
    virtual void Process(float** in, float** out, size_t size);
    virtual float ProcessSample(float in);
    virtual void Reset();
    virtual void UpdateParameters();
};
```

### Parameter Class

```cpp
class Parameter {
public:
    void Init(const char* name, float min, float max, float defaultVal, ParamScale scale);
    void SetValue(float value);
    void SetNormalized(float normalized);
    float Get() const;
    float GetSmoothed();
    void SetModAmount(float amount);
    void SetModValue(float value);
};
```

### SignalFlow Utilities

```cpp
namespace SignalFlow {
    float Mix(float a, float b, float mix);
    float CrossfadeEqualPower(float a, float b, float mix);
    float SoftClip(float x);
    float MidiToFreq(float note);
    float VOctToFreq(float voct);
    float DbToLinear(float db);
}
```

## License

MIT License - See LICENSE file for details.

## Contributing

Contributions are welcome! Please read CONTRIBUTING.md for guidelines.

## Acknowledgments

- Electrosmith for the Daisy platform
- The libDaisy and DaisySP teams
- The audio DSP community

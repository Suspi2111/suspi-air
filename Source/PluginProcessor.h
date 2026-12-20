#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

//==============================================================================
// Presets pensados para voces de reggaeton moderno y trap.
// Cada preset fija las perillas Y el "voicing" interno del motor de aire.
struct SuspiPreset
{
    const char* name;
    float midAir, highAir;              // 0..100 %
    float dsThresh, dsFreq, dsRange;    // dB, Hz, dB
    float midFreq, highFreq;            // centros del motor de armonicos (Hz)
    float drive, bias;                  // saturacion y asimetria base
    float widthPct;                     // anchura del brillo estereo (%)
    int   character;                    // 0 Glass, 1 Silk, 2 Ice, 3 Grit
};

inline constexpr SuspiPreset kSuspiPresets[] =
{
    { "Suspi Signature", 45.f, 55.f, -26.f, 7200.f,  6.f, 3600.f,  8500.f, 2.0f, 0.25f, 30.f, 0 },
    { "Perreo Glass",    55.f, 65.f, -28.f, 7000.f,  7.f, 3800.f,  9000.f, 2.2f, 0.30f, 35.f, 0 },
    { "Trap Ice",        40.f, 80.f, -30.f, 7800.f,  9.f, 3400.f, 10000.f, 2.6f, 0.20f, 25.f, 2 },
    { "Dembow Silk",     60.f, 35.f, -24.f, 6500.f,  5.f, 3000.f,  8000.f, 1.6f, 0.35f, 20.f, 1 },
    { "Auto-Tune Halo",  50.f, 70.f, -27.f, 7400.f,  8.f, 4200.f,  9500.f, 2.4f, 0.15f, 55.f, 0 },
    { "Melodic Plata",   55.f, 50.f, -25.f, 6800.f,  6.f, 3200.f,  8500.f, 1.8f, 0.30f, 30.f, 1 },
    { "Dark Vocal Lift", 70.f, 45.f, -32.f, 6000.f, 10.f, 2800.f,  7500.f, 2.8f, 0.40f, 15.f, 3 },
    { "Adlibs Wide",     35.f, 75.f, -26.f, 7600.f,  7.f, 4500.f, 10500.f, 2.0f, 0.20f, 80.f, 0 },
    { "Club Sparkle",    50.f, 90.f, -34.f, 8000.f, 12.f, 4000.f, 11000.f, 3.0f, 0.25f, 45.f, 2 },
    { "Susurro Rap",     30.f, 60.f, -22.f, 7000.f,  5.f, 3600.f,  9000.f, 1.4f, 0.30f, 35.f, 1 },
    { "Reggaeton Radio", 58.f, 62.f, -29.f, 7100.f,  8.f, 3700.f,  9200.f, 2.3f, 0.28f, 35.f, 0 },
    { "Perreo Intenso",  65.f, 55.f, -31.f, 6800.f,  9.f, 3300.f,  8800.f, 2.7f, 0.32f, 25.f, 3 },
    { "Trap Soul Gloss", 48.f, 68.f, -27.f, 7300.f,  7.f, 3500.f,  9500.f, 1.9f, 0.35f, 40.f, 1 },
    { "Drill Crisp",     52.f, 75.f, -33.f, 7900.f, 11.f, 3900.f, 10500.f, 2.8f, 0.18f, 20.f, 2 },
    { "Latin Pop Shine", 42.f, 72.f, -25.f, 7400.f,  6.f, 3800.f, 10000.f, 1.8f, 0.25f, 35.f, 0 },
    { "Bedroom Whisper", 25.f, 48.f, -20.f, 6900.f,  4.f, 3400.f,  8500.f, 1.3f, 0.30f, 40.f, 1 },
};

inline constexpr int kNumSuspiPresets = (int) (sizeof (kSuspiPresets) / sizeof (kSuspiPresets[0]));
inline constexpr const char* kCharacterNames[4] = { "GLASS", "SILK", "ICE", "GRIT" };

//==============================================================================
// Anillo sin bloqueos para el analizador de espectro
struct AnalyzerRing
{
    static constexpr unsigned size = 16384, mask = size - 1;
    std::array<float, size> data {};
    std::atomic<unsigned> writeIndex { 0 };

    void push (float v) noexcept
    {
        const unsigned i = writeIndex.load (std::memory_order_relaxed);
        data[i & mask] = v;
        writeIndex.store (i + 1, std::memory_order_release);
    }

    void copyLatest (float* dest, int n) const noexcept
    {
        const unsigned end = writeIndex.load (std::memory_order_acquire);
        for (int k = 0; k < n; ++k)
            dest[k] = data[(end - (unsigned) n + (unsigned) k) & mask];
    }
};

//==============================================================================
class SuspiAirProcessor : public juce::AudioProcessor
{
public:
    SuspiAirProcessor();
    ~SuspiAirProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SUSPI-AIR"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- Presets de fabrica y de usuario (llamar desde el hilo de interfaz)
    void applyPreset (int index);
    int getCurrentPresetIndex() const;
    static juce::File getUserPresetDir();
    juce::StringArray getUserPresetNames() const;
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);

    // --- Comparador A/B
    void selectABSlot (int slot);
    void copyToOtherSlot();
    int getABSlot() const { return abSlot; }

    // --- Datos para la interfaz
    std::atomic<float> deessReductionDb { 0.0f };
    std::atomic<float> airLevelDb { -100.0f };
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };   // la interfaz los lee y pone a cero
    AnalyzerRing anaIn, anaOut;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateFilters (int presetIdx, float dsFreq);
    void resetState();

    //--------------------------------------------------------------------------
    struct Biquad
    {
        float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, z1 = 0.f, z2 = 0.f;

        void reset() noexcept { z1 = z2 = 0.f; }

        float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }

        void highpass (double fs, double f, double q = 0.70710678) { make (0, fs, f, q); }
        void lowpass  (double fs, double f, double q = 0.70710678) { make (1, fs, f, q); }
        void bandpass (double fs, double f, double q)              { make (2, fs, f, q); }

    private:
        void make (int type, double fs, double f, double q)
        {
            f = juce::jlimit (20.0, fs * 0.45, f);
            const double w0 = juce::MathConstants<double>::twoPi * f / fs;
            const double cw = std::cos (w0), sw = std::sin (w0);
            const double alpha = sw / (2.0 * q);
            double nb0, nb1, nb2;

            if (type == 0)      { nb0 = (1.0 + cw) * 0.5; nb1 = -(1.0 + cw); nb2 = nb0; }
            else if (type == 1) { nb0 = (1.0 - cw) * 0.5; nb1 = 1.0 - cw;    nb2 = nb0; }
            else                { nb0 = alpha;            nb1 = 0.0;         nb2 = -alpha; }

            const double a0 = 1.0 + alpha;
            b0 = (float) (nb0 / a0);
            b1 = (float) (nb1 / a0);
            b2 = (float) (nb2 / a0);
            a1 = (float) (-2.0 * cw / a0);
            a2 = (float) ((1.0 - alpha) / a0);
        }
    };

    struct Channel
    {
        Biquad midBP, midHP1, midHP2;
        Biquad highHP1, highHP2, highLP, highOut1, highOut2, liftHP;
        Biquad airLP1, airLP2;
        Biquad dsBP;
        float envMid = 0.f, envHigh = 0.f;
        std::vector<float> delay;
        int writePos = 0;
    };

    std::array<Channel, 2> ch;

    double fs = 44100.0;
    int lastPreset = -1;
    float lastDsFreq = -1.0f;

    juce::SmoothedValue<float> midAmt, highAmt, mixSm, outSm;

    float attEnv = 0.f, relEnv = 0.f, dsAtt = 0.f, dsRel = 0.f, redAtt = 0.f, redRel = 0.f;
    float dsEnv = 0.f, dsRedDb = 0.f, lfoPhase = 0.f;

    juce::ValueTree abState[2];
    int abSlot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SuspiAirProcessor)
};

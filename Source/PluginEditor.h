#pragma once
#include <juce_dsp/juce_dsp.h>
#include "PluginProcessor.h"

//==============================================================================
// Aspecto futurista: neones cian/magenta sobre fondo azul noche
class SuspiLNF : public juce::LookAndFeel_V4
{
public:
    SuspiLNF();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

    juce::Font getLabelFont (juce::Label&) override;
};

//==============================================================================
// Pantalla central: espectro en vivo (entrada / salida) + curva de aire + zona del de-esser
class AirDisplay : public juce::Component
{
public:
    explicit AirDisplay (SuspiAirProcessor& p);

    void update();                       // calcula los espectros (llamar desde el temporizador)
    void paint (juce::Graphics&) override;

private:
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int numPts = 200;

    void analyse (const AnalyzerRing& ring, std::array<float, numPts>& shown);

    SuspiAirProcessor& proc;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, (size_t) fftSize * 2> work {};
    std::array<float, numPts> inDb {}, outDb {};
};

//==============================================================================
// Contenido completo de la interfaz, con tamano de diseno fijo (900 x 640).
// El editor lo escala para que la ventana se pueda redimensionar.
class SuspiAirPanel : public juce::Component,
                      private juce::Timer
{
public:
    static constexpr int designW = 900, designH = 640;

    explicit SuspiAirPanel (SuspiAirProcessor&);
    ~SuspiAirPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void stepPreset (int direction);
    void rebuildPresetMenu();
    void onPresetChosen();
    void askSavePreset();

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob (Knob&, const juce::String& text, const char* paramId, bool big);
    void setupButton (juce::TextButton&, juce::Colour accent, bool toggles);

    SuspiAirProcessor& proc;

    Knob midAir, highAir, dsThresh, dsFreq, dsRange, width, mix, output;
    AirDisplay display;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };
    juce::TextButton abA { "A" }, abB { "B" }, copyButton { "COPY" };
    juce::TextButton listenButton { "LISTEN" }, safeButton { "SAFE" };
    std::array<juce::TextButton, 4> charButtons;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> listenAtt, safeAtt;
    std::unique_ptr<juce::ParameterAttachment> charAtt;

    int lastKnownPreset = 0;
    float grShown = 0.f, inShown = -90.f, outShown = -90.f;

    juce::Rectangle<float> deessPanel, outPanel, grMeter, inMeter, outMeter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SuspiAirPanel)
};

//==============================================================================
class SuspiAirEditor : public juce::AudioProcessorEditor
{
public:
    explicit SuspiAirEditor (SuspiAirProcessor&);
    ~SuspiAirEditor() override;

    void resized() override;

private:
    SuspiLNF lnf;
    SuspiAirPanel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SuspiAirEditor)
};

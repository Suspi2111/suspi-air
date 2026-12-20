#include "PluginEditor.h"

namespace
{
    const juce::Colour kCyan    (0xff3be8ff);
    const juce::Colour kViolet  (0xff9b6bff);
    const juce::Colour kMagenta (0xffff4fd8);
    const juce::Colour kInk     (0xff060a18);
    const juce::Colour kText    (0xffe6f4ff);
    const juce::Colour kRed     (0xffff3b5c);

    juce::Colour neon (float t) // 0 = cian, 1 = magenta
    {
        return t < 0.5f ? kCyan.interpolatedWith (kViolet, t * 2.0f)
                        : kViolet.interpolatedWith (kMagenta, (t - 0.5f) * 2.0f);
    }

    constexpr float kFMin = 60.0f, kFMax = 20000.0f;
}

//==============================================================================
SuspiLNF::SuspiLNF()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0b1230));
    setColour (juce::PopupMenu::textColourId, kText);
    setColour (juce::PopupMenu::headerTextColourId, kMagenta);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff1d4f6e));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::textColourId, kText);
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff0b1230));
    setColour (juce::AlertWindow::textColourId, kText);
    setColour (juce::AlertWindow::outlineColourId, kCyan);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff060a18));
    setColour (juce::TextEditor::textColourId, kText);
    setColour (juce::TextEditor::outlineColourId, kCyan.withAlpha (0.5f));
    setColour (juce::TextEditor::focusedOutlineColourId, kCyan);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff0a1128));
    setColour (juce::TextButton::textColourOffId, kCyan);
    setColour (juce::TextButton::textColourOnId, kCyan);
}

juce::Font SuspiLNF::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (13.0f, juce::Font::bold));
}

juce::Font SuspiLNF::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (16.0f, juce::Font::bold));
}

void SuspiLNF::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (4, 1, box.getWidth() - 8, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void SuspiLNF::drawComboBox (juce::Graphics& g, int width, int height, bool,
                             int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0.f, 0.f, (float) width, (float) height).reduced (1.f);
    g.setColour (juce::Colour (0xcc0a1128));
    g.fillRoundedRectangle (r, 8.f);
    g.setColour (kCyan.withAlpha (0.18f));
    g.drawRoundedRectangle (r.expanded (1.5f), 9.f, 3.f);
    g.setColour (kCyan.withAlpha (0.75f));
    g.drawRoundedRectangle (r, 8.f, 1.3f);
}

static juce::Colour accentOf (const juce::Button& b)
{
    return juce::Colour ((juce::uint32) (int) b.getProperties().getWithDefault ("accent", (int) kCyan.getARGB()));
}

void SuspiLNF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                     bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    const auto accent = accentOf (b);
    const bool on = b.getToggleState();

    g.setColour (juce::Colour (0xcc0a1128));
    g.fillRoundedRectangle (r, 8.f);

    if (on)
    {
        g.setColour (accent.withAlpha (0.22f));
        g.fillRoundedRectangle (r, 8.f);
        g.setColour (accent.withAlpha (0.20f));
        g.drawRoundedRectangle (r.expanded (1.5f), 9.f, 3.f);
    }

    g.setColour (accent.withAlpha (on ? 1.0f : down ? 1.0f : highlighted ? 0.95f : 0.55f));
    g.drawRoundedRectangle (r, 8.f, 1.3f);
}

juce::Font SuspiLNF::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return juce::Font (juce::FontOptions (juce::jmin (13.0f, (float) buttonHeight * 0.45f), juce::Font::bold));
}

void SuspiLNF::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? juce::Colours::white : accentOf (b).withAlpha (0.9f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

void SuspiLNF::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                 float pos, float a0, float a1, juce::Slider& slider)
{
    const bool big = (bool) slider.getProperties().getWithDefault ("big", false);

    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (big ? 8.f : 5.f);
    const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const float arcR = R * 0.90f;
    const float thick = big ? 7.0f : 4.5f;

    // Halo de luz que crece con el valor
    {
        juce::ColourGradient halo (neon (pos).withAlpha (0.05f + 0.22f * pos), c.x, c.y,
                                   juce::Colours::transparentBlack, c.x + R * 1.3f, c.y, true);
        g.setGradientFill (halo);
        g.fillEllipse (c.x - R * 1.3f, c.y - R * 1.3f, R * 2.6f, R * 2.6f);
    }

    // Pista
    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.f, a0, a1, true);
    g.setColour (juce::Colour (0xff18213f));
    g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (kCyan.withAlpha (0.10f));
    g.strokePath (track, juce::PathStrokeType (1.0f));

    // Arco de valor con degradado cian -> violeta -> magenta y brillo
    const int segs = 36;
    for (int s = 0; s < segs; ++s)
    {
        const float t0 = (float) s / segs, t1 = (float) (s + 1) / segs;
        const float s0 = a0 + t0 * (a1 - a0);
        const float s1 = a0 + t1 * (a1 - a0);
        if (s0 >= ang) break;

        juce::Path seg;
        seg.addCentredArc (c.x, c.y, arcR, arcR, 0.f, s0, juce::jmin (s1 + 0.01f, ang), true);
        const auto col = neon (t0);
        g.setColour (col.withAlpha (0.16f));
        g.strokePath (seg, juce::PathStrokeType (thick * 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
        g.setColour (col);
        g.strokePath (seg, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }

    // Cuerpo metalico oscuro
    const float bodyR = R * 0.68f;
    {
        juce::ColourGradient body (juce::Colour (0xff2a3558), c.x, c.y - bodyR, juce::Colour (0xff070b1b), c.x, c.y + bodyR, false);
        g.setGradientFill (body);
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.f, bodyR * 2.f);

        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.f, bodyR * 2.f, 1.4f);

        const float inner = bodyR * 0.78f;
        juce::ColourGradient cap (juce::Colour (0xff10172f), c.x, c.y - inner, juce::Colour (0xff1c2547), c.x, c.y + inner, false);
        g.setGradientFill (cap);
        g.fillEllipse (c.x - inner, c.y - inner, inner * 2.f, inner * 2.f);
        g.setColour (kCyan.withAlpha (0.18f));
        g.drawEllipse (c.x - inner, c.y - inner, inner * 2.f, inner * 2.f, 1.0f);
    }

    // Indicador
    const float dx = std::sin (ang), dy = -std::cos (ang);
    const juce::Point<float> p0 (c.x + dx * bodyR * 0.32f, c.y + dy * bodyR * 0.32f);
    const juce::Point<float> p1 (c.x + dx * bodyR * 0.92f, c.y + dy * bodyR * 0.92f);
    g.setColour (neon (pos).withAlpha (0.30f));
    g.drawLine (juce::Line<float> (p0, p1), big ? 7.f : 5.f);
    g.setColour (juce::Colours::white);
    g.drawLine (juce::Line<float> (p0, p1), big ? 2.6f : 2.0f);
}

//==============================================================================
AirDisplay::AirDisplay (SuspiAirProcessor& p) : proc (p)
{
    inDb.fill (-120.f);
    outDb.fill (-120.f);
}

void AirDisplay::analyse (const AnalyzerRing& ring, std::array<float, numPts>& shown)
{
    ring.copyLatest (work.data(), fftSize);
    window.multiplyWithWindowingTable (work.data(), (size_t) fftSize);
    std::fill (work.begin() + fftSize, work.end(), 0.f);
    fft.performFrequencyOnlyForwardTransform (work.data());

    double sr = proc.getSampleRate();
    if (sr <= 0.0) sr = 44100.0;

    for (int i = 0; i < numPts; ++i)
    {
        const float f0 = kFMin * std::pow (kFMax / kFMin, (float) i / numPts);
        const float f1 = kFMin * std::pow (kFMax / kFMin, (float) (i + 1) / numPts);
        const int b0 = juce::jlimit (1, fftSize / 2 - 1, (int) std::floor (f0 * fftSize / sr));
        const int b1 = juce::jlimit (b0, fftSize / 2 - 1, (int) std::ceil (f1 * fftSize / sr));

        float m = 0.f;
        for (int b = b0; b <= b1; ++b)
            m = juce::jmax (m, work[(size_t) b]);

        const float db = 20.f * std::log10 (m / ((float) fftSize * 0.25f) + 1.0e-9f);
        shown[(size_t) i] = db > shown[(size_t) i] ? db : juce::jmax (db, shown[(size_t) i] - 1.8f);
    }
}

void AirDisplay::update()
{
    analyse (proc.anaIn, inDb);
    analyse (proc.anaOut, outDb);
}

void AirDisplay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();

    g.setColour (juce::Colour (0x88050a1c));
    g.fillRoundedRectangle (r, 14.f);
    g.setColour (kCyan.withAlpha (0.22f));
    g.drawRoundedRectangle (r.reduced (0.5f), 14.f, 1.2f);

    g.setColour (kCyan.withAlpha (0.8f));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("LIVE SPECTRUM", juce::Rectangle<int> (16, 8, 140, 14), juce::Justification::left);

    // Leyenda
    {
        float lx = r.getRight() - 16.f;
        auto legend = [&] (const juce::String& t, juce::Colour c, float w)
        {
            lx -= w;
            g.setColour (c);
            g.fillRoundedRectangle (lx, 11.f, 8.f, 8.f, 2.f);
            g.setColour (kText.withAlpha (0.6f));
            g.drawText (t, juce::Rectangle<int> ((int) lx + 11, 8, (int) w - 8, 14), juce::Justification::left);
            lx -= 8.f;
        };
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        legend ("AIR", kViolet, 34.f);
        legend ("OUT", kCyan, 38.f);
        legend ("IN", juce::Colours::white.withAlpha (0.5f), 30.f);
    }

    auto area = r.reduced (14.f, 30.f);
    area.removeFromBottom (8.f);
    const float dbMin = -14.f, dbMax = 14.f;

    auto xOf = [&] (float f) { return area.getX() + area.getWidth() * (std::log2 (f / kFMin) / std::log2 (kFMax / kFMin)); };
    auto yCurve = [&] (float db) { return area.getBottom() - area.getHeight() * ((db - dbMin) / (dbMax - dbMin)); };
    auto ySpec = [&] (float db) { return area.getBottom() - area.getHeight() * juce::jlimit (0.f, 1.f, (db + 100.f) / 80.f); };

    // Rejilla
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    for (float f : { 100.f, 1000.f, 5000.f, 10000.f, 20000.f })
    {
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawVerticalLine ((int) xOf (f), area.getY(), area.getBottom());
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        const juce::String t = f >= 1000.f ? juce::String ((int) (f / 1000.f)) + "k" : juce::String ((int) f);
        g.drawText (t, juce::Rectangle<int> ((int) xOf (f) - 16, (int) area.getBottom() + 2, 32, 12), juce::Justification::centred);
    }
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    for (float db : { -80.f, -60.f, -40.f })
        g.drawHorizontalLine ((int) ySpec (db), area.getX(), area.getRight());

    // ---- Espectros
    auto smoothed = [] (const std::array<float, numPts>& a, int i)
    {
        const int lo = juce::jmax (0, i - 1), hi = juce::jmin (numPts - 1, i + 1);
        return (a[(size_t) lo] + 2.f * a[(size_t) i] + a[(size_t) hi]) * 0.25f;
    };

    juce::Path inLine, inFill, outLine, outFill;
    for (int i = 0; i < numPts; ++i)
    {
        const float x = area.getX() + area.getWidth() * ((float) i + 0.5f) / numPts;
        const float yi = ySpec (smoothed (inDb, i));
        const float yo = ySpec (smoothed (outDb, i));
        if (i == 0)
        {
            inLine.startNewSubPath (x, yi);   inFill.startNewSubPath (x, area.getBottom());   inFill.lineTo (x, yi);
            outLine.startNewSubPath (x, yo);  outFill.startNewSubPath (x, area.getBottom());  outFill.lineTo (x, yo);
        }
        else
        {
            inLine.lineTo (x, yi);   inFill.lineTo (x, yi);
            outLine.lineTo (x, yo);  outFill.lineTo (x, yo);
        }
    }
    const float xEnd = area.getX() + area.getWidth() * ((float) numPts - 0.5f) / numPts;
    inFill.lineTo (xEnd, area.getBottom());   inFill.closeSubPath();
    outFill.lineTo (xEnd, area.getBottom());  outFill.closeSubPath();

    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.fillPath (inFill);
    g.setColour (juce::Colours::white.withAlpha (0.30f));
    g.strokePath (inLine, juce::PathStrokeType (1.2f));

    g.setGradientFill (juce::ColourGradient (kCyan.withAlpha (0.30f), 0.f, area.getY(),
                                             kMagenta.withAlpha (0.03f), 0.f, area.getBottom(), false));
    g.fillPath (outFill);
    g.setColour (kCyan.withAlpha (0.14f));
    g.strokePath (outLine, juce::PathStrokeType (5.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (kCyan);
    g.strokePath (outLine, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // ---- Curva de aire (lo que hacen las perillas) + zona del de-esser
    const float mid  = proc.apvts.getRawParameterValue ("midair")->load() * 0.01f;
    const float high = proc.apvts.getRawParameterValue ("highair")->load() * 0.01f;
    const float dsF  = proc.apvts.getRawParameterValue ("dsfreq")->load();
    const float dsR  = proc.apvts.getRawParameterValue ("dsrange")->load();
    const float gr   = proc.deessReductionDb.load();
    const auto& v = kSuspiPresets[proc.getCurrentPresetIndex()];

    auto airDb = [&] (float f)
    {
        const float lf = std::log2 (f / (v.midFreq * 1.7f));
        const float m = mid * 7.0f * std::exp (-0.5f * (lf / 0.75f) * (lf / 0.75f));
        const float h = high * 9.0f / (1.0f + std::exp (-3.2f * std::log2 (f / (v.highFreq * 1.05f))));
        return m + h;
    };

    const float activity = dsR > 0.1f ? juce::jlimit (0.f, 1.f, gr / dsR) : 0.f;
    auto dipDb = [&] (float f)
    {
        const float ld = std::log2 (f / dsF);
        return -dsR * (0.22f + 0.78f * activity) * 0.6f * std::exp (-0.5f * (ld / 0.45f) * (ld / 0.45f));
    };

    juce::Path curve, dip;
    const int N = 220;
    for (int i = 0; i <= N; ++i)
    {
        const float f = kFMin * std::pow (kFMax / kFMin, (float) i / N);
        const float x = xOf (f);
        const float ya = yCurve (juce::jlimit (dbMin, dbMax, airDb (f)));
        const float yd = yCurve (juce::jlimit (dbMin, dbMax, airDb (f) + dipDb (f)));
        if (i == 0) { curve.startNewSubPath (x, ya); dip.startNewSubPath (x, yd); }
        else        { curve.lineTo (x, ya);          dip.lineTo (x, yd); }
    }

    const float lvl = juce::jlimit (0.f, 1.f, (proc.airLevelDb.load() + 60.f) / 40.f);
    g.setColour (kViolet.withAlpha (0.10f * (0.6f + 0.4f * lvl)));
    g.strokePath (curve, juce::PathStrokeType (7.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (kViolet.withAlpha (0.55f + 0.45f * lvl));
    g.strokePath (curve, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (kMagenta.withAlpha (0.08f + 0.20f * activity));
    g.fillRect (juce::Rectangle<float> (xOf (dsF / 1.25f), area.getY(), xOf (dsF * 1.25f) - xOf (dsF / 1.25f), area.getHeight()));
    g.setColour (kMagenta.withAlpha (0.35f + 0.5f * activity));
    g.strokePath (dip, juce::PathStrokeType (1.4f));
    g.setColour (kMagenta.withAlpha (0.9f));
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText ("DE-ESS", juce::Rectangle<int> ((int) xOf (dsF) - 30, (int) area.getY() + 1, 60, 12), juce::Justification::centred);
}

//==============================================================================
SuspiAirPanel::SuspiAirPanel (SuspiAirProcessor& p)
    : proc (p), display (p)
{
    setupKnob (midAir,   "MID AIR",   "midair",   true);
    setupKnob (highAir,  "HIGH AIR",  "highair",  true);
    setupKnob (dsThresh, "THRESHOLD", "dsthresh", false);
    setupKnob (dsFreq,   "FREQUENCY", "dsfreq",   false);
    setupKnob (dsRange,  "RANGE",     "dsrange",  false);
    setupKnob (width,    "GLASS WIDTH", "width",  false);
    setupKnob (mix,      "MIX",       "mix",      false);
    setupKnob (output,   "OUTPUT",    "output",   false);

    addAndMakeVisible (display);

    // --- Presets
    presetBox.setJustificationType (juce::Justification::centred);
    lastKnownPreset = proc.getCurrentPresetIndex();
    rebuildPresetMenu();
    presetBox.onChange = [this] { onPresetChosen(); };
    addAndMakeVisible (presetBox);

    setupButton (prevButton, kCyan, false);
    setupButton (nextButton, kCyan, false);
    setupButton (saveButton, kCyan, false);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    saveButton.onClick = [this] { askSavePreset(); };

    // --- A/B
    setupButton (abA, kViolet, true);
    setupButton (abB, kViolet, true);
    setupButton (copyButton, kViolet, false);
    abA.setRadioGroupId (8);
    abB.setRadioGroupId (8);
    abA.setToggleState (proc.getABSlot() == 0, juce::dontSendNotification);
    abB.setToggleState (proc.getABSlot() == 1, juce::dontSendNotification);
    abA.onClick = [this] { if (abA.getToggleState()) proc.selectABSlot (0); };
    abB.onClick = [this] { if (abB.getToggleState()) proc.selectABSlot (1); };
    copyButton.onClick = [this] { proc.copyToOtherSlot(); };

    // --- Interruptores
    setupButton (listenButton, kMagenta, true);
    setupButton (safeButton, kCyan, true);
    listenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "dslisten", listenButton);
    safeAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "safe", safeButton);

    // --- Selector de caracter (Glass / Silk / Ice / Grit)
    for (size_t i = 0; i < charButtons.size(); ++i)
    {
        auto& b = charButtons[i];
        b.setButtonText (kCharacterNames[i]);
        setupButton (b, kCyan, true);
        b.setRadioGroupId (7);
        b.onClick = [this, i]
        {
            if (charButtons[i].getToggleState() && charAtt != nullptr)
                charAtt->setValueAsCompleteGesture ((float) i);
        };
    }

    if (auto* charParam = proc.apvts.getParameter ("character"))
    {
        charAtt = std::make_unique<juce::ParameterAttachment> (*charParam, [this] (float v)
        {
            const int idx = juce::roundToInt (v);
            for (int i = 0; i < 4; ++i)
                charButtons[(size_t) i].setToggleState (i == idx, juce::dontSendNotification);
        });
        charAtt->sendInitialUpdate();
    }

    setSize (designW, designH);
    startTimerHz (30);
}

SuspiAirPanel::~SuspiAirPanel()
{
    stopTimer();
}

void SuspiAirPanel::setupKnob (Knob& k, const juce::String& text, const char* id, bool big)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, big ? 120 : 92, big ? 26 : 20);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.18f,
                                  juce::MathConstants<float>::pi * 2.82f, true);
    k.slider.getProperties().set ("big", big);
    k.slider.setColour (juce::Slider::textBoxTextColourId, kText);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k.slider);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, big ? kCyan : kText.withAlpha (0.8f));
    k.label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
}

void SuspiAirPanel::setupButton (juce::TextButton& b, juce::Colour accent, bool toggles)
{
    b.getProperties().set ("accent", (int) accent.getARGB());
    b.setClickingTogglesState (toggles);
    addAndMakeVisible (b);
}

//==============================================================================
void SuspiAirPanel::rebuildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);

    for (int i = 0; i < kNumSuspiPresets; ++i)
        presetBox.addItem (kSuspiPresets[i].name, i + 1);

    const auto user = proc.getUserPresetNames();
    if (user.size() > 0)
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("USER PRESETS");
        for (int j = 0; j < user.size(); ++j)
            presetBox.addItem (user[j], 1001 + j);
    }

    presetBox.setSelectedId (lastKnownPreset + 1, juce::dontSendNotification);
}

void SuspiAirPanel::onPresetChosen()
{
    const int id = presetBox.getSelectedId();

    if (id >= 1 && id <= kNumSuspiPresets)
    {
        proc.applyPreset (id - 1);
        lastKnownPreset = id - 1;
    }
    else if (id >= 1001)
    {
        proc.loadUserPreset (presetBox.getText());
        lastKnownPreset = proc.getCurrentPresetIndex();
    }
}

void SuspiAirPanel::stepPreset (int dir)
{
    const int n = presetBox.getNumItems();
    if (n <= 0) return;
    const int idx = (presetBox.getSelectedItemIndex() + dir + n) % n;
    presetBox.setSelectedItemIndex (idx, juce::sendNotificationSync);
}

void SuspiAirPanel::askSavePreset()
{
    auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset:",
                                     juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", "Mi preset");
    w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<SuspiAirPanel> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr)
            return;

        const auto name = w->getTextEditorContents ("name").trim();
        if (safe->proc.saveUserPreset (name))
        {
            safe->rebuildPresetMenu();
            const int idx = safe->proc.getUserPresetNames().indexOf (juce::File::createLegalFileName (name));
            if (idx >= 0)
                safe->presetBox.setSelectedId (1001 + idx, juce::dontSendNotification);
        }
    }), true);
}

//==============================================================================
void SuspiAirPanel::timerCallback()
{
    const int cur = proc.getCurrentPresetIndex();
    if (cur != lastKnownPreset)
    {
        lastKnownPreset = cur;
        presetBox.setSelectedId (cur + 1, juce::dontSendNotification);
    }

    auto toDb = [] (float lin) { return 20.f * std::log10 (juce::jmax (lin, 1.0e-5f)); };

    const float gr = proc.deessReductionDb.load();
    grShown += (gr > grShown ? 0.6f : 0.12f) * (gr - grShown);

    const float pi = toDb (proc.inPeak.exchange (0.f));
    const float po = toDb (proc.outPeak.exchange (0.f));
    inShown  = pi > inShown  ? pi : juce::jmax (pi, inShown  - 2.0f);
    outShown = po > outShown ? po : juce::jmax (po, outShown - 2.0f);

    display.update();
    display.repaint();

    repaint (grMeter.expanded (6.f).toNearestInt());
    repaint (inMeter.expanded (14.f).toNearestInt());
    repaint (outMeter.expanded (14.f).toNearestInt());
}

//==============================================================================
void SuspiAirPanel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Fondo
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0d1330), 0.f, 0.f, kInk, 0.f, bounds.getBottom(), false));
    g.fillAll();

    // Brillos de ambiente detras de las perillas grandes
    g.setGradientFill (juce::ColourGradient (kCyan.withAlpha (0.16f), 150.f, 250.f, juce::Colours::transparentBlack, 150.f, 420.f, true));
    g.fillRect (bounds);
    g.setGradientFill (juce::ColourGradient (kMagenta.withAlpha (0.14f), bounds.getRight() - 150.f, 250.f, juce::Colours::transparentBlack, bounds.getRight() - 150.f, 420.f, true));
    g.fillRect (bounds);

    // Rejilla sutil
    g.setColour (juce::Colours::white.withAlpha (0.025f));
    for (int yy = 0; yy < getHeight(); yy += 20) g.drawHorizontalLine (yy, 0.f, bounds.getRight());
    for (int xx = 0; xx < getWidth();  xx += 20) g.drawVerticalLine (xx, 0.f, bounds.getBottom());

    // Esquinas de neon
    g.setColour (kCyan.withAlpha (0.35f));
    const float L = 26.f, m = 8.f;
    juce::Path corners;
    corners.startNewSubPath (m, m + L);                 corners.lineTo (m, m);                         corners.lineTo (m + L, m);
    corners.startNewSubPath (bounds.getRight() - m - L, m);   corners.lineTo (bounds.getRight() - m, m);   corners.lineTo (bounds.getRight() - m, m + L);
    corners.startNewSubPath (m, bounds.getBottom() - m - L);  corners.lineTo (m, bounds.getBottom() - m);  corners.lineTo (m + L, bounds.getBottom() - m);
    corners.startNewSubPath (bounds.getRight() - m - L, bounds.getBottom() - m); corners.lineTo (bounds.getRight() - m, bounds.getBottom() - m); corners.lineTo (bounds.getRight() - m, bounds.getBottom() - m - L);
    g.strokePath (corners, juce::PathStrokeType (2.0f));

    // Titulo
    juce::Font titleFont (juce::FontOptions (40.0f, juce::Font::bold));
    titleFont.setExtraKerningFactor (0.22f);
    auto titleArea = juce::Rectangle<int> (0, 10, getWidth(), 50);
    g.setFont (titleFont);
    g.setColour (kCyan.withAlpha (0.20f));
    g.drawText ("SUSPI-AIR", titleArea.translated (0, 2), juce::Justification::centred);
    g.setGradientFill (juce::ColourGradient (kCyan, (float) getWidth() * 0.36f, 0.f, kMagenta, (float) getWidth() * 0.64f, 0.f, false));
    g.drawText ("SUSPI-AIR", titleArea, juce::Justification::centred);

    g.setColour (kText.withAlpha (0.45f));
    juce::Font sub (juce::FontOptions (11.0f, juce::Font::bold));
    sub.setExtraKerningFactor (0.3f);
    g.setFont (sub);
    g.drawText ("HARMONIC AIR EXCITER   |   VOCAL DE-ESSER", juce::Rectangle<int> (0, 56, getWidth(), 14), juce::Justification::centred);

    // Etiqueta del selector de caracter
    g.setColour (kText.withAlpha (0.35f));
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));

    // Paneles inferiores
    auto drawPanel = [&] (juce::Rectangle<float> r, juce::Colour accent, const juce::String& title, const juce::String& caption)
    {
        g.setColour (juce::Colour (0x66050a1c));
        g.fillRoundedRectangle (r, 14.f);
        g.setColour (accent.withAlpha (0.28f));
        g.drawRoundedRectangle (r.reduced (0.5f), 14.f, 1.2f);
        g.setColour (accent.withAlpha (0.95f));
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText (title, juce::Rectangle<int> ((int) r.getX() + 16, (int) r.getY() + 8, 220, 16), juce::Justification::left);
        g.setColour (kText.withAlpha (0.38f));
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        g.drawText (caption, juce::Rectangle<int> ((int) r.getX() + 16, (int) r.getY() + 24, 300, 14), juce::Justification::left);
    };
    drawPanel (deessPanel, kMagenta, "DE-ESSER", "tames the sibilance the air creates");
    drawPanel (outPanel, kCyan, "GLASS / MIX / OUT", "stereo shimmer and final level");

    // Medidores verticales IN / OUT
    auto drawVMeter = [&] (juce::Rectangle<float> r, float db, const juce::String& name)
    {
        const int segs = 22;
        const float sh = r.getHeight() / segs;
        for (int i = 0; i < segs; ++i)
        {
            const float segDb = -60.f + ((float) i + 0.5f) * (60.f / segs);
            const bool on = db > segDb;
            const auto col = i >= segs - 2 ? kRed : neon (0.7f * (float) i / segs);
            auto seg = juce::Rectangle<float> (r.getX(), r.getBottom() - (float) (i + 1) * sh + 1.5f, r.getWidth(), sh - 3.f);
            g.setColour (on ? col : juce::Colour (0xff141b36));
            g.fillRoundedRectangle (seg, 2.f);
            if (on) { g.setColour (col.withAlpha (0.22f)); g.fillRoundedRectangle (seg.expanded (2.f), 3.f); }
        }
        g.setColour (kText.withAlpha (0.55f));
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (name, juce::Rectangle<int> ((int) r.getX() - 10, (int) r.getY() - 16, (int) r.getWidth() + 20, 12), juce::Justification::centred);
    };
    drawVMeter (inMeter, inShown, "IN");
    drawVMeter (outMeter, outShown, "OUT");

    // Medidor de reduccion del de-esser (LED horizontal)
    {
        const int segs = 24;
        const float segW = grMeter.getWidth() / segs;
        const float maxDb = 15.f;
        const int lit = juce::jlimit (0, segs, (int) std::round (grShown / maxDb * segs));
        for (int i = 0; i < segs; ++i)
        {
            auto seg = juce::Rectangle<float> (grMeter.getRight() - (float) (i + 1) * segW + 2.f, grMeter.getY() + 22.f, segW - 3.f, 18.f);
            const bool on = i < lit;
            const auto col = neon (0.55f + 0.45f * (float) i / segs);
            g.setColour (on ? col : juce::Colour (0xff141b36));
            g.fillRoundedRectangle (seg, 2.f);
            if (on) { g.setColour (col.withAlpha (0.25f)); g.fillRoundedRectangle (seg.expanded (2.f), 3.f); }
        }
        g.setColour (kText.withAlpha (0.7f));
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText ("GAIN REDUCTION", grMeter.withHeight (16.f).toNearestInt(), juce::Justification::left);
        g.setColour (kMagenta);
        g.drawText ("-" + juce::String (grShown, 1) + " dB", grMeter.withHeight (16.f).toNearestInt(), juce::Justification::right);
        g.setColour (kText.withAlpha (0.3f));
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        g.drawText ("-15", grMeter.toNearestInt().withTrimmedTop (44).withHeight (12), juce::Justification::left);
        g.drawText ("0", grMeter.toNearestInt().withTrimmedTop (44).withHeight (12), juce::Justification::right);
    }
}

void SuspiAirPanel::resized()
{
    auto area = getLocalBounds().reduced (24);       // 852 x 592
    area.removeFromTop (72);                         // titulo

    // --- Barra superior: A/B | presets | guardar / safe
    {
        auto bar = area.removeFromTop (34);

        auto left = bar.removeFromLeft (190);
        abA.setBounds (left.removeFromLeft (44));
        left.removeFromLeft (6);
        abB.setBounds (left.removeFromLeft (44));
        left.removeFromLeft (6);
        copyButton.setBounds (left.removeFromLeft (70));

        auto right = bar.removeFromRight (190);
        safeButton.setBounds (right.removeFromRight (70));
        right.removeFromRight (6);
        saveButton.setBounds (right.removeFromRight (70));

        auto centre = bar.withSizeKeepingCentre (380, 34);
        prevButton.setBounds (centre.removeFromLeft (40));
        nextButton.setBounds (centre.removeFromRight (40));
        presetBox.setBounds (centre.reduced (8, 0));
    }
    area.removeFromTop (8);

    // --- Zona principal: medidor | perilla | espectro | perilla | medidor
    {
        auto main = area.removeFromTop (262);

        inMeter  = main.removeFromLeft (14).reduced (0, 30).toFloat();
        outMeter = main.removeFromRight (14).reduced (0, 30).toFloat();
        main.reduce (6, 0);

        auto leftCol  = main.removeFromLeft (222);
        auto rightCol = main.removeFromRight (222);

        midAir.label.setBounds (leftCol.removeFromTop (22));
        midAir.slider.setBounds (leftCol);
        highAir.label.setBounds (rightCol.removeFromTop (22));
        highAir.slider.setBounds (rightCol);

        auto centre = main.reduced (6, 0);
        auto charRow = centre.removeFromBottom (32);
        centre.removeFromBottom (6);
        display.setBounds (centre);

        const int gap = 6;
        const int bw = (charRow.getWidth() - gap * 3) / 4;
        for (auto& b : charButtons)
        {
            b.setBounds (charRow.removeFromLeft (bw));
            charRow.removeFromLeft (gap);
        }
    }
    area.removeFromTop (10);

    // --- Paneles inferiores
    {
        auto dsArea = area.removeFromLeft (540);
        area.removeFromLeft (12);
        auto outArea = area;

        deessPanel = dsArea.toFloat();
        outPanel   = outArea.toFloat();

        auto di = dsArea.reduced (12, 8);
        di.removeFromTop (34);
        auto rightPart = di.removeFromRight (200);
        const int kw = di.getWidth() / 3;
        for (auto* k : { &dsThresh, &dsFreq, &dsRange })
        {
            auto col = di.removeFromLeft (kw);
            k->label.setBounds (col.removeFromTop (16));
            k->slider.setBounds (col);
        }
        grMeter = rightPart.removeFromTop (66).toFloat();
        rightPart.removeFromTop (14);
        listenButton.setBounds (rightPart.removeFromTop (36));

        auto oi = outArea.reduced (12, 8);
        oi.removeFromTop (34);
        const int ow = oi.getWidth() / 3;
        for (auto* k : { &width, &mix, &output })
        {
            auto col = oi.removeFromLeft (ow);
            k->label.setBounds (col.removeFromTop (16));
            k->slider.setBounds (col);
        }
    }
}

//==============================================================================
SuspiAirEditor::SuspiAirEditor (SuspiAirProcessor& p)
    : AudioProcessorEditor (&p), panel (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (panel);

    setResizable (true, true);
    setResizeLimits (SuspiAirPanel::designW * 7 / 10, SuspiAirPanel::designH * 7 / 10,
                     SuspiAirPanel::designW * 2, SuspiAirPanel::designH * 2);
    getConstrainer()->setFixedAspectRatio ((double) SuspiAirPanel::designW / SuspiAirPanel::designH);
    setSize (SuspiAirPanel::designW, SuspiAirPanel::designH);
}

SuspiAirEditor::~SuspiAirEditor()
{
    setLookAndFeel (nullptr);
}

void SuspiAirEditor::resized()
{
    const float s = (float) getWidth() / (float) SuspiAirPanel::designW;
    panel.setTransform (juce::AffineTransform::scale (s));
    panel.setBounds (0, 0, SuspiAirPanel::designW, SuspiAirPanel::designH);
}

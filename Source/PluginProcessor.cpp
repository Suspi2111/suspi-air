#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Modos de caracter: cambian como se genera el brillo
    struct CharacterMode { float drive, bias, highDrive, lift, gain; };

    constexpr CharacterMode kCharacters[4] =
    {
        { 1.00f, 1.00f, 1.00f, 1.00f, 1.00f },   // GLASS: limpio y cristalino
        { 0.75f, 1.80f, 0.80f, 0.90f, 1.80f },   // SILK : calido, armonicos pares
        { 1.25f, 0.40f, 1.20f, 1.10f, 0.56f },   // ICE  : afilado, armonicos impares
        { 2.00f, 1.20f, 1.50f, 1.00f, 0.60f },   // GRIT : denso y agresivo
    };

    inline float softLimit (float x) noexcept
    {
        constexpr float t = 0.8f;
        const float a = std::abs (x);
        if (a <= t) return x;
        const float s = t + (1.0f - t) * std::tanh ((a - t) / (1.0f - t));
        return x < 0.f ? -s : s;
    }

    inline float envFollow (float state, float x, float att, float rel) noexcept
    {
        const float c = x > state ? att : rel;
        return c * state + (1.0f - c) * x;
    }
}

//==============================================================================
SuspiAirProcessor::SuspiAirProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout SuspiAirProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    auto pct = [] (float v, int) { return String (roundToInt (v)) + " %"; };
    auto db1 = [] (float v, int) { return String (v, 1) + " dB"; };
    auto hz  = [] (float v, int)
    {
        return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz";
    };

    const auto& d = kSuspiPresets[0];

    auto addFloat = [&] (const char* id, const char* name, NormalisableRange<float> range, float def,
                         std::function<String (float, int)> fn)
    {
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes().withStringFromValueFunction (fn)));
    };

    addFloat ("midair",   "Mid Air",          { 0.0f, 100.0f, 0.1f }, d.midAir,   pct);
    addFloat ("highair",  "High Air",         { 0.0f, 100.0f, 0.1f }, d.highAir,  pct);
    addFloat ("dsthresh", "De-Ess Threshold", { -50.0f, 0.0f, 0.1f }, d.dsThresh, db1);
    addFloat ("dsfreq",   "De-Ess Frequency", { 3000.0f, 12000.0f, 1.0f, 0.6f }, d.dsFreq, hz);
    addFloat ("dsrange",  "De-Ess Range",     { 0.0f, 15.0f, 0.1f },  d.dsRange,  db1);
    addFloat ("width",    "Glass Width",      { 0.0f, 100.0f, 0.1f }, d.widthPct, pct);
    addFloat ("mix",      "Mix",              { 0.0f, 100.0f, 0.1f }, 100.0f,     pct);
    addFloat ("output",   "Output",           { -12.0f, 12.0f, 0.1f }, 0.0f,      db1);

    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { "dslisten", 1 }, "De-Ess Listen", false));
    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { "safe", 1 }, "Safe Limiter", false));

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { "character", 1 }, "Character", StringArray { "Glass", "Silk", "Ice", "Grit" }, 0));

    StringArray names;
    for (const auto& p : kSuspiPresets)
        names.add (p.name);
    params.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "preset", 1 }, "Preset", names, 0));

    return { params.begin(), params.end() };
}

//==============================================================================
int SuspiAirProcessor::getCurrentPresetIndex() const
{
    const int i = (int) std::lround (apvts.getRawParameterValue ("preset")->load());
    return juce::jlimit (0, kNumSuspiPresets - 1, i);
}

void SuspiAirProcessor::applyPreset (int index)
{
    index = juce::jlimit (0, kNumSuspiPresets - 1, index);
    const auto& p = kSuspiPresets[index];

    auto setParam = [this] (const char* id, float value)
    {
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (value));
            prm->endChangeGesture();
        }
    };

    setParam ("preset",    (float) index);
    setParam ("midair",    p.midAir);
    setParam ("highair",   p.highAir);
    setParam ("dsthresh",  p.dsThresh);
    setParam ("dsfreq",    p.dsFreq);
    setParam ("dsrange",   p.dsRange);
    setParam ("width",     p.widthPct);
    setParam ("character", (float) p.character);
}

//==============================================================================
// Presets de usuario: archivos XML en Documentos/SUSPI-AIR/Presets
juce::File SuspiAirProcessor::getUserPresetDir()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("SUSPI-AIR").getChildFile ("Presets");
}

juce::StringArray SuspiAirProcessor::getUserPresetNames() const
{
    juce::StringArray names;
    for (const auto& f : getUserPresetDir().findChildFiles (juce::File::findFiles, false, "*.xml"))
        names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}

bool SuspiAirProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty())
        return false;

    auto dir = getUserPresetDir();
    if (! dir.createDirectory().wasOk())
        return false;

    if (auto xml = apvts.copyState().createXml())
        return xml->writeTo (dir.getChildFile (clean + ".xml"));

    return false;
}

bool SuspiAirProcessor::loadUserPreset (const juce::String& name)
{
    const auto file = getUserPresetDir().getChildFile (name + ".xml");
    if (! file.existsAsFile())
        return false;

    if (auto xml = juce::XmlDocument::parse (file))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            return true;
        }

    return false;
}

//==============================================================================
// Comparador A/B
void SuspiAirProcessor::selectABSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot)
        return;

    abState[abSlot] = apvts.copyState();
    abSlot = slot;

    if (abState[abSlot].isValid())
        apvts.replaceState (abState[abSlot].createCopy());
}

void SuspiAirProcessor::copyToOtherSlot()
{
    abState[1 - abSlot] = apvts.copyState();
}

//==============================================================================
void SuspiAirProcessor::resetState()
{
    for (auto& s : ch)
    {
        for (auto* b : { &s.midBP, &s.midHP1, &s.midHP2, &s.highHP1, &s.highHP2, &s.highLP,
                         &s.highOut1, &s.highOut2, &s.liftHP, &s.airLP1, &s.airLP2, &s.dsBP })
            b->reset();

        s.envMid = s.envHigh = 0.f;
        std::fill (s.delay.begin(), s.delay.end(), 0.f);
        s.writePos = 0;
    }
    dsEnv = dsRedDb = lfoPhase = 0.f;
}

void SuspiAirProcessor::updateFilters (int presetIdx, float dsFreq)
{
    const auto& v = kSuspiPresets[presetIdx];
    const double nyq = fs * 0.45;

    for (auto& s : ch)
    {
        // Banda media: se extrae, se satura y se queda solo lo nuevo (armonicos)
        s.midBP.bandpass (fs, v.midFreq, 0.8);
        s.midHP1.highpass (fs, v.midFreq * 1.7);
        s.midHP2.highpass (fs, v.midFreq * 1.7);

        // Banda alta: toma 4-8 kHz y genera armonicos por encima de ~10 kHz
        s.highHP1.highpass (fs, v.highFreq * 0.5);
        s.highHP2.highpass (fs, v.highFreq * 0.5);
        s.highLP.lowpass   (fs, juce::jmin ((double) v.highFreq * 0.95, fs * 0.28));
        s.highOut1.highpass (fs, v.highFreq * 1.15);
        s.highOut2.highpass (fs, v.highFreq * 1.15);
        s.liftHP.highpass  (fs, v.highFreq * 0.9);

        // Limite anti-aliasing del aire generado
        s.airLP1.lowpass (fs, juce::jmin (19000.0, nyq));
        s.airLP2.lowpass (fs, juce::jmin (19000.0, nyq));

        // De-esser
        s.dsBP.bandpass (fs, dsFreq, 1.3);
    }
}

void SuspiAirProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;

    const int delaySize = (int) (fs * 0.012) + 8;
    for (auto& s : ch)
        s.delay.assign ((size_t) delaySize, 0.f);

    auto tc = [this] (double seconds) { return (float) std::exp (-1.0 / (seconds * fs)); };
    attEnv = tc (0.0004);  relEnv = tc (0.025);
    dsAtt  = tc (0.0004);  dsRel  = tc (0.040);
    redAtt = tc (0.0005);  redRel = tc (0.030);

    for (auto* sm : { &midAmt, &highAmt, &mixSm, &outSm })
        sm->reset (fs, 0.03);

    midAmt.setCurrentAndTargetValue (apvts.getRawParameterValue ("midair")->load() * 0.01f);
    highAmt.setCurrentAndTargetValue (apvts.getRawParameterValue ("highair")->load() * 0.01f);
    mixSm.setCurrentAndTargetValue (apvts.getRawParameterValue ("mix")->load() * 0.01f);
    outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load()));

    resetState();
    lastPreset = -1;
    lastDsFreq = -1.0f;
}

bool SuspiAirProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return in == out;
}

//==============================================================================
void SuspiAirProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int nCh = juce::jmin (2, buffer.getNumChannels());
    const int n   = buffer.getNumSamples();

    const int presetIdx = getCurrentPresetIndex();
    const int charIdx   = juce::jlimit (0, 3, (int) std::lround (apvts.getRawParameterValue ("character")->load()));
    const float dsFreq  = apvts.getRawParameterValue ("dsfreq")->load();
    const float dsThr   = apvts.getRawParameterValue ("dsthresh")->load();
    const float dsRange = apvts.getRawParameterValue ("dsrange")->load();
    const bool listen   = apvts.getRawParameterValue ("dslisten")->load() > 0.5f;
    const bool safe     = apvts.getRawParameterValue ("safe")->load() > 0.5f;
    const float widthPct = apvts.getRawParameterValue ("width")->load();

    if (presetIdx != lastPreset || dsFreq != lastDsFreq)
    {
        updateFilters (presetIdx, dsFreq);
        lastPreset = presetIdx;
        lastDsFreq = dsFreq;
    }

    midAmt.setTargetValue (apvts.getRawParameterValue ("midair")->load() * 0.01f);
    highAmt.setTargetValue (apvts.getRawParameterValue ("highair")->load() * 0.01f);
    mixSm.setTargetValue (apvts.getRawParameterValue ("mix")->load() * 0.01f);
    outSm.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load()));

    // Voicing: preset ("sonido Suspi") x modo de caracter
    const auto& v  = kSuspiPresets[presetIdx];
    const auto& cm = kCharacters[charIdx];

    const float drive     = v.drive * cm.drive;
    const float bias      = juce::jmin (0.8f, v.bias * cm.bias);
    const float biasTerm  = std::tanh (drive * bias);
    const float driveH    = drive * 1.1f * cm.highDrive;
    const float biasH     = bias * 0.6f;
    const float biasTermH = std::tanh (driveH * biasH);
    const float wMix      = 0.65f * widthPct * 0.01f;

    const float kMidH  = 3.00f * cm.gain, kMidL  = 0.30f * cm.lift;
    const float kHighH = 3.20f * cm.gain, kHighL = 0.35f * cm.lift;
    constexpr float eps = 0.003f;

    const float twoPi   = juce::MathConstants<float>::twoPi;
    const float lfoInc  = twoPi * 0.33f / (float) fs;
    const float baseDly = 0.0026f * (float) fs;
    const float depth   = 0.0011f * (float) fs;

    float* const* data = buffer.getArrayOfWritePointers();

    double airSq = 0.0;
    float maxRed = 0.f, pkIn = 0.f, pkOut = 0.f;

    for (int i = 0; i < n; ++i)
    {
        const float aM = midAmt.getNextValue();
        const float aH = highAmt.getNextValue();
        const float mx = mixSm.getNextValue();
        const float og = outSm.getNextValue();
        const float lfo = std::sin (lfoPhase);

        float xin[2]  = { 0.f, 0.f };
        float y[2]    = { 0.f, 0.f };
        float band[2] = { 0.f, 0.f };

        for (int c = 0; c < nCh; ++c)
        {
            auto& s = ch[(size_t) c];
            const float x = data[c][i];
            xin[c] = x;

            // ---- Aire medio: banda -> saturacion asimetrica normalizada -> solo armonicos
            const float uM = s.midBP.process (x);
            s.envMid = envFollow (s.envMid, std::abs (uM), attEnv, relEnv);
            const float nM = uM / (s.envMid + eps);
            const float sM = (std::tanh (drive * (nM + bias)) - biasTerm) * s.envMid;
            const float hM = s.midHP2.process (s.midHP1.process (sM));

            // ---- Aire alto
            const float uH = s.highLP.process (s.highHP2.process (s.highHP1.process (x)));
            const float bh = s.liftHP.process (x);
            s.envHigh = envFollow (s.envHigh, std::abs (uH), attEnv, relEnv);
            const float nH = uH / (s.envHigh + eps);
            const float sH = (std::tanh (driveH * (nH + biasH)) - biasTermH) * s.envHigh;
            const float hH = s.highOut2.process (s.highOut1.process (sH));

            float air = aM * (kMidH * hM + kMidL * uM) + aH * (kHighH * hH + kHighL * bh);
            air = s.airLP2.process (s.airLP1.process (air));

            // ---- "Glass shimmer": retardo modulado en oposicion entre canales
            auto& dl = s.delay;
            const int size = (int) dl.size();
            dl[(size_t) s.writePos] = air;

            const float dly = baseDly + depth * (c == 0 ? lfo : -lfo);
            float rp = (float) s.writePos - dly;
            if (rp < 0.f) rp += (float) size;
            const int i0 = ((int) rp) % size;
            const int i1 = (i0 + 1) % size;
            const float fr = rp - std::floor (rp);
            const float delayed = dl[(size_t) i0] + fr * (dl[(size_t) i1] - dl[(size_t) i0]);
            s.writePos = (s.writePos + 1) % size;

            const float airOut = air * (1.f - wMix) + delayed * wMix;
            airSq += (double) airOut * airOut;

            y[c] = x + airOut;
            band[c] = s.dsBP.process (y[c]);
        }

        // ---- De-esser (banda dividida, detector enlazado)
        float det = std::abs (band[0]);
        if (nCh > 1) det = juce::jmax (det, std::abs (band[1]));

        dsEnv = envFollow (dsEnv, det, dsAtt, dsRel);
        const float lvlDb = 20.f * std::log10 (dsEnv + 1.0e-9f);
        const float over = lvlDb - dsThr;
        const float target = over > 0.f ? juce::jmin (dsRange, over * 0.8f) : 0.f;
        const float cr = target > dsRedDb ? redAtt : redRel;
        dsRedDb = cr * dsRedDb + (1.f - cr) * target;
        maxRed = juce::jmax (maxRed, dsRedDb);

        const float g = juce::Decibels::decibelsToGain (-dsRedDb);

        float monoIn = 0.f, monoOut = 0.f;

        for (int c = 0; c < nCh; ++c)
        {
            const float wet = y[c] - band[c] * (1.f - g);
            float out = xin[c] * (1.f - mx) + wet * mx;

            if (listen)
                out = band[c];           // escuchar solo la zona de las "eses"

            out *= og;
            if (safe) out = softLimit (out);
            if (! std::isfinite (out)) out = 0.f;

            data[c][i] = out;
            monoIn  += xin[c];
            monoOut += out;
            pkIn  = juce::jmax (pkIn,  std::abs (xin[c]));
            pkOut = juce::jmax (pkOut, std::abs (out));
        }

        anaIn.push  (monoIn  / (float) nCh);
        anaOut.push (monoOut / (float) nCh);

        lfoPhase += lfoInc;
        if (lfoPhase > twoPi) lfoPhase -= twoPi;
    }

    deessReductionDb.store (maxRed);
    airLevelDb.store (10.f * std::log10 ((float) (airSq / (double) juce::jmax (1, n * nCh)) + 1.0e-12f));
    inPeak.store  (juce::jmax (inPeak.load(),  pkIn));
    outPeak.store (juce::jmax (outPeak.load(), pkOut));
}

//==============================================================================
juce::AudioProcessorEditor* SuspiAirProcessor::createEditor()
{
    return new SuspiAirEditor (*this);
}

void SuspiAirProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SuspiAirProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SuspiAirProcessor();
}

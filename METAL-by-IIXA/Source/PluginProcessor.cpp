#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    constexpr double kTwoPi = 6.283185307179586476925286766559;

    // Identidad hasta 0.7, despues compresion suave hacia 1.0
    inline float softClip (float x)
    {
        constexpr float t = 0.7f;
        const float a = std::abs (x);
        if (a <= t) return x;
        const float o = t + (1.f - t) * std::tanh ((a - t) / (1.f - t));
        return x < 0.f ? -o : o;
    }

    // Lectura con interpolacion Hermite (delay fraccionario >= 3 muestras)
    inline float readHermite (const float* b, int mask, int w, float delay)
    {
        const int   di = (int) delay;
        const float t  = delay - (float) di;
        const float xm1 = b[(w - di + 1) & mask];
        const float x0  = b[(w - di)     & mask];
        const float x1  = b[(w - di - 1) & mask];
        const float x2  = b[(w - di - 2) & mask];
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }

    // Retardo de fase (en muestras) de un allpass H=(g+z^-1)/(1+g z^-1) a w
    inline double apPhaseDelay (double g, double w)
    {
        const double c = std::cos (w), s = std::sin (w);
        const double ph = std::atan2 (-s, g + c) - std::atan2 (-g * s, 1.0 + g * c);
        return -ph / w;
    }

    // Retardo de fase de un paso bajo de un polo y = (1-a)x + a y[-1]
    inline double lpPhaseDelay (double a, double w)
    {
        return std::atan2 (a * std::sin (w), 1.0 - a * std::cos (w)) / w;
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout MetalProcessor::createLayout()
{
    using APF   = juce::AudioParameterFloat;
    using Attr  = juce::AudioParameterFloatAttributes;
    using Range = juce::NormalisableRange<float>;

    auto pct = [] (float v, int) { return juce::String (juce::roundToInt (v * 100.f)) + "%"; };

    juce::AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<APF> (juce::ParameterID { "pitch", 1 }, "Pitch", Range (0.f, 72.f, 1.f), 24.f,
           Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)); })));

    l.add (std::make_unique<APF> (juce::ParameterID { "fine", 1 }, "Fine", Range (-100.f, 100.f, 0.1f), 0.f,
           Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (v >= 0.f ? "+" : "") + juce::String (v, 1); })));

    l.add (std::make_unique<APF> (juce::ParameterID { "feedback", 1 }, "Feedback", Range (0.f, 1.f, 0.001f), 0.85f, Attr().withStringFromValueFunction (pct)));
    l.add (std::make_unique<APF> (juce::ParameterID { "filter", 1 },   "Filter",   Range (0.f, 1.f, 0.001f), 1.0f,  Attr().withStringFromValueFunction (pct)));
    l.add (std::make_unique<APF> (juce::ParameterID { "grunge", 1 },   "Grunge",   Range (0.f, 1.f, 0.001f), 0.24f, Attr().withStringFromValueFunction (pct)));
    l.add (std::make_unique<APF> (juce::ParameterID { "grit", 1 },     "Grit",     Range (0.f, 1.f, 0.001f), 0.24f, Attr().withStringFromValueFunction (pct)));
    l.add (std::make_unique<APF> (juce::ParameterID { "dry", 1 },      "Dry",      Range (0.f, 1.f, 0.001f), 1.0f,  Attr().withStringFromValueFunction (pct)));
    l.add (std::make_unique<APF> (juce::ParameterID { "wet", 1 },      "Wet",      Range (0.f, 1.f, 0.001f), 1.0f,  Attr().withStringFromValueFunction (pct)));
    return l;
}

MetalProcessor::MetalProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pPitch    = apvts.getRawParameterValue ("pitch");
    pFine     = apvts.getRawParameterValue ("fine");
    pFeedback = apvts.getRawParameterValue ("feedback");
    pFilter   = apvts.getRawParameterValue ("filter");
    pGrunge   = apvts.getRawParameterValue ("grunge");
    pGrit     = apvts.getRawParameterValue ("grit");
    pDry      = apvts.getRawParameterValue ("dry");
    pWet      = apvts.getRawParameterValue ("wet");
}

bool MetalProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto& in  = l.getMainInputChannelSet();
    const auto& out = l.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void MetalProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    bufSize = juce::nextPowerOfTwo ((int) (sr / 20.0) + 16);
    bufMask = bufSize - 1;

    for (auto& c : ch)
    {
        c.buf.assign ((size_t) bufSize, 0.f);
        c.w = 0; c.lp = c.ap1 = c.ap2 = c.dcx = c.dcy = 0.f;
    }

    auto init = [this] (juce::SmoothedValue<float>& s, float v, double t)
    {
        s.reset (sr, t);
        s.setCurrentAndTargetValue (v);
    };
    init (sPitch,  pPitch->load() + pFine->load() * 0.01f, 0.05);
    init (sFb,     pFeedback->load(), 0.03);
    init (sFilter, pFilter->load(),   0.03);
    init (sGrunge, pGrunge->load(),   0.03);
    init (sGrit,   pGrit->load(),     0.03);
    init (sDry,    pDry->load(),      0.02);
    init (sWet,    pWet->load(),      0.02);
    outLevel.store (0.f);
}

void MetalProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n   = buffer.getNumSamples();
    const int nCh = juce::jmin (2, buffer.getNumChannels());
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, n);

    sPitch .setTargetValue (pPitch->load() + pFine->load() * 0.01f);
    sFb    .setTargetValue (pFeedback->load());
    sFilter.setTargetValue (pFilter->load());
    sGrunge.setTargetValue (pGrunge->load());
    sGrit  .setTargetValue (pGrit->load());
    sDry   .setTargetValue (pDry->load());
    sWet   .setTargetValue (pWet->load());

    float* data[2] = { buffer.getWritePointer (0), nCh > 1 ? buffer.getWritePointer (1) : nullptr };
    const double dcR = 1.0 - kTwoPi * 8.0 / sr;
    const float  R   = (float) dcR;
    float peak = 0.f;

    for (int i = 0; i < n; ++i)
    {
        const float semis  = sPitch.getNextValue();
        const float fb     = sFb.getNextValue() * 0.985f;
        const float filt   = sFilter.getNextValue();
        const float grunge = sGrunge.getNextValue();
        const float grit   = sGrit.getNextValue();
        const float dry    = sDry.getNextValue();
        const float wet    = sWet.getNextValue();

        // --- parametros derivados --------------------------------------------
        const double f0 = 27.5 * std::pow (2.0, (double) semis / 12.0);   // 0 -> A0
        const double w0 = kTwoPi * f0 / sr;

        const double cutoff = juce::jmin (200.0 * std::pow (100.0, (double) filt), sr * 0.45);
        const double a      = std::exp (-kTwoPi * cutoff / sr);

        const float g1 = 0.95f * grit;   // dispersion: dos allpass en el bucle
        const float g2 = 0.70f * grit;

        // Compensa el retardo de fase de los filtros del bucle en la fundamental,
        // asi el resonador sigue afinado y solo los armonicos se desplazan.
        const double comp = lpPhaseDelay (a, w0) + apPhaseDelay (g1, w0) + apPhaseDelay (g2, w0);
        const float  D    = (float) juce::jlimit (3.0, (double) (bufSize - 8), sr / f0 - comp);

        const float fA   = (float) a;
        const float gIn  = std::sqrt (juce::jmax (0.f, 1.f - fb * fb));  // normaliza energia
        const float dl   = 1.f + 20.f * grunge * grunge;                 // saturacion en bucle
        const float idl  = 1.f / dl;
        const float dOut = 1.f + 7.f * grunge;                           // saturacion de salida
        const float iSq  = 1.f / std::sqrt (dOut);
        const float sMix = juce::jmin (1.f, grunge * 5.f);

        for (int c = 0; c < nCh; ++c)
        {
            auto& s = ch[c];
            const float in = data[c][i];

            float x = readHermite (s.buf.data(), bufMask, s.w, D);

            // dispersion (inarmonicidad / metalico)
            float y = g1 * x + s.ap1;  s.ap1 = x - g1 * y;  x = y;
            y       = g2 * x + s.ap2;  s.ap2 = x - g2 * y;  x = y;

            // brillo del bucle
            s.lp = (1.f - fA) * x + fA * s.lp;  x = s.lp;

            // bloqueo de DC
            const float yd = x - s.dcx + R * s.dcy;  s.dcx = x;  s.dcy = yd;  x = yd;

            // grunge: saturacion tanh dentro del bucle
            x = std::tanh (dl * x) * idl;

            const float wv = in * gIn + fb * x;
            s.buf[(size_t) s.w] = wv;
            s.w = (s.w + 1) & bufMask;

            // etapa de salida (engrosa)
            const float sat = std::tanh (dOut * wv) * iSq;
            float wetS = wv + (sat - wv) * sMix;
            wetS = softClip (wetS);

            peak = juce::jmax (peak, std::abs (wetS));
            data[c][i] = in * dry + wetS * wet;
        }
    }

    outLevel.store (juce::jmax (peak, outLevel.load() * 0.85f));
}

juce::AudioProcessorEditor* MetalProcessor::createEditor() { return new MetalEditor (*this); }

void MetalProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void MetalProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MetalProcessor(); }

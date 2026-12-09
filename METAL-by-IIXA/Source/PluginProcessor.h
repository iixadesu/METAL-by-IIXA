#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>

// METAL by IIXA
// Resonador de modelado fisico: delay con realimentacion (cuerda/tubo) con
//  - Pitch/Fine : longitud del delay = afinacion del resonador (compensada)
//  - Feedback   : ganancia del bucle
//  - Filter     : paso bajo en el bucle (brillo)
//  - Grit       : dispersion (2 allpass en el bucle) -> parciales inarmonicos / metalico
//  - Grunge     : saturacion tanh en el bucle (+ etapa de salida)
class MetalProcessor : public juce::AudioProcessor
{
public:
    MetalProcessor();
    ~MetalProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "METAL by IIXA"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outLevel { 0.0f };   // para la visualizacion

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct Channel
    {
        std::vector<float> buf;
        int   w = 0;
        float lp = 0.f, ap1 = 0.f, ap2 = 0.f, dcx = 0.f, dcy = 0.f;
    };
    Channel ch[2];
    int    bufSize = 0, bufMask = 0;
    double sr = 44100.0;

    std::atomic<float> *pPitch, *pFine, *pFeedback, *pFilter, *pGrunge, *pGrit, *pDry, *pWet;
    juce::SmoothedValue<float> sPitch, sFb, sFilter, sGrunge, sGrit, sDry, sWet;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MetalProcessor)
};

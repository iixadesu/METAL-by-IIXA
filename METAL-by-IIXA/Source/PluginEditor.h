#pragma once
#include "PluginProcessor.h"
#include "MetalLookAndFeel.h"

// Visual central: anillos de puntos pequenos con poca opacidad.
// Los radios se vuelven inarmonicos con Grit, el jitter crece con Grunge,
// el brillo sigue al nivel de salida.
class VisualPanel : public juce::Component, private juce::Timer
{
public:
    explicit VisualPanel (MetalProcessor& p);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override { ++frame; repaint(); }
    MetalProcessor& proc;
    int frame = 0;
};

class MetalEditor : public juce::AudioProcessorEditor
{
public:
    explicit MetalEditor (MetalProcessor&);
    ~MetalEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    void setupBar  (juce::Slider&, const juce::String& name, const juce::String& id = {});
    void setupChip (juce::Slider&, const juce::String& name, const juce::String& id = {});

    MetalProcessor& proc;
    metal::MetalLookAndFeel laf;     // declarado primero: se destruye el ultimo
    VisualPanel visual;

    juce::Slider pitchS, fineS, feedbackS, filterS, grungeS, gritS, dryS, wetS;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    SA pitchA, fineA, feedbackA, filterA, grungeA, gritA, dryA, wetA;

    juce::Image grain;
    juce::Rectangle<int> visRect, pitchPanel, grungePanel, gritPanel, card;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MetalEditor)
};

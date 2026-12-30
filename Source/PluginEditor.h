#pragma once
#include "PluginProcessor.h"

struct IronLook : juce::LookAndFeel_V4
{
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

// Lienzo de 1536 x 1024: las mismas coordenadas que la imagen de referencia
struct Panel : juce::Component, private juce::Timer
{
    explicit Panel (IronProcessor&);
    ~Panel() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void timerCallback() override;
    void preset (int);
    void drawStatic (juce::Graphics&);
    juce::Image cache;

    IronProcessor& iron;
    IronLook look;
    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> links;
    juce::ComboBox presets;
    float in[2] {}, out[2] {}, gr = 0, vu = -20, glow[3] {}, spin = 0;
};

struct IronEditor : juce::AudioProcessorEditor
{
    explicit IronEditor (IronProcessor&);
    Panel panel;
};

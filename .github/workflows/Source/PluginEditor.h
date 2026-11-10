#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "Layout.h"

// One image-based knob: a static body image with a pointer image rotated on top.
class Knob : public juce::Component
{
public:
    Knob (juce::RangedAudioParameter&, Layout::Kind, juce::Image body, juce::Image pointer);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    juce::String valueText() const { return param.getCurrentValueAsText(); }
    bool isDragging() const { return dragging; }
    Layout::Kind getKind() const { return kind; }

    std::function<void (Knob&)> onChange, onDragStateChanged, onWheel;

private:
    float angleRadians() const;
    void setNorm (float newNorm, bool asGesture);

    juce::RangedAudioParameter& param;
    Layout::Kind kind;
    juce::Image body, pointer;
    juce::ParameterAttachment attachment;
    float norm = 0.0f;

    bool dragging = false, lastShift = false;
    float dragStartY = 0.0f, dragStartNorm = 0.0f;
};

class SunsetterEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SunsetterEditor (SunsetterProcessor&);
    ~SunsetterEditor() override = default;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override {}

private:
    void timerCallback() override;
    juce::Rectangle<int> readoutBounds (Knob&) const;
    juce::Rectangle<int> typeLabelBounds (Knob&) const;

    SunsetterProcessor& proc;
    juce::Image background;
    juce::Font labelFont { juce::FontOptions() }, readoutFont { juce::FontOptions() };
    std::vector<std::unique_ptr<Knob>> knobs;
    Knob* readoutKnob = nullptr;     // knob whose value bubble is showing

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SunsetterEditor)
};

#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    juce::Image loadImage (const void* data, int size) { return juce::ImageCache::getFromMemory (data, size); }

    juce::Font loadFont (const void* data, size_t size, float height)
    {
        auto tf = juce::Typeface::createSystemTypefaceFor (data, size);
        return juce::Font (juce::FontOptions (tf).withHeight (height));
    }

    constexpr float dragPixelsFull = 200.0f;   // drag distance for the full range
    constexpr float dragPixelsFine = 1000.0f;  // with Shift held
    constexpr float typeStepPixels = 22.0f;    // drag distance per Type stop
}

// =============================================================================== Knob
Knob::Knob (juce::RangedAudioParameter& p, Layout::Kind k, juce::Image b, juce::Image ptr)
    : param (p), kind (k), body (std::move (b)), pointer (std::move (ptr)),
      attachment (p, [this] (float v)
                  {
                      norm = param.convertTo0to1 (v);
                      repaint();
                      if (onChange) onChange (*this);
                  })
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    attachment.sendInitialUpdate();
}

float Knob::angleRadians() const
{
    float deg;
    if (kind == Layout::Kind::Type)
    {
        const int idx = juce::jlimit (0, 4, juce::roundToInt (norm * 4.0f));
        deg = Layout::typeStopsDeg[idx];
    }
    else
    {
        const float sweep = kind == Layout::Kind::Small ? Layout::smallSweepDeg : Layout::largeSweepDeg;
        deg = -sweep + 2.0f * sweep * norm;
    }
    return juce::degreesToRadians (deg);
}

void Knob::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    const auto r = getLocalBounds().toFloat();
    g.drawImage (body, r, juce::RectanglePlacement::stretchToFit);

    const float s = r.getWidth() / (float) pointer.getWidth();
    g.drawImageTransformed (pointer, juce::AffineTransform::scale (s)
                                         .rotated (angleRadians(), r.getCentreX(), r.getCentreY()));
}

void Knob::setNorm (float newNorm, bool asGesture)
{
    newNorm = juce::jlimit (0.0f, 1.0f, newNorm);
    const float value = param.convertFrom0to1 (newNorm);
    if (asGesture) attachment.setValueAsPartOfGesture (value);
    else           attachment.setValueAsCompleteGesture (value);
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    dragging = true;
    lastShift = e.mods.isShiftDown();
    dragStartY = (float) e.position.y;
    dragStartNorm = norm;
    attachment.beginGesture();
    if (onDragStateChanged) onDragStateChanged (*this);
}

void Knob::mouseDrag (const juce::MouseEvent& e)
{
    const bool shift = e.mods.isShiftDown();
    if (shift != lastShift)          // re-anchor so switching fine mode never jumps
    {
        lastShift = shift;
        dragStartY = (float) e.position.y;
        dragStartNorm = norm;
    }
    const float dy = dragStartY - (float) e.position.y;

    if (kind == Layout::Kind::Type)
    {
        const int startIdx = juce::roundToInt (dragStartNorm * 4.0f);
        const int idx = juce::jlimit (0, 4, startIdx + juce::roundToInt (dy / typeStepPixels));
        setNorm ((float) idx / 4.0f, true);
    }
    else
    {
        setNorm (dragStartNorm + dy / (shift ? dragPixelsFine : dragPixelsFull), true);
    }
}

void Knob::mouseUp (const juce::MouseEvent&)
{
    attachment.endGesture();
    dragging = false;
    if (onDragStateChanged) onDragStateChanged (*this);
}

void Knob::mouseDoubleClick (const juce::MouseEvent&)
{
    setNorm (param.getDefaultValue(), false);
}

void Knob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (kind == Layout::Kind::Type)
    {
        const int idx = juce::roundToInt (norm * 4.0f) + (w.deltaY > 0 ? 1 : -1);
        setNorm ((float) juce::jlimit (0, 4, idx) / 4.0f, false);
    }
    else
    {
        setNorm (norm + w.deltaY * (e.mods.isShiftDown() ? 0.05f : 0.25f), false);
    }
    if (onWheel) onWheel (*this);
}

// =============================================================================== Editor
SunsetterEditor::SunsetterEditor (SunsetterProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    background = loadImage (BinaryData::background_png, BinaryData::background_pngSize);
    labelFont   = loadFont (BinaryData::LexendSemiBold_ttf, (size_t) BinaryData::LexendSemiBold_ttfSize, 12.0f)
                      .withExtraKerningFactor (0.12f);
    readoutFont = loadFont (BinaryData::LexendSemiBold_ttf, (size_t) BinaryData::LexendSemiBold_ttfSize, 14.0f);

    const auto creamBody  = loadImage (BinaryData::knob_cream_body_png,     BinaryData::knob_cream_body_pngSize);
    const auto creamPtr   = loadImage (BinaryData::knob_cream_pointer_png,  BinaryData::knob_cream_pointer_pngSize);
    const auto orangeBody = loadImage (BinaryData::knob_orange_body_png,    BinaryData::knob_orange_body_pngSize);
    const auto orangePtr  = loadImage (BinaryData::knob_orange_pointer_png, BinaryData::knob_orange_pointer_pngSize);

    for (const auto& k : Layout::knobs)
    {
        auto* param = dynamic_cast<juce::RangedAudioParameter*> (p.getState().getParameter (k.paramID));
        jassert (param != nullptr);          // Layout.h and Sunsetter.dsp must use the same names
        if (param == nullptr) continue;

        const bool cream = k.kind == Layout::Kind::Small;
        auto knob = std::make_unique<Knob> (*param, k.kind, cream ? creamBody : orangeBody, cream ? creamPtr : orangePtr);
        knob->setBounds (juce::Rectangle<float> (k.size, k.size).withCentre ({ k.x, k.y }).toNearestInt());

        knob->onChange = [this] (Knob& kn)
        {
            if (kn.getKind() == Layout::Kind::Type) repaint (typeLabelBounds (kn));
            if (readoutKnob == &kn)                 repaint (readoutBounds (kn));
        };
        knob->onDragStateChanged = [this] (Knob& kn)
        {
            if (readoutKnob != nullptr) repaint (readoutBounds (*readoutKnob));
            readoutKnob = kn.isDragging() && kn.getKind() != Layout::Kind::Type ? &kn : nullptr;
            if (readoutKnob != nullptr) repaint (readoutBounds (kn));
        };
        knob->onWheel = [this] (Knob& kn)
        {
            if (kn.getKind() == Layout::Kind::Type) return;
            if (readoutKnob != nullptr) repaint (readoutBounds (*readoutKnob));
            readoutKnob = &kn;
            repaint (readoutBounds (kn));
            startTimer (700);               // hide the bubble shortly after scrolling stops
        };

        addAndMakeVisible (*knob);
        knobs.push_back (std::move (knob));
    }

    setSize (Layout::width, Layout::height);
}

juce::Rectangle<int> SunsetterEditor::typeLabelBounds (Knob& k) const
{
    const auto b = k.getBounds();
    return { b.getCentreX() - 50, b.getBottom() + 1, 100, 16 };
}

juce::Rectangle<int> SunsetterEditor::readoutBounds (Knob& k) const
{
    const auto b = k.getBounds();
    return { b.getCentreX() - 45, b.getY() - 22, 90, 24 };
}

void SunsetterEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);

    // Type names under the orange Type knobs
    g.setFont (labelFont);
    g.setColour (juce::Colour (0xff2b2724));
    for (auto& k : knobs)
        if (k->getKind() == Layout::Kind::Type)
            g.drawText (k->valueText().toUpperCase(), typeLabelBounds (*k), juce::Justification::centred, false);
}

void SunsetterEditor::paintOverChildren (juce::Graphics& g)
{
    if (readoutKnob == nullptr) return;

    const auto text = readoutKnob->valueText();
    const auto area = readoutBounds (*readoutKnob).toFloat();
    const float w = juce::GlyphArrangement::getStringWidth (readoutFont, text) + 16.0f;
    const auto pill = juce::Rectangle<float> (w, 20.0f).withCentre ({ area.getCentreX(), area.getBottom() - 11.0f });

    g.setColour (juce::Colour (0xdc181614));
    g.fillRoundedRectangle (pill, 10.0f);
    g.setColour (juce::Colours::white);
    g.setFont (readoutFont);
    g.drawText (text, pill, juce::Justification::centred, false);
}

void SunsetterEditor::timerCallback()
{
    stopTimer();
    if (readoutKnob != nullptr && ! readoutKnob->isDragging())
    {
        repaint (readoutBounds (*readoutKnob));
        readoutKnob = nullptr;
    }
}

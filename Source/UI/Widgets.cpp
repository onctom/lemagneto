#include "Widgets.h"

#include <cmath>

namespace lemagneto
{
using namespace theme;

namespace
{
constexpr float kKnobRadius = 17.0f;
constexpr float kKnobCentreY = 23.0f;
constexpr float kTwoPi = 6.28318530717958647692f;

juce::String safeFormat (const std::function<juce::String (double)>& formatter, double v, int decimals = 2)
{
    if (formatter != nullptr)
        return formatter (v);
    return juce::String (v, decimals);
}

juce::ColourGradient verticalGradient (juce::Colour top, juce::Colour bottom, juce::Rectangle<float> r)
{
    return juce::ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false);
}

juce::Point<float> polar (float cx, float cy, float radius, float degrees)
{
    const float a = juce::degreesToRadians (degrees);
    return { cx + std::sin (a) * radius, cy - std::cos (a) * radius };
}

/** Draws a short white caption and a value on a dark silkscreen plate under a control. */
void drawLabelAndValue (juce::Graphics& g, juce::Rectangle<float> line, const juce::String& caption,
                        const juce::String& value, juce::Colour valueColour, bool showValue = true,
                        juce::Justification captionJustification = juce::Justification::centredLeft)
{
    // Dark plate masks the printed skin label beneath and keeps white lettering crisp.
    const auto plate = line.reduced (0.0f, 0.0f).withTrimmedTop (-1.0f).withTrimmedBottom (-1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.70f));
    g.fillRoundedRectangle (plate, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (plate, 3.0f, 0.8f);

    const auto inner = line.reduced (2.5f, 0.0f);
    const bool hasValue = showValue && value.isNotEmpty();

    if (! hasValue)
    {
        drawSilkText (g, caption, inner, 8.8f, juce::Colours::white, captionJustification, 0.06f, true);
        return;
    }

    float captionHeight = 8.8f;
    float valueHeight = 8.5f;
    auto measure = [&] (float& cw, float& vw)
    {
        cw = juce::GlyphArrangement::getStringWidth (theme::font (captionHeight, 2, 0.05f), caption);
        vw = juce::GlyphArrangement::getStringWidth (theme::font (valueHeight, 1, 0.02f), value);
    };

    const float gap = 2.5f;
    float cw = 0.0f, vw = 0.0f;
    measure (cw, vw);
    if (cw + vw + gap > inner.getWidth())
    {
        // Squeeze both sizes a little, preferring to keep the value fully readable.
        const float over = (cw + vw + gap) - inner.getWidth();
        const float shrink = juce::jmin (1.0f, inner.getWidth() / juce::jmax (1.0f, cw + vw + gap));
        captionHeight = juce::jmax (7.0f, captionHeight * shrink);
        valueHeight = juce::jmax (6.8f, valueHeight * shrink);
        measure (cw, vw);
        const float valueSpace = juce::jmax (8.0f, inner.getWidth() - gap - juce::jmin (cw, inner.getWidth() * 0.42f));
        if (vw > valueSpace)
        {
            valueHeight = juce::jmax (6.2f, valueHeight * valueSpace / vw);
            measure (cw, vw);
        }
        const float captionSpace = juce::jmax (4.0f, inner.getWidth() - gap - vw);
        if (cw > captionSpace)
        {
            captionHeight = juce::jmax (6.4f, captionHeight * captionSpace / cw);
            measure (cw, vw);
        }
        juce::ignoreUnused (over);
    }

    const auto captionArea = inner.withWidth (juce::jmax (4.0f, cw + 1.0f));
    const auto valueArea = inner;

    g.setFont (theme::font (captionHeight, 2, 0.05f));
    g.setColour (juce::Colours::white);
    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (captionArea.expanded (0.0f, 1.0f).getSmallestIntegerContainer());
        g.drawText (caption, captionArea, juce::Justification::centredLeft, false);
    }

    g.setFont (theme::font (valueHeight, 1, 0.02f));
    g.setColour (valueColour);
    g.drawText (value, valueArea, juce::Justification::centredRight, false);
}

juce::String modeShortName (TransportMode mode)
{
    switch (mode)
    {
        case TransportMode::stopped:   return "STOPPED";
        case TransportMode::playing:   return "PLAYING";
        case TransportMode::countIn:   return "COUNT-IN";
        case TransportMode::recording: return "RECORDING";
    }
    return "STOPPED";
}

juce::Colour modeColour (TransportMode mode)
{
    switch (mode)
    {
        case TransportMode::stopped:   return juce::Colour (0xffd6d0c4);
        case TransportMode::playing:   return vfdMint;
        case TransportMode::countIn:   return amber;
        case TransportMode::recording: return recordRed;
    }
    return vfdMint;
}

juce::String formatTimecode (double seconds)
{
    seconds = juce::jmax (0.0, seconds);
    const int minutes = static_cast<int> (seconds / 60.0);
    const double rem = seconds - static_cast<double> (minutes) * 60.0;
    const int whole = static_cast<int> (rem);
    const int centis = static_cast<int> ((rem - static_cast<double> (whole)) * 100.0 + 0.5);
    int cs = juce::jmin (99, centis);
    int secs = whole;
    if (cs >= 100) { cs = 0; ++secs; }
    if (secs >= 60) { secs = 0; }
    return juce::String (minutes).paddedLeft ('0', 2) + ":"
         + juce::String (secs).paddedLeft ('0', 2) + "."
         + juce::String (cs).paddedLeft ('0', 2);
}

float positionForDbLandmark (float db)
{
    const float norm = juce::jlimit (0.0f, 1.0f, (db - faderMinDb) / (faderMaxDb - faderMinDb));
    return std::pow (norm, faderTaper);
}
} // namespace

//==============================================================================
void drawSilkText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                   float height, juce::Colour colour, juce::Justification justification,
                   float kerning, bool bold)
{
    g.setFont (theme::font (height, bold ? 2 : 1, kerning));
    g.setColour (juce::Colours::black.withAlpha (0.55f * colour.getFloatAlpha()));
    g.drawText (text, area.translated (0.0f, 0.9f), justification, false);
    g.setColour (colour);
    g.drawText (text, area, justification, false);
}

//==============================================================================
LabeledKnob3D::LabeledKnob3D (juce::String labelText, double minimum, double maximum, double initialValue,
                              double stepValue, std::function<juce::String (double)> formatter)
    : label (std::move (labelText)),
      minValue (minimum),
      maxValue (maximum),
      defaultValue (initialValue),
      step (stepValue > 0.0 ? stepValue : 0.01),
      value (juce::jlimit (minimum, maximum, initialValue)),
      valueFormatter (std::move (formatter))
{
    setRepaintsOnMouseActivity (true);
    updateTooltip();
}

void LabeledKnob3D::setLabel (juce::String newLabel)
{
    label = std::move (newLabel);
    updateTooltip();
    repaint();
}

void LabeledKnob3D::setValueFormatter (std::function<juce::String (double)> formatter)
{
    valueFormatter = std::move (formatter);
    updateTooltip();
    repaint();
}

void LabeledKnob3D::setSkewFactor (double factor)
{
    skew = juce::jlimit (0.25, 4.0, factor);
    repaint();
}

void LabeledKnob3D::setAccentColour (juce::Colour colour)
{
    accent = colour;
    repaint();
}

void LabeledKnob3D::setShowValue (bool shouldShow)
{
    showValue = shouldShow;
    repaint();
}

void LabeledKnob3D::setDetentNames (const juce::StringArray& names)
{
    detentNames = names;
    detentMode = ! names.isEmpty();
    if (detentMode)
    {
        minValue = 0.0;
        maxValue = static_cast<double> (juce::jmax (1, names.size() - 1));
        step = 1.0;
        defaultValue = 0.0;
        skew = 1.0;
        value = juce::jlimit (minValue, maxValue, std::round (value));
        valueFormatter = [this] (double v)
        {
            const int index = juce::jlimit (0, juce::jmax (0, detentNames.size() - 1), static_cast<int> (std::llround (v)));
            return detentNames.isEmpty() ? juce::String() : detentNames[index];
        };
    }
    updateTooltip();
    repaint();
}

void LabeledKnob3D::setValue (double newValue, juce::NotificationType notification)
{
    newValue = juce::jlimit (minValue, maxValue, newValue);
    if (detentMode)
        newValue = std::round (newValue);
    else
        newValue = juce::jlimit (minValue, maxValue, minValue + std::round ((newValue - minValue) / step) * step);

    if (std::abs (newValue - value) < 1.0e-9)
        return;

    value = newValue;
    updateTooltip();
    repaint();

    if (notification != juce::dontSendNotification && onValueChange != nullptr)
        onValueChange (value);
}

double LabeledKnob3D::normalise (double v) const noexcept
{
    if (maxValue <= minValue)
        return 0.0;
    return juce::jlimit (0.0, 1.0, (v - minValue) / (maxValue - minValue));
}

double LabeledKnob3D::valueToProportion (double v) const noexcept
{
    return std::pow (normalise (v), skew);
}

double LabeledKnob3D::proportionToValue (double p) const noexcept
{
    p = juce::jlimit (0.0, 1.0, p);
    const double raw = minValue + (maxValue - minValue) * std::pow (p, 1.0 / skew);
    if (detentMode)
        return juce::jlimit (minValue, maxValue, std::round (raw));
    return minValue + std::round ((raw - minValue) / step) * step;
}

void LabeledKnob3D::updateTooltip()
{
    setTooltip (label + ": " + safeFormat (valueFormatter, value)
                + (detentMode ? "  -  click to choose, right-click for track options."
                              : "  -  drag to adjust, double-click to reset, right-click for options."));
    setMouseCursor (detentMode ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::UpDownResizeCursor);
}

void LabeledKnob3D::showDetentMenu()
{
    if (! detentMode || detentNames.isEmpty())
        return;

    juce::PopupMenu menu;
    const int current = static_cast<int> (std::llround (value));
    for (int i = 0; i < detentNames.size(); ++i)
        menu.addItem (i + 1, detentNames[i], true, i == current);

    juce::Component::SafePointer<LabeledKnob3D> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                        [safe] (int result)
                        {
                            if (safe != nullptr && result > 0)
                                safe->setValue (static_cast<double> (result - 1), juce::sendNotificationSync);
                        });
}

void LabeledKnob3D::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float cx = bounds.getCentreX();
    const float cy = kKnobCentreY;
    const float r = kKnobRadius;
    const float norm = static_cast<float> (valueToProportion (value));

    // Soft cast shadow on the brushed panel.
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillEllipse (cx - r * 1.05f, cy - r * 0.78f + 3.5f, r * 2.1f, r * 1.85f);

    // Calibration ticks around the knob.
    const int tickCount = 11;
    for (int i = 0; i < tickCount; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (tickCount - 1);
        const float deg = -135.0f + 270.0f * t;
        const bool passed = t <= norm + 0.001f;
        const float inner = r + 2.6f;
        const float outer = inner + (i % 5 == 0 ? 3.6f : 2.1f);
        const auto a = polar (cx, cy, inner, deg);
        const auto b = polar (cx, cy, outer, deg);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawLine (a.x, a.y + 0.8f, b.x, b.y + 0.8f, 1.4f);
        g.setColour (passed ? accent.withAlpha (hovered ? 0.98f : 0.88f) : juce::Colours::white.withAlpha (0.62f));
        g.drawLine (a.x, a.y, b.x, b.y, i % 5 == 0 ? 1.8f : 1.3f);
    }

    // Outer machined collar.
    {
        juce::ColourGradient collar (juce::Colour (0xff8a8780), cx - r, cy - r,
                                     juce::Colour (0xff121110), cx + r, cy + r, false);
        collar.addColour (0.45, juce::Colour (0xff4b4944));
        g.setGradientFill (collar);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.72f));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }

    // Knurled skirt with fine flutes.
    {
        const float sr = r - 1.8f;
        juce::ColourGradient skirt (juce::Colour (0xff4d4b46), cx - sr, cy - sr,
                                    juce::Colour (0xff0e0d0c), cx + sr, cy + sr, false);
        g.setGradientFill (skirt);
        g.fillEllipse (cx - sr, cy - sr, sr * 2.0f, sr * 2.0f);

        for (int i = 0; i < 40; ++i)
        {
            const float deg = static_cast<float> (i) * 360.0f / 40.0f;
            const auto a = polar (cx, cy, sr - 3.6f, deg);
            const auto b = polar (cx, cy, sr - 0.4f, deg);
            g.setColour (i % 2 == 0 ? juce::Colours::white.withAlpha (0.10f) : juce::Colours::black.withAlpha (0.36f));
            g.drawLine (a.x, a.y, b.x, b.y, 0.9f);
        }
    }

    // Glossy cap with a turned-metal sheen.
    {
        const float cr = r - 4.4f;
        juce::ColourGradient cap (juce::Colour (0xff615e58), cx - cr * 0.75f, cy - cr * 0.8f,
                                  juce::Colour (0xff141312), cx + cr * 0.8f, cy + cr, true);
        cap.addColour (0.42, juce::Colour (0xff35332f));
        g.setGradientFill (cap);
        g.fillEllipse (cx - cr, cy - cr, cr * 2.0f, cr * 2.0f);

        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.drawEllipse (cx - cr + 0.8f, cy - cr + 0.8f, cr * 2.0f - 1.6f, cr * 2.0f - 1.6f, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.drawEllipse (cx - cr, cy - cr, cr * 2.0f, cr * 2.0f, 1.1f);

        // Curved glass reflection in the upper-left quadrant.
        juce::Path sheen;
        sheen.addCentredArc (cx, cy, cr - 3.2f, cr - 3.2f, 0.0f, juce::degreesToRadians (-158.0f),
                             juce::degreesToRadians (-62.0f), true);
        g.setColour (juce::Colours::white.withAlpha (0.20f));
        g.strokePath (sheen, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Pointer line.
    {
        const float deg = -135.0f + 270.0f * norm;
        const auto tip = polar (cx, cy, r - 4.5f, deg);
        const auto root = polar (cx, cy, 3.2f, deg);
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.drawLine (root.x + 0.8f, root.y + 1.0f, tip.x + 0.8f, tip.y + 1.0f, 3.0f);
        g.setColour (detentMode ? accent.brighter (0.25f) : juce::Colour (0xfff4efe4));
        g.drawLine (root.x, root.y, tip.x, tip.y, 2.5f);
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.fillEllipse (tip.x - 1.4f, tip.y - 1.4f, 2.8f, 2.8f);
    }

    // White caption and value under the knob.
    const juce::Rectangle<float> line (3.0f, cy + 19.0f, bounds.getWidth() - 6.0f, 13.0f);
    drawLabelAndValue (g, line, label, safeFormat (valueFormatter, value), accent.brighter (0.25f), showValue);
}

void LabeledKnob3D::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onPopupMenu != nullptr)
            onPopupMenu();
        return;
    }

    if (detentMode)
    {
        showDetentMenu();
        return;
    }

    dragging = true;
    dragStartValue = value;
    dragStartY = e.position.y;
}

void LabeledKnob3D::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging || detentMode)
        return;

    const float travel = dragStartY - e.position.y;
    const float scale = e.mods.isShiftDown() ? 0.22f : 1.0f;
    const double startP = std::pow (normalise (dragStartValue), skew);
    const double newP = juce::jlimit (0.0, 1.0, startP + static_cast<double> (travel * scale) / 130.0);
    setValue (proportionToValue (newP), juce::sendNotificationSync);
}

void LabeledKnob3D::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
}

void LabeledKnob3D::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || detentMode)
        return;
    setValue (defaultValue, juce::sendNotificationSync);
}

void LabeledKnob3D::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const float delta = std::abs (wheel.deltaY) > 0.0001f ? wheel.deltaY : wheel.deltaX;
    if (std::abs (delta) < 0.0001f)
        return;

    const int dir = delta > 0.0f ? 1 : -1;

    if (detentMode)
    {
        const int count = juce::jmax (1, detentNames.size());
        const int next = (static_cast<int> (std::llround (value)) + dir + count) % count;
        setValue (static_cast<double> (next), juce::sendNotificationSync);
        return;
    }

    const double stepP = e.mods.isShiftDown() ? 0.012 : 0.035;
    const double p = std::pow (normalise (value), skew) + static_cast<double> (dir) * stepP;
    setValue (proportionToValue (juce::jlimit (0.0, 1.0, p)), juce::sendNotificationSync);
}

//==============================================================================
Rocker3D::Rocker3D (juce::String labelText, juce::Colour colour)
    : label (std::move (labelText)), litColour (colour)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip (label + " switch  -  click to toggle, right-click for track options.");
}

void Rocker3D::setLabel (juce::String newLabel)
{
    label = std::move (newLabel);
    setTooltip (label + " switch  -  click to toggle, right-click for track options.");
    repaint();
}

void Rocker3D::setOn (bool shouldBeOn)
{
    if (on != shouldBeOn)
    {
        on = shouldBeOn;
        repaint();
    }
}

void Rocker3D::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float w = 32.0f, h = 20.0f;
    const juce::Rectangle<float> body ((b.getWidth() - w) * 0.5f, 5.0f, w, h);

    // Shadow and housing.
    g.setColour (juce::Colours::black.withAlpha (0.38f));
    g.fillRoundedRectangle (body.translated (0.0f, 2.5f).expanded (0.6f), 4.5f);

    if (on)
    {
        g.setColour (litColour.withAlpha (hovered ? 0.38f : 0.28f));
        g.fillRoundedRectangle (body.expanded (4.0f), 8.0f);
    }

    g.setGradientFill (verticalGradient (juce::Colour (0xff393733), juce::Colour (0xff11100f), body));
    g.fillRoundedRectangle (body, 4.2f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawRoundedRectangle (body, 4.2f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (hovered ? 0.24f : 0.15f));
    g.drawLine (body.getX() + 5.0f, body.getY() + 1.2f, body.getRight() - 5.0f, body.getY() + 1.2f, 0.9f);

    // Illuminated rocker.
    const auto actuator = body.reduced (3.2f, 3.0f);
    const auto top = on ? litColour.brighter (0.28f) : juce::Colour (0xff6b6861);
    const auto bottom = on ? litColour.darker (0.42f) : juce::Colour (0xff242320);
    g.setGradientFill (verticalGradient (top, bottom, actuator));
    g.fillRoundedRectangle (actuator, 2.6f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (actuator, 2.6f, 0.9f);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.55f : 0.25f));
    g.drawLine (actuator.getX() + 3.0f, actuator.getY() + 1.4f, actuator.getRight() - 3.0f, actuator.getY() + 1.4f, 1.0f);

    // Status slit across the top of the housing.
    const juce::Rectangle<float> slit (body.getCentreX() - 6.0f, body.getY() - 1.3f, 12.0f, 2.4f);
    if (on)
    {
        g.setColour (litColour.withAlpha (0.45f));
        g.fillRoundedRectangle (slit.expanded (2.2f), 2.0f);
    }
    g.setColour (on ? litColour.brighter (0.45f) : juce::Colour (0xff1b1a18));
    g.fillRoundedRectangle (slit, 1.2f);

    // White caption on a dark plate under the switch.
    drawLabelAndValue (g, { 0.0f, 26.0f, b.getWidth(), 13.0f }, label, {}, juce::Colours::white,
                       false, juce::Justification::centred);
}

void Rocker3D::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onPopupMenu != nullptr)
            onPopupMenu();
        return;
    }
    pressed = true;
    repaint();
}

void Rocker3D::mouseUp (const juce::MouseEvent& e)
{
    const bool wasPressed = pressed;
    pressed = false;
    repaint();

    if (wasPressed && ! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition()))
    {
        on = ! on;
        repaint();
        if (onClick != nullptr)
            onClick();
    }
}

//==============================================================================
ModeSwitch3D::ModeSwitch3D()
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip ("Track mode: AUDIO records/plays audio, MIDI drives hosted instruments. Right-click for more options.");
}

void ModeSwitch3D::setMidi (bool shouldBeMidi)
{
    if (midi != shouldBeMidi)
    {
        midi = shouldBeMidi;
        repaint();
    }
}

void ModeSwitch3D::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const juce::Rectangle<float> housing (3.0f, 5.0f, b.getWidth() - 6.0f, 20.0f);
    const juce::Rectangle<float> slot = housing.reduced (2.6f, 2.4f);

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (housing.translated (0.0f, 2.2f).expanded (0.4f), 10.0f);
    g.setGradientFill (verticalGradient (juce::Colour (0xff4a4742), juce::Colour (0xff141312), housing));
    g.fillRoundedRectangle (housing, 9.5f);
    g.setColour (juce::Colours::black.withAlpha (0.82f));
    g.drawRoundedRectangle (housing, 9.5f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawLine (housing.getX() + 8.0f, housing.getY() + 1.1f, housing.getRight() - 8.0f, housing.getY() + 1.1f, 0.9f);

    g.setGradientFill (verticalGradient (juce::Colour (0xff0b0b0a), juce::Colour (0xff22201d), slot));
    g.fillRoundedRectangle (slot, 7.5f);
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawRoundedRectangle (slot, 7.5f, 0.9f);

    // Faint captions in the unselected halves.
    g.setFont (theme::font (6.4f, 2, 0.03f));
    g.setColour (juce::Colours::white.withAlpha (midi ? 0.42f : 0.0f));
    g.drawText ("AUDIO", slot.withTrimmedLeft (3.0f).withWidth (19.0f), juce::Justification::centred, false);
    g.setColour (juce::Colours::white.withAlpha (midi ? 0.0f : 0.42f));
    g.drawText ("MIDI", slot.withTrimmedLeft (20.0f).withWidth (19.0f), juce::Justification::centred, false);

    // Sliding 3D actuator.
    const float actW = 20.5f;
    const float actX = midi ? slot.getRight() - actW - 1.0f : slot.getX() + 1.0f;
    const juce::Rectangle<float> actuator (actX, slot.getY() + 1.0f, actW, slot.getHeight() - 2.0f);
    const auto top = midi ? juce::Colour (0xff58b7e8) : juce::Colour (0xffc9c3b6);
    const auto bottom = midi ? juce::Colour (0xff194a7a) : juce::Colour (0xff5e5a52);
    if (midi)
    {
        g.setColour (juce::Colour (0xff4fb5ec).withAlpha (0.35f));
        g.fillRoundedRectangle (actuator.expanded (2.0f), 7.0f);
    }
    g.setGradientFill (verticalGradient (top, bottom, actuator));
    g.fillRoundedRectangle (actuator, 6.5f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (actuator, 6.5f, 0.9f);
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.drawLine (actuator.getX() + 4.0f, actuator.getY() + 1.3f, actuator.getRight() - 4.0f, actuator.getY() + 1.3f, 1.0f);

    g.setFont (theme::font (7.3f, 2, 0.04f));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawText (midi ? "MIDI" : "AUDIO", actuator.translated (0.0f, 0.9f), juce::Justification::centred, false);
    g.setColour (juce::Colours::white);
    g.drawText (midi ? "MIDI" : "AUDIO", actuator, juce::Justification::centred, false);

    // White MODE caption with the current state.
    const juce::Rectangle<float> line (1.0f, 26.0f, b.getWidth() - 2.0f, 13.0f);
    drawLabelAndValue (g, line, "MODE", midi ? "MIDI" : "AUDIO",
                       midi ? juce::Colour (0xff70c8f4) : amber.brighter (0.25f), true);
}

void ModeSwitch3D::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onPopupMenu != nullptr)
            onPopupMenu();
        return;
    }
    pressed = true;
    repaint();
}

void ModeSwitch3D::mouseUp (const juce::MouseEvent& e)
{
    const bool wasPressed = pressed;
    pressed = false;
    repaint();

    if (wasPressed && ! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition()))
    {
        midi = ! midi;
        repaint();
        if (onClick != nullptr)
            onClick();
    }
}

//==============================================================================
Fader3D::Fader3D (juce::String labelText) : label (std::move (labelText))
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    updateTooltip();
}

void Fader3D::setLabel (juce::String newLabel)
{
    label = std::move (newLabel);
    updateTooltip();
    repaint();
}

void Fader3D::setAccentColour (juce::Colour colour)
{
    accent = colour;
    updateTooltip();
    repaint();
}

void Fader3D::updateTooltip()
{
    setTooltip (label + ": " + gainToDbText (gain) + "  -  drag to set level, double-click for 0 dB, right-click for options.");
}

void Fader3D::setGain (double linearGain)
{
    linearGain = juce::jlimit (0.0, 3.5, linearGain);
    if (std::abs (gain - linearGain) < 1.0e-7)
        return;
    gain = linearGain;
    updateTooltip();
    repaint();
}

float Fader3D::positionForGain (double linearGain) const noexcept
{
    return gainToFaderPosition (static_cast<float> (juce::jlimit (0.0, 3.5, linearGain)));
}

void Fader3D::setGainFromPosition (float position, juce::NotificationType notification)
{
    const double newGain = static_cast<double> (faderPositionToGain (juce::jlimit (0.0f, 1.0f, position)));
    if (std::abs (newGain - gain) < 1.0e-7)
        return;
    gain = newGain;
    updateTooltip();
    repaint();
    if (notification != juce::dontSendNotification && onGainChange != nullptr)
        onGainChange (gain);
}

void Fader3D::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float cx = b.getCentreX();
    constexpr float capH = 22.0f;
    constexpr float grooveTop = 4.0f;
    constexpr float grooveBottom = 122.0f;
    const float travelTop = grooveTop + capH * 0.5f + 1.0f;
    const float travelBottom = grooveBottom - capH * 0.5f - 1.0f;
    const float pos = positionForGain (gain);
    const float capY = travelTop + (1.0f - pos) * (travelBottom - travelTop);

    // Clean brushed-aluminium plate so the shaded skin scale does not double the new one.
    {
        const juce::Rectangle<float> plate (0.5f, 3.0f, b.getWidth() - 1.0f, 120.0f);
        juce::ColourGradient grad (juce::Colour (0xffc2c0ba), 0.0f, plate.getY(),
                                   juce::Colour (0xffaaa8a2), 0.0f, plate.getBottom(), false);
        grad.addColour (0.5, juce::Colour (0xffb7b5af));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (plate, 4.5f);
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        g.drawRoundedRectangle (plate, 4.5f, 0.9f);
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.drawLine (plate.getX() + 3.0f, plate.getY() + 1.2f, plate.getRight() - 3.0f, plate.getY() + 1.2f, 0.8f);
    }

    // Scale ticks and numerals.
    struct Mark { float db; const char* text; };
    static constexpr Mark marks[] { { 10.0f, "+10" }, { 6.0f, "+6" }, { 0.0f, "0" }, { -6.0f, "-6" },
                                    { -12.0f, "-12" }, { -24.0f, "-24" }, { -40.0f, "-40" }, { -60.0f, "-60" } };
    for (const auto& m : marks)
    {
        const float p = positionForDbLandmark (m.db);
        const float y = travelTop + (1.0f - p) * (travelBottom - travelTop);
        drawSilkText (g, m.text, { 0.0f, y - 5.0f, cx - 21.0f, 10.0f }, 7.2f,
                      juce::Colours::white.withAlpha (0.88f), juce::Justification::centredRight, 0.02f, false);
        g.setColour (juce::Colours::black.withAlpha (0.40f));
        g.drawLine (cx + 15.5f, y + 0.8f, cx + 25.0f, y + 0.8f, 1.6f);
        g.setColour (juce::Colours::white.withAlpha (0.82f));
        g.drawLine (cx + 15.5f, y, cx + 25.0f, y, 1.4f);
    }

    // Recessed fader slot.
    const juce::Rectangle<float> groove (cx - 4.4f, grooveTop, 8.8f, grooveBottom - grooveTop);
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.fillRoundedRectangle (groove.expanded (1.2f, 1.4f).translated (0.4f, 1.2f), 5.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8d8a82), groove.getX(), 0.0f,
                                             juce::Colour (0xffc5c1b7), groove.getCentreX(), 0.0f, false));
    g.fillRoundedRectangle (groove.expanded (4.6f, 2.0f), 5.5f);
    g.setGradientFill (verticalGradient (juce::Colour (0xff0a0908), juce::Colour (0xff24221f), groove));
    g.fillRoundedRectangle (groove, 4.2f);
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawRoundedRectangle (groove, 4.2f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawLine (groove.getX() + 1.5f, groove.getY() + 5.0f, groove.getX() + 1.5f, groove.getBottom() - 5.0f, 0.8f);

    // Fader cap shadow.
    const juce::Rectangle<float> cap (cx - 17.0f, capY - capH * 0.5f, 34.0f, capH);
    g.setColour (juce::Colours::black.withAlpha (0.42f));
    g.fillRoundedRectangle (cap.translated (1.2f, 3.0f).expanded (1.5f, 0.5f), 4.5f);
    g.setColour (juce::Colours::black.withAlpha (hovered || dragging ? 0.55f : 0.35f));
    g.fillRoundedRectangle (cap.translated (0.0f, 1.6f).expanded (0.7f), 4.2f);

    // Machined cap body.
    {
        juce::ColourGradient body (juce::Colour (0xff8d8981), 0.0f, cap.getY(),
                                   juce::Colour (0xff373530), 0.0f, cap.getBottom(), false);
        body.addColour (0.38, juce::Colour (0xff65625c));
        body.addColour(0.55, juce::Colour (0xff242320));
        g.setGradientFill (body);
        g.fillRoundedRectangle (cap, 3.6f);
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.drawRoundedRectangle (cap, 3.6f, 1.1f);
        g.setColour (juce::Colours::white.withAlpha (0.34f));
        g.drawLine (cap.getX() + 3.0f, cap.getY() + 1.3f, cap.getRight() - 3.0f, cap.getY() + 1.3f, 1.1f);

        // Grip ridges across the lower half of the cap.
        for (int i = 0; i < 4; ++i)
        {
            const float y = cap.getY() + 8.0f + static_cast<float> (i) * 3.2f;
            g.setColour (juce::Colours::black.withAlpha (0.42f));
            g.drawLine (cap.getX() + 3.5f, y + 0.7f, cap.getRight() - 3.5f, y + 0.7f, 1.2f);
            g.setColour (juce::Colours::white.withAlpha (0.13f));
            g.drawLine (cap.getX() + 3.5f, y, cap.getRight() - 3.5f, y, 1.0f);
        }

        // Centre index line, tinted by the track colour.
        const float iy = cap.getCentreY() - 2.5f;
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.fillRoundedRectangle (cap.getX() + 2.5f, iy - 1.2f, cap.getWidth() - 5.0f, 3.6f, 1.8f);
        g.setColour (accent.brighter (0.25f));
        g.fillRoundedRectangle (cap.getX() + 2.5f, iy - 1.2f, cap.getWidth() - 5.0f, 2.4f, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.fillRoundedRectangle (cap.getCentreX() - 3.5f, iy - 1.1f, 7.0f, 1.2f, 0.6f);
    }

    // White caption and level read-out under the fader.
    const juce::Rectangle<float> line (0.0f, 126.0f, b.getWidth(), 13.0f);
    drawLabelAndValue (g, line, label, gainToDbText (gain, false) + " dB", accent.brighter (0.25f), true);
}

void Fader3D::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onPopupMenu != nullptr)
            onPopupMenu();
        return;
    }

    dragging = true;
    constexpr float capH = 22.0f;
    const float travelTop = 4.0f + capH * 0.5f + 1.0f;
    const float travelBottom = 122.0f - capH * 0.5f - 1.0f;
    const float pos = juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - travelTop) / (travelBottom - travelTop));
    setGainFromPosition (pos, juce::sendNotificationSync);
}

void Fader3D::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging)
        return;
    constexpr float capH = 22.0f;
    const float travelTop = 4.0f + capH * 0.5f + 1.0f;
    const float travelBottom = 122.0f - capH * 0.5f - 1.0f;
    const float pos = juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - travelTop) / (travelBottom - travelTop));
    setGainFromPosition (pos, juce::sendNotificationSync);
}

void Fader3D::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    repaint();
}

void Fader3D::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;
    setGainFromPosition (gainToFaderPosition (1.0f), juce::sendNotificationSync);
}

void Fader3D::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const float delta = std::abs (wheel.deltaY) > 0.0001f ? wheel.deltaY : wheel.deltaX;
    if (std::abs (delta) < 0.0001f)
        return;
    const float step = e.mods.isShiftDown() ? 0.008f : 0.022f;
    const float pos = positionForGain (gain) + (delta > 0.0f ? step : -step);
    setGainFromPosition (juce::jlimit (0.0f, 1.0f, pos), juce::sendNotificationSync);
}

//==============================================================================
VuMeter3D::VuMeter3D (int trackIndex, juce::Colour needleColour)
    : accent (needleColour), caption ("TRACK " + juce::String (trackIndex + 1))
{
    setInterceptsMouseClicks (false, false);
}

void VuMeter3D::setLevel (float linearPeak, bool immediate)
{
    const float target = juce::jlimit (0.0f, 4.0f, linearPeak);
    if (immediate)
        displayedLevel = target;
    else if (target > displayedLevel)
        displayedLevel = displayedLevel + (target - displayedLevel) * 0.68f;
    else
        displayedLevel = displayedLevel * 0.84f + target * 0.16f;

    repaint();
}

void VuMeter3D::setCaption (juce::String newCaption)
{
    caption = std::move (newCaption);
    repaint();
}

void VuMeter3D::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    // Drop shadow.
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (b.translated (0.0f, 2.5f), 5.5f);

    // Dark instrument bezel.
    const auto bezel = b.reduced (0.6f);
    juce::ColourGradient bez (juce::Colour (0xff4b4943), bezel.getX(), bezel.getY(),
                              juce::Colour (0xff121110), bezel.getRight(), bezel.getBottom(), false);
    bez.addColour (0.45, juce::Colour (0xff2a2825));
    g.setGradientFill (bez);
    g.fillRoundedRectangle (bezel, 5.2f);
    g.setColour (juce::Colours::black.withAlpha (0.88f));
    g.drawRoundedRectangle (bezel, 5.2f, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.20f));
    g.drawLine (bezel.getX() + 6.0f, bezel.getY() + 1.2f, bezel.getRight() - 6.0f, bezel.getY() + 1.2f, 1.0f);

    // Warm illuminated meter face.
    juce::Rectangle<float> face = bezel.reduced (9.0f, 9.0f);
    face.removeFromBottom (1.0f);
    juce::Path facePath;
    facePath.addRoundedRectangle (face, 2.4f);

    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (face.expanded (2.2f), 3.6f);

    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (facePath);
        juce::ColourGradient cream (juce::Colour (0xfffff1c7), face.getCentreX(), face.getY() + 8.0f,
                                    juce::Colour (0xffc5a165), face.getCentreX(), face.getBottom() + 10.0f, true);
        cream.addColour (0.42, juce::Colour (0xffefd9a4));
        cream.addColour (0.78, juce::Colour (0xffd7b87f));
        g.setGradientFill (cream);
        g.fillRect (face);

        // Warm bulb bloom near the top edge.
        juce::ColourGradient bloom (juce::Colour (0x66fff7d6), face.getCentreX(), face.getY() - 2.0f,
                                    juce::Colour (0x00fff7d6), face.getCentreX(), face.getBottom(), true);
        g.setGradientFill (bloom);
        g.fillRect (face);

        // Edge vignette.
        juce::ColourGradient edge (juce::Colour (0x00000000), face.getCentreX(), face.getCentreY(),
                                   juce::Colour (0x553d2a10), face.getX(), face.getY(), true);
        g.setGradientFill (edge);
        g.fillRect (face);

        const float cx = face.getCentreX();
        const float pivotY = face.getBottom() + 4.5f;
        const float arcR = 42.0f;

        auto normForDb = [] (float db) { return juce::jlimit (0.0f, 1.0f, (db + 20.0f) / 23.0f); };

        // Scale arc: black from -20..-1, red from -1..+3.
        auto strokeArc = [&] (float fromDeg, float toDeg, juce::Colour colour, float thickness)
        {
            juce::Path p;
            const int steps = 26;
            for (int i = 0; i <= steps; ++i)
            {
                const float deg = fromDeg + (toDeg - fromDeg) * static_cast<float> (i) / static_cast<float> (steps);
                const auto pt = polar (cx, pivotY, arcR, deg);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.setColour (colour);
            g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };

        const float redStartNorm = normForDb (-1.0f);
        strokeArc (-50.0f, 50.0f, juce::Colour (0xcc17120d), 1.7f);
        strokeArc (-50.0f + 100.0f * redStartNorm, 50.0f, juce::Colour (0xffbf3a26), 2.3f);

        struct Tick { float db; bool label; const char* text; };
        static constexpr Tick ticks[] { { -20.0f, true, "-20" }, { -10.0f, true, "-10" }, { -7.0f, false, "" },
                                        { -5.0f, true, "-5" }, { -3.0f, false, "" }, { -1.0f, true, "-1" },
                                        { 0.0f, true, "0" }, { 1.0f, false, "" }, { 2.0f, false, "" },
                                        { 3.0f, true, "+3" } };
        for (const auto& t : ticks)
        {
            const float deg = -50.0f + 100.0f * normForDb (t.db);
            const bool hot = t.db >= -1.0f;
            const auto a = polar (cx, pivotY, arcR - 3.0f, deg);
            const auto bb = polar (cx, pivotY, arcR + 1.4f, deg);
            g.setColour (hot ? juce::Colour (0xffa72d1f) : juce::Colour (0xdd1b1611));
            g.drawLine (a.x, a.y, bb.x, bb.y, t.label ? 1.35f : 1.0f);

            if (t.label)
            {
                const auto lp = polar (cx, pivotY, arcR + 7.2f, deg);
                g.setFont (theme::font (6.4f, 2, 0.0f));
                g.setColour (hot ? juce::Colour (0xffa72d1f) : juce::Colour (0xe619140f));
                g.drawText (t.text, juce::Rectangle<float> (lp.x - 9.0f, lp.y - 4.5f, 18.0f, 9.0f),
                            juce::Justification::centred, false);
            }
        }

        // VU legend.
        g.setFont (theme::font (10.5f, 2, 0.10f));
        g.setColour (juce::Colour (0xcc1b1611));
        g.drawText ("VU", juce::Rectangle<float> (cx - 13.0f, face.getY() + 31.0f, 26.0f, 13.0f),
                    juce::Justification::centred, false);
        g.setFont (theme::font (5.6f, 2, 0.16f));
        g.setColour (juce::Colour (0x991b1611));
        g.drawText ("LE MAGNETO", juce::Rectangle<float> (face.getX() + 4.0f, face.getBottom() - 8.5f, 40.0f, 7.0f),
                    juce::Justification::centredLeft, false);

        // Needle: dB -> angle, clipped to the face.
        const float db = juce::Decibels::gainToDecibels (juce::jmax (1.0e-5f, displayedLevel), -60.0f);
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 20.0f) / 23.0f);
        const float needleDeg = -50.0f + 100.0f * norm;
        const auto tip = polar (cx, pivotY, arcR - 0.5f, needleDeg);

        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.drawLine (cx + 1.0f, pivotY, tip.x + 1.0f, tip.y + 1.0f, 2.2f);
        g.setColour (accent.withAlpha (0.95f));
        g.drawLine (cx, pivotY, tip.x, tip.y, 1.8f);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawLine (cx - 0.3f, pivotY, tip.x - 0.3f, tip.y - 0.3f, 0.55f);

        // Glass: top sheen and a diagonal reflection band.
        juce::ColourGradient glass (juce::Colours::white.withAlpha (0.24f), face.getX(), face.getY(),
                                    juce::Colours::white.withAlpha (0.0f), face.getX(), face.getCentreY() + 6.0f, false);
        g.setGradientFill (glass);
        g.fillRect (face);
        juce::Path shine;
        shine.startNewSubPath (face.getX() + face.getWidth() * 0.20f, face.getY());
        shine.lineTo (face.getX() + face.getWidth() * 0.42f, face.getY());
        shine.lineTo (face.getX() + face.getWidth() * 0.25f, face.getBottom());
        shine.lineTo (face.getX() + face.getWidth() * 0.03f, face.getBottom());
        shine.closeSubPath();
        g.setColour (juce::Colours::white.withAlpha (0.075f));
        g.fillPath (shine);

        g.setColour (juce::Colour (0x66000000));
        g.drawRoundedRectangle (face, 2.4f, 1.0f);
    }

    // Needle pivot hub sitting on the lower bezel.
    const float px = face.getCentreX();
    const float py = face.getBottom() + 4.3f;
    g.setColour (juce::Colour (0xff1a1510));
    g.fillEllipse (px - 4.0f, py - 3.2f, 8.0f, 7.0f);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.fillEllipse (px - 2.2f, py - 2.4f, 2.6f, 1.8f);
}

//==============================================================================
TransportKey3D::TransportKey3D (Kind keyKind, juce::String labelText)
    : kind (keyKind), label (std::move (labelText))
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip (label + "  -  right-click for master options.");
}

void TransportKey3D::setActive (bool shouldBeActive)
{
    if (active != shouldBeActive)
    {
        active = shouldBeActive;
        repaint();
    }
}

void TransportKey3D::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const juce::Rectangle<float> well (1.5f, 4.0f, b.getWidth() - 3.0f, 67.0f);

    juce::Colour indicator = cream;
    switch (kind)
    {
        case Kind::record:      indicator = recordRed; break;
        case Kind::play:        indicator = juce::Colour (0xff72e08a); break;
        case Kind::stop:        indicator = juce::Colour (0xffffb64a); break;
        case Kind::rewind:
        case Kind::fastForward:
        case Kind::pause:       indicator = juce::Colour (0xffffc46b); break;
    }

    // Recessed key well and shadow.
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillRoundedRectangle (well.translated (0.0f, 2.0f).expanded (1.0f), 4.5f);
    g.setGradientFill (verticalGradient (juce::Colour (0xff3f3d38), juce::Colour (0xff121110), well));
    g.fillRoundedRectangle (well, 4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.84f));
    g.drawRoundedRectangle (well, 4.0f, 1.1f);
    g.setColour (juce::Colours::white.withAlpha (0.17f));
    g.drawLine (well.getX() + 5.0f, well.getY() + 1.2f, well.getRight() - 5.0f, well.getY() + 1.2f, 0.9f);

    if (active)
    {
        g.setColour (indicator.withAlpha (0.32f));
        g.fillRoundedRectangle (well.expanded (4.0f, 3.0f), 8.0f);
    }

    const float offset = pressed ? 2.0f : 0.0f;
    const juce::Rectangle<float> cap (well.getX() + 2.0f, well.getY() + 2.0f + offset, well.getWidth() - 4.0f, 59.0f);
    juce::Path capPath;
    capPath.addRoundedRectangle (cap, 3.4f);

    // Side walls give the key its chunky piano-key depth.
    g.setColour (juce::Colours::black.withAlpha (0.92f));
    g.fillRoundedRectangle (cap.translated (0.0f, 3.5f).expanded (1.4f, 0.6f), 4.2f);

    // Key cap.
    juce::ColourGradient capGrad (active ? juce::Colour (0xff5a5853) : juce::Colour (0xff4b4a46), 0.0f, cap.getY(),
                                  juce::Colour (0xff151413), 0.0f, cap.getBottom(), false);
    capGrad.addColour (0.46, active ? juce::Colour (0xff2e2d2a) : juce::Colour (0xff252421));
    capGrad.addColour (0.80, juce::Colour (0xff0c0c0b));
    g.setGradientFill (capGrad);
    g.fillPath (capPath);

    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (capPath);

        // Top face bevel.
        juce::ColourGradient topSheen (juce::Colours::white.withAlpha (0.24f), 0.0f, cap.getY(),
                                       juce::Colours::white.withAlpha (0.0f), 0.0f, cap.getY() + 23.0f, false);
        g.setGradientFill (topSheen);
        g.fillRect (cap.getX(), cap.getY(), cap.getWidth(), 23.0f);

        if (kind == Kind::record)
        {
            juce::ColourGradient band (active ? juce::Colour (0xffff7a5e) : juce::Colour (0xffe64a31), 0.0f, cap.getY() + 15.0f,
                                       juce::Colour (0xff9e2316), 0.0f, cap.getY() + 31.0f, false);
            g.setGradientFill (band);
            g.fillRect (cap.getX(), cap.getY(), cap.getWidth(), 16.0f);
            g.setColour (juce::Colours::white.withAlpha (0.26f));
            g.drawLine (cap.getX() + 2.0f, cap.getY() + 1.2f, cap.getRight() - 2.0f, cap.getY() + 1.2f, 1.0f);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.drawLine (cap.getX(), cap.getY() + 16.0f, cap.getRight(), cap.getY() + 16.0f, 1.2f);
        }
        else if (active)
        {
            juce::ColourGradient band (indicator.brighter (0.30f), 0.0f, cap.getY() + 8.0f, indicator.darker (0.30f), 0.0f, cap.getY() + 15.5f, false);
            g.setGradientFill (band);
            g.fillRect (cap.getX(), cap.getY(), cap.getWidth(), 7.5f);
        }
        else
        {
            g.setColour (juce::Colours::black.withAlpha (0.50f));
            g.fillRect (cap.getX(), cap.getY(), cap.getWidth(), 7.0f);
        }

        // Finger ridges on the lower front of the key.
        for (int i = 0; i < 7; ++i)
        {
            const float y = cap.getBottom() - 23.0f + static_cast<float> (i) * 3.0f;
            g.setColour (juce::Colours::black.withAlpha (0.34f));
            g.drawLine (cap.getX() + 3.0f, y + 0.7f, cap.getRight() - 3.0f, y + 0.7f, 1.1f);
            g.setColour (juce::Colours::white.withAlpha (0.09f));
            g.drawLine (cap.getX() + 3.0f, y, cap.getRight() - 3.0f, y, 0.8f);
        }

        // Right and left edge darkening.
        juce::ColourGradient edgeDark (juce::Colours::black.withAlpha (0.45f), cap.getX(), 0.0f,
                                       juce::Colours::black.withAlpha (0.0f), cap.getX() + 5.0f, 0.0f, false);
        g.setGradientFill (edgeDark);
        g.fillRect (cap.getX(), cap.getY(), 5.0f, cap.getHeight());
    }

    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawRoundedRectangle (cap, 3.4f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.20f));
    g.drawLine (cap.getX() + 4.0f, cap.getY() + 1.2f, cap.getRight() - 4.0f, cap.getY() + 1.2f, 0.9f);

    // White caption below the key.
    const auto labelColour = active ? indicator.brighter (0.28f) : juce::Colours::white;
    drawSilkText (g, label, { -2.0f, 75.0f, b.getWidth() + 4.0f, 13.0f }, 9.2f,
                  labelColour, juce::Justification::centred, 0.04f, true);
}

void TransportKey3D::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onPopupMenu != nullptr)
            onPopupMenu();
        return;
    }
    pressed = true;
    repaint();
}

void TransportKey3D::mouseUp (const juce::MouseEvent& e)
{
    const bool wasPressed = pressed;
    pressed = false;
    repaint();

    if (wasPressed && ! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition()))
        if (onClick != nullptr)
            onClick();
}

//==============================================================================
InsertPill::InsertPill()
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void InsertPill::setCount (int loadedCount, int slotCount)
{
    if (count != loadedCount || total != slotCount)
    {
        count = loadedCount;
        total = slotCount;
        setTooltip ("Inserts: " + juce::String (count) + " of " + juce::String (total)
                    + " loaded. Click to open the plug-in rack for this strip; right-click for track options.");
        repaint();
    }
}

void InsertPill::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillRoundedRectangle (b.translated (0.0f, 1.2f), 4.0f);

    const auto body = b.reduced (0.5f, 0.5f);
    g.setGradientFill (verticalGradient (hovered ? juce::Colour (0xff45413b) : juce::Colour (0xff35322d),
                                         juce::Colour (0xff161513), body));
    g.fillRoundedRectangle (body, 3.5f);
    g.setColour (pressed ? amber.withAlpha (0.8f) : juce::Colours::black.withAlpha (0.8f));
    g.drawRoundedRectangle (body, 3.5f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.15f));
    g.drawLine (body.getX() + 4.0f, body.getY() + 1.0f, body.getRight() - 4.0f, body.getY() + 1.0f, 0.8f);

    const auto ledColour = count > 0 ? juce::Colour (0xff69e08a) : juce::Colour (0xff8a8478);
    const juce::Rectangle<float> led (4.6f, b.getCentreY() - 2.0f, 4.0f, 4.0f);
    if (count > 0)
    {
        g.setColour (ledColour.withAlpha (0.35f));
        g.fillEllipse (led.expanded (1.5f));
    }
    g.setColour (ledColour);
    g.fillEllipse (led);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.fillEllipse (led.getX() + 0.9f, led.getY() + 0.7f, 1.4f, 1.2f);

    g.setFont (theme::font (8.6f, 2, 0.06f));
    g.setColour (juce::Colours::white);
    g.drawText ("INS " + juce::String (count) + "/" + juce::String (total),
                b.withTrimmedLeft (11.0f), juce::Justification::centredLeft, false);
}

void InsertPill::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onPopupMenu != nullptr)
            onPopupMenu();
        return;
    }
    pressed = true;
    repaint();
}

void InsertPill::mouseUp (const juce::MouseEvent& e)
{
    const bool wasPressed = pressed;
    pressed = false;
    repaint();
    if (wasPressed && ! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition()))
        if (onClick != nullptr)
            onClick();
}

//==============================================================================
void CounterDisplay3D::setBarAndBeat (int barNumber, int beatNumber)
{
    barNumber = juce::jmax (1, barNumber);
    beatNumber = juce::jlimit (1, 4, beatNumber);
    if (bar != barNumber || beat != beatNumber)
    {
        bar = barNumber;
        beat = beatNumber;
        repaint();
    }
}

void CounterDisplay3D::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    g.setColour (juce::Colours::black.withAlpha (0.42f));
    g.fillRoundedRectangle (b.reduced (1.0f, 2.0f).translated (0.0f, 2.0f), 3.5f);
    const auto bezel = b.reduced (0.8f, 2.0f);
    g.setGradientFill (verticalGradient (juce::Colour (0xff58554f), juce::Colour (0xff201f1c), bezel));
    g.fillRoundedRectangle (bezel, 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawRoundedRectangle (bezel, 3.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawLine (bezel.getX() + 4.0f, bezel.getY() + 1.0f, bezel.getRight() - 4.0f, bezel.getY() + 1.0f, 0.8f);

    const auto face = bezel.reduced (4.0f, 3.2f);
    g.setGradientFill (verticalGradient (juce::Colour (0xff050908), juce::Colour (0xff101817), face));
    g.fillRoundedRectangle (face, 2.2f);
    g.setColour (juce::Colours::black.withAlpha (0.9f));
    g.drawRoundedRectangle (face, 2.2f, 1.0f);

    const juce::String digits = previewText.isNotEmpty() ? previewText
                                                         : juce::String (juce::jlimit (0, 999, bar)).paddedLeft ('0', 3);
    g.setFont (theme::font (19.0f, 2, 0.10f));
    g.setColour (vfdMint.withAlpha (0.28f));
    g.drawText (digits, face.withTrimmedLeft (2.0f).withWidth (48.0f).translated (1.0f, 1.0f), juce::Justification::centred, false);
    g.setColour (vfdMint);
    g.drawText (digits, face.withTrimmedLeft (2.0f).withWidth (48.0f), juce::Justification::centred, false);

    // Four beat LEDs.
    for (int i = 0; i < 4; ++i)
    {
        const bool lit = (i + 1) == beat;
        const juce::Rectangle<float> dot (face.getX() + 52.0f + static_cast<float> (i) * 7.5f, face.getCentreY() - 2.6f, 5.2f, 5.2f);
        const auto col = i == 0 ? amber : vfdMint;
        if (lit)
        {
            g.setColour (col.withAlpha (0.34f));
            g.fillEllipse (dot.expanded (2.4f));
        }
        g.setColour (lit ? col : col.withAlpha (0.20f));
        g.fillEllipse (dot);
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.drawEllipse (dot, 0.7f);
        if (lit)
        {
            g.setColour (juce::Colours::white.withAlpha (0.7f));
            g.fillEllipse (dot.getX() + 1.0f, dot.getY() + 0.8f, 1.6f, 1.4f);
        }
    }
}

//==============================================================================
void MasterLedLadder::setLevels (float peakL, float peakR, bool immediate)
{
    auto smooth = [] (float current, float target, bool instant)
    {
        if (instant)
            return target;
        return target > current ? current + (target - current) * 0.7f : current * 0.84f + target * 0.16f;
    };
    displayedL = smooth (displayedL, juce::jlimit (0.0f, 4.0f, peakL), immediate);
    displayedR = smooth (displayedR, juce::jlimit (0.0f, 4.0f, peakR), immediate);
    repaint();
}

void MasterLedLadder::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const juce::Rectangle<float> body (0.0f, 2.0f, b.getWidth(), 21.0f);
    g.setColour (juce::Colours::black.withAlpha (0.32f));
    g.fillRoundedRectangle (body.translated (0.0f, 1.5f), 3.0f);
    g.setGradientFill (verticalGradient (juce::Colour (0xff393631), juce::Colour (0xff121110), body));
    g.fillRoundedRectangle (body, 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.82f));
    g.drawRoundedRectangle (body, 3.0f, 1.0f);

    const float norms[2] { theme::peakToMeterNorm (displayedL), theme::peakToMeterNorm (displayedR) };
    const int cells = 8;
    for (int row = 0; row < 2; ++row)
    {
        const float y = 5.0f + static_cast<float> (row) * 8.0f;
        g.setFont (theme::font (6.0f, 2, 0.0f));
        g.setColour (juce::Colours::white.withAlpha (0.82f));
        g.drawText (row == 0 ? "L" : "R", juce::Rectangle<float> (1.5f, y - 1.5f, 6.0f, 7.5f), juce::Justification::centred, false);

        for (int i = 0; i < cells; ++i)
        {
            const float x = 10.0f + static_cast<float> (i) * 6.2f;
            const juce::Rectangle<float> cell (x, y, 4.6f, 5.0f);
            const float threshold = (static_cast<float> (i) + 0.5f) / static_cast<float> (cells);
            const bool lit = norms[row] >= threshold;
            const auto col = i < 5 ? meterGreen : (i < 7 ? meterAmber : meterRed);
            if (lit)
            {
                g.setColour (col.withAlpha (0.28f));
                g.fillRoundedRectangle (cell.expanded (1.2f), 2.0f);
            }
            g.setColour (lit ? col : col.withAlpha (0.16f));
            g.fillRoundedRectangle (cell, 1.0f);
        }
    }

    drawSilkText (g, "MASTER", { 0.0f, 26.0f, b.getWidth(), 13.0f }, 9.2f,
                  juce::Colours::white, juce::Justification::centred, 0.08f, true);
}

//==============================================================================
TapeDisplay::TapeDisplay (AudioEngine& engineToUse) : engine (engineToUse)
{
    setTooltip ("Tape display: click or drag to park the playhead. Right-click for master options.");
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    updateTooltip();
}

void TapeDisplay::updateTooltip()
{
    setTooltip ("Tape display (" + juce::String (visibleSeconds, 0) + " s window): click or drag to park the playhead. Right-click for master options.");
}

void TapeDisplay::refresh()
{
    const double maxLen = engine.getMaxClipLengthSeconds();
    const double pos = engine.getTransportSeconds();
    const auto mode = engine.getTransportMode();
    const double longest = juce::jmax (maxLen, pos + (mode == TransportMode::recording ? 1.5 : 0.25));
    const double wanted = juce::jmax (8.0, std::ceil ((longest + 0.01) / 4.0) * 4.0);
    const bool changed = std::abs (wanted - visibleSeconds) > 1.0e-9 || std::abs (pos - positionSeconds) > 1.0e-9;
    visibleSeconds = wanted;
    positionSeconds = pos;

    if (changed)
    {
        updateTooltip();
        repaint();
    }
}

void TapeDisplay::ensureWaveCache (int track, const std::shared_ptr<const AudioClip>& clip)
{
    auto& cache = waveCache[static_cast<std::size_t> (track)];
    if (cache.clip == clip.get())
        return;

    cache.clip = clip.get();
    cache.low.clear();
    cache.high.clear();
    if (clip == nullptr || clip->audio.getNumSamples() <= 1 || clip->audio.getNumChannels() <= 0)
        return;

    constexpr int buckets = 180;
    cache.low.assign (buckets, 0.0f);
    cache.high.assign (buckets, 0.0f);
    const int numSamples = clip->audio.getNumSamples();
    const int chans = clip->audio.getNumChannels();

    for (int i = 0; i < buckets; ++i)
    {
        const int start = static_cast<int> (static_cast<juce::int64> (i) * numSamples / buckets);
        const int end = juce::jmax (start + 1, static_cast<int> (static_cast<juce::int64> (i + 1) * numSamples / buckets));
        const int stride = juce::jmax (1, (end - start) / 48);
        float lo = 0.0f, hi = 0.0f;
        for (int s = start; s < end && s < numSamples; s += stride)
        {
            float v = 0.0f;
            for (int c = 0; c < chans; ++c)
                v += clip->audio.getReadPointer (c)[s];
            v /= static_cast<float> (chans);
            lo = juce::jmin (lo, v);
            hi = juce::jmax (hi, v);
        }
        cache.low[static_cast<std::size_t> (i)] = lo;
        cache.high[static_cast<std::size_t> (i)] = hi;
    }
}

void TapeDisplay::drawLane (juce::Graphics& g, int track, juce::Rectangle<float> lane, double visible,
                            double maxClipLength, TransportMode mode, double position)
{
    const auto accentColour = theme::trackColour (track);
    const bool isMidiTrack = engine.getTrackMode (track) == TrackMode::midi;
    const bool muted = engine.isTrackMuted (track);
    const bool armed = engine.isTrackArmed (track);
    const auto routing = engine.getTrackInputRouting (track);
    const auto bpmValue = juce::jmax (1.0, engine.getBpm());

    drawLed (g, { lane.getX() + 1.0f, lane.getY() + lane.getHeight() * 0.5f - 2.0f, 4.0f, 4.0f }, accentColour, true, 0.7f);

    // Track number plate.
    const juce::Rectangle<float> plate (lane.getX(), lane.getY(), 23.0f, lane.getHeight());
    juce::ColourGradient pg (accentColour.darker (0.18f), plate.getX(), plate.getY(),
                             accentColour.darker (0.62f), plate.getX(), plate.getBottom(), false);
    g.setGradientFill (pg);
    g.fillRoundedRectangle (plate, 2.8f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (plate, 2.8f, 0.9f);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawLine (plate.getX() + 3.0f, plate.getY() + 1.2f, plate.getRight() - 3.0f, plate.getY() + 1.2f, 0.8f);

    g.setFont (theme::font (15.0f, 2, 0.0f));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawText (juce::String (track + 1), plate.withTrimmedTop (1.0f).withHeight (21.0f), juce::Justification::centred, false);
    g.setColour (juce::Colours::white);
    g.drawText (juce::String (track + 1), plate.withHeight (21.0f), juce::Justification::centred, false);

    const juce::String tag = isMidiTrack ? "MIDI" : (routing == InputRouting::bounce ? "BNC" : "AUD");
    g.setFont (theme::font (6.2f, 2, 0.07f));
    g.setColour (juce::Colours::white.withAlpha (0.86f));
    g.drawText (tag, plate.withTrimmedTop (21.0f).withHeight (10.5f), juce::Justification::centred, false);

    // Lane body.
    const juce::Rectangle<float> body (lane.getX() + 27.0f, lane.getY(), lane.getWidth() - 27.0f, lane.getHeight());
    g.setColour (juce::Colour (0xff0b1513).interpolatedWith (accentColour, 0.08f));
    g.fillRoundedRectangle (body, 2.8f);
    g.setColour (armed ? recordRed.withAlpha (0.80f) : accentColour.withAlpha (0.28f));
    g.drawRoundedRectangle (body, 2.8f, armed ? 1.3f : 0.9f);

    // Grid bars.
    const double barSeconds = 4.0 * 60.0 / bpmValue;
    const double barPx = body.getWidth() * barSeconds / juce::jmax (0.01, visible);
    int barStep = 1;
    while (barPx * static_cast<double> (barStep) < 10.0)
        barStep *= 2;
    const int barCount = static_cast<int> (std::floor (visible / barSeconds)) + 1;
    for (int barIndex = 0; barIndex <= barCount; barIndex += barStep)
    {
        const float x = body.getX() + static_cast<float> (static_cast<double> (barIndex) * barPx);
        if (x > body.getRight() + 0.5f)
            break;
        g.setColour (juce::Colours::white.withAlpha (barIndex % 4 == 0 ? 0.17f : 0.075f));
        g.drawVerticalLine (static_cast<int> (std::round (x)), body.getY() + 2.0f, body.getBottom() - 2.0f);
    }

    bool hasClip = false;

    if (! isMidiTrack)
    {
        const auto clip = engine.getAudioClip (track);
        if (clip != nullptr && clip->audio.getNumSamples() > 1)
        {
            hasClip = true;
            ensureWaveCache (track, clip);
            const auto& cache = waveCache[static_cast<std::size_t> (track)];
            const double clipFrac = juce::jlimit (0.0, 1.0, clip->lengthSeconds() / juce::jmax (0.001, visible));
            const float spanW = static_cast<float> (clipFrac) * body.getWidth();
            const float wy = body.getCentreY() + 1.0f;
            const float amp = body.getHeight() * 0.5f - 5.0f;
            const int n = static_cast<int> (cache.high.size());

            if (n > 1 && spanW > 1.0f)
            {
                juce::Path topPath, bottomPath;
                for (int i = 0; i < n; ++i)
                {
                    const float x = body.getX() + 1.5f + static_cast<float> (i) / static_cast<float> (n - 1) * (spanW - 3.0f);
                    const float hi = juce::jlimit (0.0f, 1.0f, cache.high[static_cast<std::size_t> (i)] * 1.7f);
                    const float lo = juce::jlimit (-1.0f, 0.0f, cache.low[static_cast<std::size_t> (i)] * 1.7f);
                    if (i == 0) { topPath.startNewSubPath (x, wy - hi * amp); bottomPath.startNewSubPath (x, wy - lo * amp); }
                    else { topPath.lineTo (x, wy - hi * amp); bottomPath.lineTo (x, wy - lo * amp); }
                }
                for (int i = n - 1; i >= 0; --i)
                {
                    const float x = body.getX() + 1.5f + static_cast<float> (i) / static_cast<float> (n - 1) * (spanW - 3.0f);
                    const float lo = juce::jlimit (-1.0f, 0.0f, cache.low[static_cast<std::size_t> (i)] * 1.7f);
                    topPath.lineTo (x, wy - lo * amp);
                }
                topPath.closeSubPath();

                g.setColour (accentColour.withAlpha (muted ? 0.20f : 0.58f));
                g.fillPath (topPath);
                g.setColour (accentColour.brighter (0.25f).withAlpha (muted ? 0.35f : 0.85f));
                g.strokePath (topPath, juce::PathStrokeType (0.7f));

                // Clip end marker.
                g.setColour (juce::Colours::white.withAlpha (0.26f));
                g.drawVerticalLine (static_cast<int> (std::round (body.getX() + 1.5f + spanW - 1.5f)), body.getY() + 3.0f, body.getBottom() - 3.0f);
            }
        }
    }
    else
    {
        const auto clip = engine.getMidiClip (track);
        if (clip != nullptr && ! clip->events.empty())
        {
            hasClip = true;
            const double sr = clip->sampleRate > 0.0 ? clip->sampleRate : 48000.0;
            const double lengthSeconds = clip->lengthSeconds > 0.0 ? clip->lengthSeconds : 0.0;
            std::array<int, 16 * 128> activeStart;
            activeStart.fill (-1);

            auto drawNote = [&] (int startSample, int endSample, int note)
            {
                const double s0 = static_cast<double> (startSample) / sr;
                const double s1 = static_cast<double> (endSample) / sr;
                const float x0 = body.getX() + 2.0f + static_cast<float> (s0 / juce::jmax (0.001, visible)) * (body.getWidth() - 4.0f);
                const float x1 = body.getX() + 2.0f + static_cast<float> (s1 / juce::jmax (0.001, visible)) * (body.getWidth() - 4.0f);
                const float pitchNorm = juce::jlimit (0.0f, 1.0f, static_cast<float> (note - 36) / 48.0f);
                const float y = body.getBottom() - 5.0f - pitchNorm * (body.getHeight() - 10.0f);
                const juce::Rectangle<float> noteRect (x0, y - 1.8f, juce::jmax (2.4f, x1 - x0), 3.6f);
                g.setColour (accentColour.withAlpha (muted ? 0.30f : 0.90f));
                g.fillRoundedRectangle (noteRect, 1.2f);
                g.setColour (juce::Colours::white.withAlpha (muted ? 0.12f : 0.30f));
                g.drawLine (noteRect.getX() + 1.0f, noteRect.getY() + 0.8f, juce::jmax (noteRect.getX() + 1.0f, noteRect.getRight() - 1.0f), noteRect.getY() + 0.8f, 0.6f);
            };

            for (const auto& ev : clip->events)
            {
                const int status = ev.status & 0xF0;
                const int key = (static_cast<int> (ev.status & 0x0F) * 128) + static_cast<int> (ev.data1 & 0x7F);
                if (status == 0x90 && ev.data2 > 0)
                {
                    if (activeStart[static_cast<std::size_t> (key)] < 0)
                        activeStart[static_cast<std::size_t> (key)] = ev.timeSamples;
                }
                else if (status == 0x80 || (status == 0x90 && ev.data2 == 0))
                {
                    if (activeStart[static_cast<std::size_t> (key)] >= 0)
                    {
                        drawNote (activeStart[static_cast<std::size_t> (key)], ev.timeSamples, static_cast<int> (ev.data1 & 0x7F));
                        activeStart[static_cast<std::size_t> (key)] = -1;
                    }
                }
            }

            const int clipEnd = static_cast<int> (lengthSeconds * sr);
            for (int key = 0; key < 16 * 128; ++key)
                if (activeStart[static_cast<std::size_t> (key)] >= 0)
                    drawNote (activeStart[static_cast<std::size_t> (key)], juce::jmax (clipEnd, activeStart[static_cast<std::size_t> (key)] + 1),
                              key % 128);
        }
    }

    if (! hasClip)
    {
        g.setFont (theme::font (7.4f, 2, 0.18f));
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.drawText ("- EMPTY -", body, juce::Justification::centred, false);
    }

    if (armed)
    {
        const juce::Rectangle<float> recDot (body.getRight() - 8.0f, body.getY() + 4.0f, 4.2f, 4.2f);
        const bool hot = mode == TransportMode::recording || mode == TransportMode::countIn;
        if (hot)
        {
            g.setColour (recordRed.withAlpha (0.40f));
            g.fillEllipse (recDot.expanded (2.4f));
        }
        g.setColour (hot ? recordRed.brighter (0.35f) : recordRed.withAlpha (0.85f));
        g.fillEllipse (recDot);
    }

    if (muted)
    {
        g.setColour (juce::Colours::black.withAlpha (0.42f));
        g.fillRoundedRectangle (body, 2.8f);
        g.setFont (theme::font (7.4f, 2, 0.18f));
        g.setColour (juce::Colours::white.withAlpha (0.74f));
        g.drawText ("MUTED", body, juce::Justification::centred, false);
    }

    juce::ignoreUnused (maxClipLength, position);
}

void TapeDisplay::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    // Cassette-bay bezel.
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (b.translated (0.0f, 2.0f), 7.0f);
    juce::ColourGradient bez (juce::Colour (0xff3d3b37), b.getX(), b.getY(),
                              juce::Colour (0xff0b0a09), b.getRight(), b.getBottom(), false);
    bez.addColour (0.5, juce::Colour (0xff1d1c1a));
    g.setGradientFill (bez);
    g.fillRoundedRectangle (b, 7.0f);
    g.setColour (juce::Colours::black.withAlpha (0.9f));
    g.drawRoundedRectangle (b, 7.0f, 1.4f);
    g.setColour (juce::Colours::white.withAlpha (0.20f));
    g.drawLine (b.getX() + 8.0f, b.getY() + 1.3f, b.getRight() - 8.0f, b.getY() + 1.3f, 1.0f);

    const auto screen = b.reduced (7.0f, 7.0f);
    juce::Path screenPath;
    screenPath.addRoundedRectangle (screen, 4.0f);

    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (screenPath);

        juce::ColourGradient glass (juce::Colour (0xff0d1b18), screen.getX(), screen.getY(),
                                    juce::Colour (0xff030807), screen.getX(), screen.getBottom(), false);
        g.setGradientFill (glass);
        g.fillRect (screen);

        // Warm corner light and cooler lower glow.
        juce::ColourGradient warm (juce::Colour (0x2257e6c8), screen.getX() + 30.0f, screen.getY(),
                                   juce::Colour (0x0057e6c8), screen.getX() + 220.0f, screen.getY() + 150.0f, true);
        g.setGradientFill (warm);
        g.fillRect (screen);

        // Fine scanlines.
        for (float y = screen.getY(); y < screen.getBottom(); y += 3.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.018f));
            g.fillRect (screen.getX(), y, screen.getWidth(), 1.0f);
        }

        const auto content = screen.reduced (4.0f, 4.0f);
        const auto mode = engine.getTransportMode();
        const auto stateColour = modeColour (mode);
        const double bpmValue = juce::jmax (1.0, engine.getBpm());
        const double ppq = positionSeconds * bpmValue / 60.0;
        const int barNumber = static_cast<int> (std::floor (ppq / 4.0)) + 1;
        const int beatNumber = static_cast<int> (std::floor (std::fmod (ppq, 4.0))) + 1;

        // Timecode.
        const juce::String time = formatTimecode (positionSeconds);
        const juce::Rectangle<float> timeArea (content.getX(), content.getY() - 2.0f, 160.0f, 29.0f);
        g.setFont (theme::font (25.0f, 2, 0.06f));
        g.setColour (stateColour.withAlpha (0.26f));
        g.drawText (time, timeArea.translated (0.0f, 1.0f), juce::Justification::centredLeft, false);
        g.setColour (stateColour);
        g.drawText (time, timeArea, juce::Justification::centredLeft, false);

        // State badge.
        const juce::Rectangle<float> badge (content.getRight() - 86.0f, content.getY() + 1.0f, 86.0f, 18.0f);
        g.setColour (stateColour.withAlpha (0.16f));
        g.fillRoundedRectangle (badge, 9.0f);
        g.setColour (stateColour.withAlpha (0.70f));
        g.drawRoundedRectangle (badge, 9.0f, 1.0f);
        const bool blinkOn = (mode != TransportMode::recording && mode != TransportMode::countIn)
                             || (static_cast<int> (juce::Time::getMillisecondCounter() / 380) % 2 == 0);
        if (mode == TransportMode::recording || mode == TransportMode::countIn)
        {
            if (blinkOn)
            {
                g.setColour (stateColour.withAlpha (0.40f));
                g.fillEllipse (badge.getX() + 8.0f, badge.getCentreY() - 4.2f, 8.4f, 8.4f);
            }
            g.setColour (blinkOn ? stateColour.brighter (0.25f) : stateColour.withAlpha (0.45f));
            g.fillEllipse (badge.getX() + 10.0f, badge.getCentreY() - 2.2f, 4.4f, 4.4f);
        }
        else if (mode == TransportMode::playing)
        {
            juce::Path tri;
            tri.addTriangle (badge.getX() + 10.0f, badge.getCentreY() - 3.6f, badge.getX() + 10.0f, badge.getCentreY() + 3.6f, badge.getX() + 15.0f, badge.getCentreY());
            g.setColour (stateColour);
            g.fillPath (tri);
        }
        else
        {
            g.setColour (stateColour.withAlpha (0.8f));
            g.fillRoundedRectangle (badge.getX() + 10.0f, badge.getCentreY() - 3.0f, 6.0f, 6.0f, 1.0f);
        }
        g.setFont (theme::font (8.8f, 2, 0.07f));
        g.setColour (stateColour.brighter (0.15f));
        g.drawText (modeShortName (mode), badge.withTrimmedLeft (19.0f), juce::Justification::centredLeft, false);

        // Sub-line: bar/beat + tempo + count-in hint.
        const juce::Rectangle<float> subLine (content.getX() + 1.0f, content.getY() + 27.0f, content.getWidth() - 2.0f, 12.0f);
        juce::String leftInfo;
        if (mode == TransportMode::countIn)
        {
            const int beatsLeft = juce::jmax (1, static_cast<int> (engine.getCountInBeatsRemaining()));
            const int bar = beatsLeft > 4 ? 1 : 2;
            leftInfo = "COUNT-IN  BAR " + juce::String (bar) + " OF 2  -  " + juce::String (beatsLeft) + " " + (beatsLeft == 1 ? "BEAT" : "BEATS");
        }
        else
        {
            leftInfo = "BAR " + juce::String (barNumber).paddedLeft ('0', 3) + "  -  BEAT " + juce::String (beatNumber);
        }
        g.setFont (theme::font (8.6f, 1, 0.06f));
        g.setColour (mode == TransportMode::countIn ? amber : juce::Colours::white.withAlpha (0.78f));
        g.drawText (leftInfo, subLine, juce::Justification::centredLeft, false);

        const juce::String rightInfo = juce::String (bpmValue, 1) + " BPM  -  4/4";
        g.setColour (juce::Colours::white.withAlpha (0.58f));
        g.drawText (rightInfo, subLine, juce::Justification::centredRight, false);

        // Lanes.
        laneArea = juce::Rectangle<float> (content.getX(), content.getY() + 42.0f, content.getWidth(), 4.0f * 35.0f + 3.0f * 3.0f);
        const double maxLen = engine.getMaxClipLengthSeconds();
        for (int t = 0; t < kNumTracks; ++t)
        {
            const juce::Rectangle<float> lane (laneArea.getX(), laneArea.getY() + static_cast<float> (t) * 38.0f,
                                               laneArea.getWidth(), 35.0f);
            drawLane (g, t, lane, visibleSeconds, maxLen, mode, positionSeconds);
        }

        // Playhead across all lanes.
        {
            const float bodyX = laneArea.getX() + 27.0f;
            const float bodyW = laneArea.getWidth() - 27.0f;
            const float px = bodyX + static_cast<float> (juce::jlimit (0.0, 1.0, positionSeconds / juce::jmax (0.01, visibleSeconds))) * bodyW;
            const auto phColour = mode == TransportMode::recording ? recordRed.brighter (0.15f)
                                  : (mode == TransportMode::countIn ? amber : juce::Colour (0xffffe2a0));
            g.setColour (phColour.withAlpha (0.24f));
            g.drawVerticalLine (static_cast<int> (std::round (px)) - 1, laneArea.getY() - 2.0f, laneArea.getBottom() + 1.0f);
            g.drawVerticalLine (static_cast<int> (std::round (px)) + 1, laneArea.getY() - 2.0f, laneArea.getBottom() + 1.0f);
            g.setColour (phColour);
            g.drawVerticalLine (static_cast<int> (std::round (px)), laneArea.getY() - 2.0f, laneArea.getBottom() + 1.0f);

            juce::Path tri;
            tri.addTriangle (px - 4.0f, laneArea.getY() - 3.0f, px + 4.0f, laneArea.getY() - 3.0f, px, laneArea.getY() + 3.5f);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillPath (tri, juce::AffineTransform::translation (0.0f, 0.8f));
            g.setColour (phColour);
            g.fillPath (tri);
        }

        // Two-bar count-in overlay.
        if (mode == TransportMode::countIn)
        {
            const juce::Rectangle<float> panel (laneArea.getX() + 14.0f, laneArea.getCentreY() - 27.0f,
                                                laneArea.getWidth() - 28.0f, 54.0f);
            g.setColour (juce::Colour (0xdd020606));
            g.fillRoundedRectangle (panel, 5.0f);
            g.setColour (amber.withAlpha (0.78f));
            g.drawRoundedRectangle (panel, 5.0f, 1.1f);

            const int beatsLeft = juce::jmax (1, static_cast<int> (engine.getCountInBeatsRemaining()));
            const int bar = beatsLeft > 4 ? 1 : 2;
            g.setFont (theme::font (17.0f, 2, 0.12f));
            g.setColour (amber.withAlpha (0.30f));
            g.drawText ("COUNT-IN", panel.withTrimmedTop (4.0f), juce::Justification::centred, false);
            g.setColour (amber);
            g.drawText ("COUNT-IN", panel.withTrimmedTop (3.0f), juce::Justification::centred, false);
            g.setFont (theme::font (9.6f, 2, 0.08f));
            g.setColour (juce::Colours::white.withAlpha (0.86f));
            g.drawText ("BAR " + juce::String (bar) + " OF 2   -   " + juce::String (beatsLeft) + " " + (beatsLeft == 1 ? "BEAT LEFT" : "BEATS LEFT"),
                        panel.withTrimmedTop (28.0f), juce::Justification::centred, false);
        }

        // Subtle glass sheen across the top.
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.075f), screen.getX(), screen.getY(),
                                    juce::Colours::white.withAlpha (0.0f), screen.getX(), screen.getY() + 70.0f, false);
        g.setGradientFill (sheen);
        g.fillRect (screen.getX(), screen.getY(), screen.getWidth(), 70.0f);
    }

    g.setColour (juce::Colour (0xdd000000));
    g.drawRoundedRectangle (screen, 4.0f, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (screen.reduced (1.2f), 3.4f, 0.7f);

}

void TapeDisplay::seekFromX (float x, double visible)
{
    if (laneArea.getWidth() <= 1.0f)
        return;
    const auto mode = engine.getTransportMode();
    if (mode == TransportMode::countIn || mode == TransportMode::recording)
        return;

    const float bodyX = laneArea.getX() + 27.0f;
    const float bodyW = laneArea.getWidth() - 27.0f;
    const double seconds = static_cast<double> (juce::jlimit (0.0f, 1.0f, (x - bodyX) / juce::jmax (1.0f, bodyW))) * visible;
    const double limit = juce::jmax (engine.getMaxClipLengthSeconds(), 0.0);
    const double target = juce::jlimit (0.0, limit, seconds);
    if (onSeek != nullptr)
        onSeek (target);
}

void TapeDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onPopupMenu != nullptr)
            onPopupMenu();
        return;
    }
    seeking = true;
    seekFromX (e.position.x, visibleSeconds);
}

void TapeDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (seeking)
        seekFromX (e.position.x, visibleSeconds);
}

void TapeDisplay::mouseUp (const juce::MouseEvent&)
{
    seeking = false;
}

} // namespace lemagneto

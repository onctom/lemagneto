#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>

#include "Engine/AudioEngine.h"
#include "Theme.h"

#include <functional>
#include <memory>
#include <vector>

namespace lemagneto
{
//==============================================================================
/** Small helper shared by every drawn control: a crisp white silkscreen caption
    with a soft dark shadow so it stays readable on brushed metal. */
void drawSilkText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                   float height, juce::Colour colour = juce::Colours::white,
                   juce::Justification justification = juce::Justification::centred,
                   float kerning = 0.04f, bool bold = true);

//==============================================================================
/** A 3D rotary control with a white caption and value read-out underneath.
    Two interaction styles are supported:
      - continuous: drag vertically, wheel, double-click to reset
      - detented:   click for a pop-up list of positions, wheel cycles */
class LabeledKnob3D final : public juce::Component,
                            public juce::SettableTooltipClient
{
public:
    LabeledKnob3D (juce::String labelText, double minimum, double maximum, double initialValue,
                   double stepValue, std::function<juce::String (double)> formatter = {});

    void setLabel (juce::String newLabel);
    void setValueFormatter (std::function<juce::String (double)> formatter);
    void setSkewFactor (double factor);
    void setAccentColour (juce::Colour colour);
    void setDetentNames (const juce::StringArray& names);
    void setShowValue (bool shouldShow);

    void setValue (double newValue, juce::NotificationType notification = juce::dontSendNotification);
    double getValue() const noexcept { return value; }

    std::function<void (double)> onValueChange;
    std::function<void()> onPopupMenu;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hovered = false; repaint(); }

private:
    double valueToProportion (double v) const noexcept;
    double proportionToValue (double p) const noexcept;
    double normalise (double v) const noexcept;
    void updateTooltip();
    void showDetentMenu();

    juce::String label;
    double minValue = 0.0;
    double maxValue = 1.0;
    double defaultValue = 0.0;
    double step = 0.01;
    double value = 0.0;
    double skew = 1.0;
    bool detentMode = false;
    bool showValue = true;
    bool hovered = false;
    bool dragging = false;
    double dragStartValue = 0.0;
    float dragStartY = 0.0f;
    juce::StringArray detentNames;
    std::function<juce::String (double)> valueFormatter;
    juce::Colour accent = theme::amber;
};

//==============================================================================
/** A chunky illuminated push switch used for ARM, MUTE and CLICK. */
class Rocker3D final : public juce::Component,
                       public juce::SettableTooltipClient
{
public:
    Rocker3D (juce::String labelText, juce::Colour litColour);

    void setLabel (juce::String newLabel);
    void setOn (bool shouldBeOn);
    bool isOn() const noexcept { return on; }

    std::function<void()> onClick;
    std::function<void()> onPopupMenu;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hovered = false; pressed = false; repaint(); }

private:
    juce::String label;
    juce::Colour litColour;
    bool on = false;
    bool hovered = false;
    bool pressed = false;
};

//==============================================================================
/** Two-position AUDIO / MIDI slide switch with a white MODE caption. */
class ModeSwitch3D final : public juce::Component,
                           public juce::SettableTooltipClient
{
public:
    ModeSwitch3D();

    void setMidi (bool shouldBeMidi);
    bool isMidi() const noexcept { return midi; }

    std::function<void()> onClick;
    std::function<void()> onPopupMenu;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hovered = false; pressed = false; repaint(); }

private:
    bool midi = false;
    bool hovered = false;
    bool pressed = false;
};

//==============================================================================
/** Classic long-throw channel fader with a machined cap, dB scale, white caption
    and live value read-out underneath. */
class Fader3D final : public juce::Component,
                      public juce::SettableTooltipClient
{
public:
    explicit Fader3D (juce::String labelText = "FADER");

    void setLabel (juce::String newLabel);
    void setAccentColour (juce::Colour colour);
    void setGain (double linearGain);
    double getGain() const noexcept { return gain; }
    double getDefaultGain() const noexcept { return 0.8; }

    std::function<void (double)> onGainChange;
    std::function<void()> onPopupMenu;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hovered = false; repaint(); }

private:
    float positionForGain (double linearGain) const noexcept;
    void setGainFromPosition (float position, juce::NotificationType notification);
    void updateTooltip();

    juce::String label;
    juce::Colour accent = theme::amber;
    double gain = 0.8;
    bool hovered = false;
    bool dragging = false;
};

//==============================================================================
/** Back-lit analogue VU meter with a warm face, red zone, moving needle, glass
    reflection and a dark 3D bezel. */
class VuMeter3D final : public juce::Component
{
public:
    VuMeter3D (int trackIndex, juce::Colour needleColour = juce::Colour (0xff17120e));

    void setLevel (float linearPeak, bool immediate = false);
    void setCaption (juce::String caption);

    void paint (juce::Graphics&) override;

private:
    float displayedLevel = 0.0f;
    juce::Colour accent;
    juce::String caption;
};

//==============================================================================
/** One of the six piano-style transport keys. The RECORD key carries its red cap. */
class TransportKey3D final : public juce::Component,
                             public juce::SettableTooltipClient
{
public:
    enum class Kind { record, play, rewind, fastForward, stop, pause };

    TransportKey3D (Kind keyKind, juce::String labelText);

    void setActive (bool shouldBeActive);
    bool isActive() const noexcept { return active; }

    std::function<void()> onClick;
    std::function<void()> onPopupMenu;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hovered = false; pressed = false; repaint(); }

private:
    Kind kind;
    juce::String label;
    bool active = false;
    bool hovered = false;
    bool pressed = false;
};

//==============================================================================
/** Tiny "INS 0/4" pill that opens the plug-in rack for this strip. */
class InsertPill final : public juce::Component,
                         public juce::SettableTooltipClient
{
public:
    InsertPill();

    void setCount (int loadedCount, int slotCount = kInsertSlots);
    int getCount() const noexcept { return count; }

    std::function<void()> onClick;
    std::function<void()> onPopupMenu;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hovered = false; pressed = false; repaint(); }

private:
    int count = 0;
    int total = kInsertSlots;
    bool hovered = false;
    bool pressed = false;
};

//==============================================================================
/** Three-digit VFD counter that replaces the mechanical counter on the skin. */
class CounterDisplay3D final : public juce::Component
{
public:
    CounterDisplay3D() = default;
    void setBarAndBeat (int barNumber, int beatNumber);
    void setPreviewText (const juce::String& text) { previewText = text; repaint(); }

    void paint (juce::Graphics&) override;

private:
    int bar = 1;
    int beat = 1;
    juce::String previewText;
};

//==============================================================================
/** Compact stereo LED ladder for the master strip. */
class MasterLedLadder final : public juce::Component
{
public:
    MasterLedLadder() = default;

    void setLevels (float peakL, float peakR, bool immediate = false);
    void paint (juce::Graphics&) override;

private:
    float displayedL = 0.0f;
    float displayedR = 0.0f;
};

//==============================================================================
/** The tape transport display that sits in the cassette bay. It shows the VFD
    timecode, bar/beat counter, state, four waveform/MIDI lanes and a playhead. */
class TapeDisplay final : public juce::Component,
                          public juce::SettableTooltipClient
{
public:
    explicit TapeDisplay (AudioEngine& engineToUse);

    /** Recomputes the visible time window and repaints. */
    void refresh();

    std::function<void (double)> onSeek;
    std::function<void()> onPopupMenu;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    struct WaveCache
    {
        const AudioClip* clip = nullptr;
        std::vector<float> low;
        std::vector<float> high;
    };

    void ensureWaveCache (int track, const std::shared_ptr<const AudioClip>& clip);
    void drawLane (juce::Graphics&, int track, juce::Rectangle<float> lane, double visibleSeconds,
                   double maxClipLength, TransportMode mode, double positionSeconds);
    void seekFromX (float x, double visibleSeconds);
    void updateTooltip();

    AudioEngine& engine;
    std::array<WaveCache, kNumTracks> waveCache;
    double visibleSeconds = 12.0;
    double positionSeconds = 0.0;
    juce::Rectangle<float> laneArea;
    bool seeking = false;
};

} // namespace lemagneto

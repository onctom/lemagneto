#include "MainPanel.h"

#include <cmath>
#include <map>

namespace lemagneto
{
using namespace theme;

namespace
{
constexpr int kStripX[kNumTracks] = { 234, 344, 453, 562 };
constexpr int kStripTop = 258;
constexpr int kStripHeight = 400;

juce::String formatDbKnob (double v)
{
    return (v > 0.0001 ? "+" : "") + juce::String (v, 1) + " dB";
}

juce::String formatPanKnob (double v)
{
    if (std::abs (v) < 0.005)
        return "C";
    const int amount = static_cast<int> (std::lround (std::abs (v) * 100.0));
    return (v < 0.0 ? "L " : "R ") + juce::String (amount);
}

juce::String formatBpmKnob (double v)
{
    const bool whole = std::abs (v - std::round (v)) < 0.01;
    return (whole ? juce::String (static_cast<int> (std::round (v)))
                  : juce::String (v, 1)) + " BPM";
}

juce::String formatInputRouting (double v)
{
    switch (juce::jlimit (0, 3, static_cast<int> (std::llround (v))))
    {
        case 0: return "IN 1";
        case 1: return "IN 2";
        case 2: return "1+2";
        case 3: return "BOUNCE";
    }
    return "IN 1";
}

juce::String formatPeakDb (float linearPeak)
{
    if (linearPeak <= 0.000001f)
        return "-inf";
    const float db = juce::Decibels::gainToDecibels (linearPeak, -80.0f);
    return (db > 0.0f ? "+" : "") + juce::String (db, 1) + " dB";
}

juce::String formatTimecode (double seconds)
{
    seconds = juce::jmax (0.0, seconds);
    const int mins = static_cast<int> (seconds / 60.0);
    const double rem = seconds - static_cast<double> (mins) * 60.0;
    return juce::String (mins).paddedLeft ('0', 2) + ":" + juce::String (rem, 2).paddedLeft ('0', 5);
}

juce::ColourGradient verticalGradient (juce::Colour top, juce::Colour bottom, juce::Rectangle<float> r)
{
    return juce::ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false);
}

//==============================================================================
/** Asynchronous popup menu with a small action table keyed by item id. */
struct MenuState
{
    juce::PopupMenu menu;
    std::map<int, std::function<void()>> actions;
    int nextId = 1;

    int add (juce::PopupMenu& target, const juce::String& text, std::function<void()> action,
             bool enabled = true, bool ticked = false)
    {
        const int id = nextId++;
        target.addItem (id, text, enabled, ticked);
        if (action != nullptr)
            actions[id] = std::move (action);
        return id;
    }

    void run (juce::Component* targetComponent)
    {
        auto state = std::make_shared<MenuState> (std::move (*this));
        state->menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (targetComponent),
                                   [state] (int result)
                                   {
                                       if (result <= 0)
                                           return;
                                       const auto it = state->actions.find (result);
                                       if (it != state->actions.end() && it->second != nullptr)
                                           it->second();
                                   });
    }
};

juce::String slotMenuLabel (int slotIndex, const SlotInfo& info)
{
    juce::String text = juce::String (slotIndex + 1) + "   ";
    if (! info.hasPlugin)
        return text + "EMPTY";
    text += info.name.isNotEmpty() ? info.name : juce::String ("Plug-in");
    if (! info.loaded)
        text += " (OFFLINE)";
    else if (info.bypassed)
        text += " (BYPASSED)";
    return text;
}

} // namespace

//==============================================================================
/** Flat engraved push button used for the header actions. */
class SkinButton final : public juce::Component,
                         public juce::SettableTooltipClient
{
public:
    SkinButton (juce::String buttonText, juce::Colour buttonAccent, bool isPrimary = false)
        : text (std::move (buttonText)), accent (buttonAccent), primary (isPrimary)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTooltip (text);
    }

    std::function<void()> onClick;

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat().reduced (0.5f);
        const bool hot = isMouseOver() || hasKeyboardFocus (false);

        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (b.translated (0.0f, 2.0f), 5.0f);

        const auto top = primary ? (pressed ? juce::Colour (0xff9a5720) : juce::Colour (0xffd88532))
                                 : (hot ? juce::Colour (0xff4a453e) : juce::Colour (0xff39352f));
        const auto bottom = primary ? (pressed ? juce::Colour (0xff5e3110) : juce::Colour (0xff8a4a1a))
                                    : (hot ? juce::Colour (0xff26231f) : juce::Colour (0xff1a1816));
        g.setGradientFill (verticalGradient (top, bottom, b));
        g.fillRoundedRectangle (b, 4.5f);

        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.drawRoundedRectangle (b, 4.5f, 1.1f);
        g.setColour (juce::Colours::white.withAlpha (hot ? 0.24f : 0.14f));
        g.drawLine (b.getX() + 4.0f, b.getY() + 1.2f, b.getRight() - 4.0f, b.getY() + 1.2f, 0.9f);

        const auto textColour = primary ? creamBright : (hot ? creamBright : accent);
        drawSilkText (g, text, b.translated (0.0f, pressed ? 1.0f : 0.0f), 11.0f, textColour,
                      juce::Justification::centred, 0.10f, true);
    }

    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { pressed = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override { pressed = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const bool wasPressed = pressed;
        pressed = false;
        repaint();
        if (wasPressed && ! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition()))
            if (onClick != nullptr)
                onClick();
    }

private:
    juce::String text;
    juce::Colour accent;
    bool primary = false;
    bool pressed = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SkinButton)
};

//==============================================================================
// TrackStrip
//==============================================================================
TrackStrip::TrackStrip (AudioEngine& engineToUse, int trackIndex)
    : engine (engineToUse), track (trackIndex)
{
    const auto accent = theme::trackColour (track);

    // ---- INPUT routing selector -------------------------------------------------
    inputKnob = std::make_unique<LabeledKnob3D> ("INPUT", 0.0, 3.0, 2.0, 1.0,
                                                 [] (double v) { return formatInputRouting (v); });
    inputKnob->setDetentNames ({ "IN 1", "IN 2", "1+2", "BOUNCE" });
    inputKnob->setValueFormatter ([] (double v) { return formatInputRouting (v); });
    inputKnob->setAccentColour (accent);
    inputKnob->onValueChange = [this] (double v)
    {
        if (syncing)
            return;
        const auto routing = static_cast<InputRouting> (juce::jlimit (0, 3, static_cast<int> (std::llround (v))));
        if (! engine.isRoutingAvailable (track, routing))
        {
            if (onNotice != nullptr)
                onNotice ("INPUT 2 and 1+2 STEREO need a two-input audio interface. Open SETTINGS to choose one.", true);
            syncFromEngine (true);
            return;
        }
        engine.setTrackInputRouting (track, routing);
        rebuildInputTooltip();
        if (onNotice != nullptr)
            onNotice ("Track " + juce::String (track + 1) + " input: " + routingName (routing) + ".", false);
    };
    inputKnob->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*inputKnob);

    // ---- GAIN (input trim) ---------------------------------------------------------
    gainKnob = std::make_unique<LabeledKnob3D> ("GAIN", -20.0, 20.0, 0.0, 0.1,
                                                [] (double v) { return formatDbKnob (v); });
    gainKnob->setAccentColour (accent);
    gainKnob->onValueChange = [this] (double v)
    {
        if (syncing)
            return;
        engine.setTrackTrim (track, static_cast<float> (juce::Decibels::decibelsToGain (v)));
    };
    gainKnob->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*gainKnob);

    // ---- HIGH / LOW shelving EQ ------------------------------------------------------
    highKnob = std::make_unique<LabeledKnob3D> ("HIGH", -12.0, 12.0, 0.0, 0.1,
                                                [] (double v) { return formatDbKnob (v); });
    highKnob->setAccentColour (accent);
    highKnob->onValueChange = [this] (double v)
    {
        if (syncing)
            return;
        engine.setTrackHighDb (track, static_cast<float> (v));
    };
    highKnob->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*highKnob);

    lowKnob = std::make_unique<LabeledKnob3D> ("LOW", -12.0, 12.0, 0.0, 0.1,
                                               [] (double v) { return formatDbKnob (v); });
    lowKnob->setAccentColour (accent);
    lowKnob->onValueChange = [this] (double v)
    {
        if (syncing)
            return;
        engine.setTrackLowDb (track, static_cast<float> (v));
    };
    lowKnob->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*lowKnob);

    // ---- PAN (row 4, left position) ---------------------------------------------------
    panKnob = std::make_unique<LabeledKnob3D> ("PAN", -1.0, 1.0, 0.0, 0.01,
                                               [] (double v) { return formatPanKnob (v); });
    panKnob->setAccentColour (accent);
    panKnob->onValueChange = [this] (double v)
    {
        if (syncing)
            return;
        engine.setTrackPan (track, static_cast<float> (v));
    };
    panKnob->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*panKnob);

    // ---- REC ARM switch (red rocker, row 2 right) ---------------------------------------
    armSwitch = std::make_unique<Rocker3D> ("ARM", recordRed);
    armSwitch->setTooltip ("REC ARM: arm this track for recording. Right-click for track options.");
    armSwitch->onClick = [this]
    {
        engine.setTrackArmed (track, armSwitch->isOn());
        armed = armSwitch->isOn();
        repaint();
    };
    armSwitch->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*armSwitch);

    // ---- MUTE switch (dark rocker, row 3 right) -------------------------------------------
    muteSwitch = std::make_unique<Rocker3D> ("MUTE", amber);
    muteSwitch->setTooltip ("MUTE: silence this track. Right-click for track options.");
    muteSwitch->onClick = [this]
    {
        engine.setTrackMuted (track, muteSwitch->isOn());
        muted = muteSwitch->isOn();
        repaint();
    };
    muteSwitch->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*muteSwitch);

    // ---- MODE switch (AUDIO / MIDI, row 4 right) --------------------------------------------
    modeSwitch = std::make_unique<ModeSwitch3D>();
    modeSwitch->onClick = [this]
    {
        const auto newMode = modeSwitch->isMidi() ? TrackMode::midi : TrackMode::audio;
        engine.setTrackMode (track, newMode);
        mode = newMode;
        repaint();
    };
    modeSwitch->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*modeSwitch);

    // ---- Fader ---------------------------------------------------------------------------------
    fader = std::make_unique<Fader3D> ("FADER");
    fader->setAccentColour (accent);
    fader->onGainChange = [this] (double gain)
    {
        if (syncing)
            return;
        engine.setTrackGain (track, gain);
    };
    fader->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*fader);

    // ---- Inserts pill ----------------------------------------------------------------------------
    insertPill = std::make_unique<InsertPill>();
    insertPill->onClick = [this] { openRack(); };
    insertPill->onPopupMenu = [this] { if (onOpenMenu) onOpenMenu (track); };
    addAndMakeVisible (*insertPill);

    syncFromEngine (true);
}

TrackStrip::~TrackStrip() = default;

juce::Rectangle<int> TrackStrip::knobRect (int col, int row) const
{
    static constexpr int rowCentre[4] { 54, 106, 153, 198 };
    const int cx = (col == 0 ? 31 : 81);
    return { cx - 28, rowCentre[row] - 23, 56, 56 };
}

juce::Rectangle<int> TrackStrip::rockerRect (int row) const
{
    static constexpr int rowCentre[3] { 54, 106, 153 };
    return { 60, rowCentre[row] - 15, 42, 42 };
}

juce::Rectangle<int> TrackStrip::modeRect() const
{
    return { 57, 183, 49, 42 };
}

juce::Rectangle<int> TrackStrip::faderRect() const
{
    return { 13, 240, 84, 141 };
}

int TrackStrip::loadedInsertCount() const
{
    int count = 0;
    for (int i = 0; i < kInsertSlots; ++i)
        if (engine.getSlotInfo (trackSlotId (track, i)).hasPlugin)
            ++count;
    return count;
}

void TrackStrip::openRack()
{
    int slot = trackSlotId (track, 0);
    for (int i = 0; i < kInsertSlots; ++i)
    {
        const int id = trackSlotId (track, i);
        if (! engine.getSlotInfo (id).hasPlugin)
        {
            slot = id;
            break;
        }
    }
    if (onOpenBrowser != nullptr)
        onOpenBrowser (slot);
}

void TrackStrip::rebuildInputTooltip()
{
    juce::String text = "INPUT routing: click to choose IN 1, IN 2, IN 1+2 STEREO or BOUNCE (records the playing mix).";
    const bool twoIn = engine.isRoutingAvailable (track, InputRouting::input2);
    if (! twoIn)
        text += "  IN 2 and 1+2 STEREO are unavailable with the current audio device.";
    inputKnob->setTooltip (text);

    int key = engine.getInputChannelCount() << 8;
    for (int r = 0; r < 4; ++r)
        if (engine.isRoutingAvailable (track, static_cast<InputRouting> (r)))
            key |= (1 << r);
    key |= static_cast<int> (engine.getTrackInputRouting (track)) << 16;
    lastInputKey = key;
}

void TrackStrip::syncFromEngine (bool force)
{
    const juce::ScopedValueSetter<bool> sv (syncing, true);

    const auto oldMode = mode;
    const bool oldArmed = armed;
    const bool oldMuted = muted;

    mode = engine.getTrackMode (track);
    modeSwitch->setMidi (mode == TrackMode::midi);

    armed = engine.isTrackArmed (track);
    muted = engine.isTrackMuted (track);
    armSwitch->setOn (armed);
    muteSwitch->setOn (muted);

    inputKnob->setValue (static_cast<double> (static_cast<int> (engine.getTrackInputRouting (track))),
                         juce::dontSendNotification);

    const double trimGain = static_cast<double> (engine.getTrackTrim (track));
    const double trimDb = trimGain <= 0.0001
                              ? -20.0
                              : juce::jlimit (-20.0, 20.0,
                                              static_cast<double> (juce::Decibels::gainToDecibels (static_cast<float> (trimGain))));
    gainKnob->setValue (trimDb, juce::dontSendNotification);
    highKnob->setValue (juce::jlimit (-12.0, 12.0, static_cast<double> (engine.getTrackHighDb (track))),
                        juce::dontSendNotification);
    lowKnob->setValue (juce::jlimit (-12.0, 12.0, static_cast<double> (engine.getTrackLowDb (track))),
                       juce::dontSendNotification);
    panKnob->setValue (juce::jlimit (-1.0, 1.0, static_cast<double> (engine.getTrackPan (track))),
                       juce::dontSendNotification);
    fader->setGain (engine.getTrackGain (track));

    int key = engine.getInputChannelCount() << 8;
    for (int r = 0; r < 4; ++r)
        if (engine.isRoutingAvailable (track, static_cast<InputRouting> (r)))
            key |= (1 << r);
    key |= static_cast<int> (engine.getTrackInputRouting (track)) << 16;
    if (force || key != lastInputKey)
        rebuildInputTooltip();

    if (force || oldMode != mode || oldArmed != armed || oldMuted != muted)
        repaint();

    refreshDynamic();
}

void TrackStrip::refreshDynamic()
{
    insertPill->setCount (loadedInsertCount(), kInsertSlots);

    const bool armNow = engine.isTrackArmed (track);
    const bool muteNow = engine.isTrackMuted (track);
    if (armNow != armed || muteNow != muted)
    {
        armed = armNow;
        muted = muteNow;
        const juce::ScopedValueSetter<bool> sv (syncing, true);
        armSwitch->setOn (armed);
        muteSwitch->setOn (muted);
        repaint();
    }
}

void TrackStrip::resized()
{
    inputKnob->setBounds (knobRect (0, 0));
    gainKnob->setBounds (knobRect (1, 0));
    highKnob->setBounds (knobRect (0, 1));
    armSwitch->setBounds (rockerRect (1));
    lowKnob->setBounds (knobRect (0, 2));
    muteSwitch->setBounds (rockerRect (2));
    panKnob->setBounds (knobRect (0, 3));
    modeSwitch->setBounds (modeRect());
    fader->setBounds (faderRect());

    insertPill->setBounds (48, 7, 57, 14);
}

void TrackStrip::paint (juce::Graphics& g)
{
    const auto accent = theme::trackColour (track);

    // Track header bar. The InsertPill sits on its right side; the channel number is drawn here.
    const auto bar = headerRect().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.32f));
    g.fillRoundedRectangle (bar.translated (0.0f, 1.2f), 3.2f);
    g.setGradientFill (verticalGradient (juce::Colour (0xff4a4741), juce::Colour (0xff23211e), bar));
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.82f));
    g.drawRoundedRectangle (bar, 3.0f, 1.0f);
    g.setColour (accent.withAlpha (0.85f));
    g.fillRoundedRectangle (bar.getX() + 1.0f, bar.getY() + 1.0f, 3.0f, bar.getHeight() - 2.0f, 1.5f);

    drawSilkText (g, "CH " + juce::String (track + 1),
                  { bar.getX() + 5.0f, bar.getY() - 0.5f, 36.0f, bar.getHeight() + 1.0f },
                  10.5f, muted ? juce::Colours::white.withAlpha (0.45f) : juce::Colours::white,
                  juce::Justification::centredLeft, 0.05f, true);

    if (armed)
    {
        const juce::Rectangle<float> dot (bar.getX() + 38.0f, bar.getCentreY() - 2.0f, 4.0f, 4.0f);
        g.setColour (recordRed.withAlpha (0.35f));
        g.fillEllipse (dot.expanded (1.8f));
        g.setColour (recordRed.brighter (0.25f));
        g.fillEllipse (dot);
    }
}

//==============================================================================
// MainPanel
//==============================================================================
MainPanel::MainPanel (AudioEngine& engineToUse) : engine (engineToUse)
{
    backgroundCache = juce::ImageFileFormat::loadFrom (LeMagnetoAssets::LeMagnetoSkin_jpg,
                                                       static_cast<std::size_t> (LeMagnetoAssets::LeMagnetoSkin_jpgSize));
    logoImage = juce::ImageFileFormat::loadFrom (LeMagnetoAssets::onctom_logo_png,
                                                 static_cast<std::size_t> (LeMagnetoAssets::onctom_logo_pngSize));

    // ---- Header buttons ----------------------------------------------------------
    auto makeHeaderButton = [this] (std::unique_ptr<SkinButton>& button, const juce::String& text,
                                    juce::Colour accent, bool primary, std::function<void()> action)
    {
        button = std::make_unique<SkinButton> (text, accent, primary);
        button->onClick = std::move (action);
        addAndMakeVisible (*button);
    };

    makeHeaderButton (newButton, "NEW", cream, false, [this] { if (onNewProject) onNewProject(); });
    makeHeaderButton (openButton, "OPEN", cream, false, [this] { if (onOpenProject) onOpenProject(); });
    makeHeaderButton (saveButton, "SAVE", cream, false, [this] { if (onSaveProject) onSaveProject(); });
    makeHeaderButton (exportButton, "EXPORT WAV", creamBright, true, [this] { if (onExportMix) onExportMix(); });
    makeHeaderButton (pluginsButton, "PLUG-INS", cream, false, [this] { if (onOpenPluginBrowser) onOpenPluginBrowser (trackSlotId (0, 0)); });
    makeHeaderButton (settingsButton, "SETTINGS", cream, false, [this] { if (onOpenSettings) onOpenSettings(); });

    // ---- Track strips and their VU meters ------------------------------------------------
    for (int t = 0; t < kNumTracks; ++t)
    {
        auto strip = std::make_unique<TrackStrip> (engine, t);
        strip->onOpenBrowser = [this] (int slotId) { if (onOpenPluginBrowser) onOpenPluginBrowser (slotId); };
        strip->onOpenEditor = [this] (int slotId) { if (onOpenPluginEditor) onOpenPluginEditor (slotId); };
        strip->onOpenMenu = [this] (int track) { showTrackMenu (track, strips[static_cast<std::size_t> (track)].get()); };
        strip->onNotice = [this] (const juce::String& text, bool isError) { setStatusMessage (text, isError); };
        strips[static_cast<std::size_t> (t)] = std::move (strip);
        addAndMakeVisible (*strips[static_cast<std::size_t> (t)]);

        auto meter = std::make_unique<VuMeter3D> (t);
        vuMeters[static_cast<std::size_t> (t)] = std::move (meter);
        addAndMakeVisible (*vuMeters[static_cast<std::size_t> (t)]);
    }

    // ---- Master strip controls -----------------------------------------------------------
    tempoKnob = std::make_unique<LabeledKnob3D> ("TEMPO", 40.0, 240.0, 120.0, 0.5,
                                                 [] (double v) { return formatBpmKnob (v); });
    tempoKnob->setAccentColour (amber);
    tempoKnob->onValueChange = [this] (double v)
    {
        engine.setBpm (juce::jlimit (40.0, 240.0, v));
        setStatusMessage ("Tempo set to " + formatBpmKnob (juce::jlimit (40.0, 240.0, v)) + " - count-in and plug-ins follow it.");
    };
    tempoKnob->onPopupMenu = [this] { showMasterMenu (tempoKnob.get()); };
    addAndMakeVisible (*tempoKnob);

    clickSwitch = std::make_unique<Rocker3D> ("CLICK", amber);
    clickSwitch->setTooltip ("CLICK: two-bar count-in click on/off. Right-click for master options.");
    clickSwitch->onClick = [this]
    {
        engine.setClickEnabled (clickSwitch->isOn());
        setStatusMessage (clickSwitch->isOn() ? "Count-in click enabled."
                                              : "Count-in click muted (the two-bar pre-roll still runs).");
    };
    clickSwitch->onPopupMenu = [this] { showMasterMenu (clickSwitch.get()); };
    addAndMakeVisible (*clickSwitch);

    trimKnob = std::make_unique<LabeledKnob3D> ("TRIM", -20.0, 12.0, 0.0, 0.1,
                                                [] (double v) { return formatDbKnob (v); });
    trimKnob->setAccentColour (amber);
    trimKnob->onValueChange = [this] (double v)
    {
        engine.setMasterTrim (static_cast<float> (juce::Decibels::decibelsToGain (v)));
    };
    trimKnob->onPopupMenu = [this] { showMasterMenu (trimKnob.get()); };
    addAndMakeVisible (*trimKnob);

    masterFader = std::make_unique<Fader3D> ("MASTER");
    masterFader->setAccentColour (amber);
    masterFader->onGainChange = [this] (double gain)
    {
        engine.setMasterGain (gain);
    };
    masterFader->onPopupMenu = [this] { showMasterMenu (masterFader.get()); };
    addAndMakeVisible (*masterFader);

    masterLadder = std::make_unique<MasterLedLadder>();
    addAndMakeVisible (*masterLadder);

    // ---- Cassette bay: tape display, counter and transport keys ----------------------------
    tapeDisplay = std::make_unique<TapeDisplay> (engine);
    tapeDisplay->onSeek = [this] (double seconds)
    {
        const double sr = engine.getSampleRate();
        engine.requestSeek (static_cast<juce::int64> (std::llround (seconds * sr)));
        setStatusMessage ("Parked at " + formatTimecode (seconds) + ".");
    };
    tapeDisplay->onPopupMenu = [this] { showMasterMenu (tapeDisplay.get()); };
    addAndMakeVisible (*tapeDisplay);

    counter = std::make_unique<CounterDisplay3D>();
    addAndMakeVisible (*counter);

    auto makeKey = [this] (int index, TransportKey3D::Kind kind, const juce::String& label,
                           std::function<void()> action)
    {
        auto key = std::make_unique<TransportKey3D> (kind, label);
        key->onClick = std::move (action);
        key->onPopupMenu = [this] { showMasterMenu (transportKeys[0].get()); };
        transportKeys[static_cast<std::size_t> (index)] = std::move (key);
        addAndMakeVisible (*transportKeys[static_cast<std::size_t> (index)]);
    };

    makeKey (0, TransportKey3D::Kind::record, "REC", [this] { handleRecordButton(); });
    makeKey (1, TransportKey3D::Kind::play, "PLAY", [this] { handlePlayButton(); });
    makeKey (2, TransportKey3D::Kind::rewind, "REW", [this] { handleWind (-2.0); });
    makeKey (3, TransportKey3D::Kind::fastForward, "FF", [this] { handleWind (2.0); });
    makeKey (4, TransportKey3D::Kind::stop, "STOP", [this]
    {
        const bool wasRecording = engine.getTransportMode() == TransportMode::recording
                               || engine.getTransportMode() == TransportMode::countIn;
        paused = false;
        engine.requestStop();
        setStatusMessage (wasRecording ? "Stopping and finalising the take..." : "Stopped.");
    });
    makeKey (5, TransportKey3D::Kind::pause, "PAUSE", [this] { handlePauseButton(); });

    setSize (kCanvasWidth, kCanvasHeight);
    syncControlsFromEngine();
}

MainPanel::~MainPanel() = default;

void MainPanel::resized()
{
    // Header buttons.
    newButton->setBounds (858, 24, 58, 32);
    openButton->setBounds (922, 24, 58, 32);
    saveButton->setBounds (986, 24, 58, 32);
    exportButton->setBounds (1050, 24, 92, 32);
    pluginsButton->setBounds (1148, 24, 82, 32);
    settingsButton->setBounds (1236, 24, 86, 32);

    // Track strips and VU meters.
    for (int t = 0; t < kNumTracks; ++t)
    {
        strips[static_cast<std::size_t> (t)]->setBounds (kStripX[t], kStripTop, 110, kStripHeight);
        vuMeters[static_cast<std::size_t> (t)]->setBounds (236 + t * 140, 135, 124, 78);
    }

    // Master strip controls positioned over the printed knobs of the skin.
    tempoKnob->setBounds (674, 337, 56, 56);
    clickSwitch->setBounds (684, 440, 42, 42);
    trimKnob->setBounds (724, 431, 56, 56);
    masterFader->setBounds (684, 498, 84, 141);
    masterLadder->setBounds (1146, 678, 66, 42);

    // Recorder bay.
    tapeDisplay->setBounds (805, 250, 307, 229);
    counter->setBounds (1029, 204, 83, 29);

    static constexpr int keyCentre[6] { 842, 886, 930, 974, 1018, 1062 };
    for (int i = 0; i < 6; ++i)
        transportKeys[static_cast<std::size_t> (i)]->setBounds (keyCentre[i] - 21, 556, 42, 89);
}

//==============================================================================
void MainPanel::handleRecordButton()
{
    const auto mode = engine.getTransportMode();
    if (mode == TransportMode::countIn || mode == TransportMode::recording)
    {
        paused = false;
        engine.requestStop();
        setStatusMessage ("Stopping recording and finalising the take...");
        return;
    }

    juce::String error;
    if (! engine.requestRecord (error))
    {
        setAlert (error.toUpperCase(), true, 4500);
        setStatusMessage (error, true);
        return;
    }

    paused = false;
    setStatusMessage ("Two-bar count-in started. Recording begins after 8 clicks.");
    setAlert (juce::String::fromUTF8 ("COUNT-IN  \xC2\xB7  2 BARS  \xC2\xB7  GET READY"), false, 2500);
}

void MainPanel::handlePlayButton()
{
    const auto mode = engine.getTransportMode();
    if (mode == TransportMode::stopped)
    {
        paused = false;
        engine.requestPlay();
        setStatusMessage ("Playing.");
    }
    else if (mode == TransportMode::playing)
    {
        paused = true;
        engine.requestStop();
        setStatusMessage ("Paused at " + formatTimecode (engine.getTransportSeconds()) + ".");
    }
    else
    {
        setStatusMessage ("Stop the recording pass before starting playback.", true);
    }
}

void MainPanel::handlePauseButton()
{
    const auto mode = engine.getTransportMode();
    if (mode == TransportMode::stopped)
    {
        paused = false;
        engine.requestPlay();
        setStatusMessage ("Playing.");
    }
    else if (mode == TransportMode::playing)
    {
        paused = true;
        engine.requestStop();
        setStatusMessage ("Paused at " + formatTimecode (engine.getTransportSeconds()) + ".");
    }
    else
    {
        setStatusMessage ("Stop the recording pass before pausing playback.", true);
    }
}

void MainPanel::togglePlayPause()
{
    const auto mode = engine.getTransportMode();
    if (mode == TransportMode::stopped)
    {
        paused = false;
        engine.requestPlay();
        setStatusMessage ("Playing.");
    }
    else if (mode == TransportMode::playing)
    {
        paused = true;
        engine.requestStop();
        setStatusMessage ("Paused at " + formatTimecode (engine.getTransportSeconds()) + ".");
    }
}

void MainPanel::handleWind (double deltaSeconds)
{
    const auto mode = engine.getTransportMode();
    if (mode == TransportMode::countIn || mode == TransportMode::recording)
    {
        setStatusMessage ("Stop the recording pass before winding the tape.", true);
        return;
    }

    const double sr = engine.getSampleRate();
    const auto target = juce::jmax<juce::int64> (0, engine.getTransportSample()
                                                    + static_cast<juce::int64> (std::llround (deltaSeconds * sr)));
    engine.requestSeek (target);
    setStatusMessage (deltaSeconds < 0.0 ? "Rewound 2 seconds." : "Fast-forwarded 2 seconds.");
}

void MainPanel::buildTransportData()
{
    const auto mode = engine.getTransportMode();
    const double sr = engine.getSampleRate();
    const double bpmValue = juce::jmax (20.0, engine.getBpm());
    const double position = engine.getTransportSeconds();

    // Transport key lamps.
    transportKeys[0]->setActive (mode == TransportMode::recording || mode == TransportMode::countIn);
    transportKeys[1]->setActive (mode == TransportMode::playing);
    transportKeys[2]->setActive (false);
    transportKeys[3]->setActive (false);
    transportKeys[4]->setActive (mode == TransportMode::stopped && ! paused);
    transportKeys[5]->setActive (paused && mode == TransportMode::stopped);

    // Mechanical counter -> bar / beat display.
    int bar = 1, beat = 1;
    if (mode == TransportMode::countIn)
    {
        const int beatsLeft = juce::jmax (1, static_cast<int> (engine.getCountInBeatsRemaining()));
        bar = beatsLeft > kBeatsPerBar ? 1 : 2;
        beat = kBeatsPerBar - ((beatsLeft - 1) % kBeatsPerBar);
    }
    else
    {
        const double ppq = position * bpmValue / 60.0;
        bar = static_cast<int> (std::floor (ppq / 4.0)) + 1;
        beat = static_cast<int> (std::floor (std::fmod (ppq, 4.0))) + 1;
    }
    counter->setBarAndBeat (bar, beat);

    tapeDisplay->refresh();

    juce::ignoreUnused (sr);
}

void MainPanel::refreshMasterControls()
{
    tempoKnob->setValue (juce::jlimit (40.0, 240.0, engine.getBpm()), juce::dontSendNotification);

    const float trimGain = engine.getMasterTrim();
    const double trimDb = trimGain <= 0.0001f
                              ? -20.0
                              : juce::jlimit (-20.0, 12.0,
                                              static_cast<double> (juce::Decibels::gainToDecibels (trimGain)));
    trimKnob->setValue (trimDb, juce::dontSendNotification);

    clickSwitch->setOn (engine.isClickEnabled());
    masterFader->setGain (engine.getMasterGain());
    masterLadder->setLevels (engine.getMasterMeterL(), engine.getMasterMeterR());
}

void MainPanel::refreshFromEngine()
{
    // ---- Project header state ---------------------------------------------------------
    const auto upperName = engine.getProjectName().toUpperCase();
    const bool hasFolder = engine.hasProjectFolder();
    juce::String sub;
    if (hasFolder)
    {
        const auto& folder = engine.getProjectFolder();
        sub = "FOLDER  " + folder.getFileName() + juce::String::fromUTF8 ("   \xC2\xB7   ") + folder.getParentDirectory().getFullPathName();
    }
    else
    {
        sub = juce::String::fromUTF8 ("UNSAVED  \xC2\xB7  PRESS SAVE TO CREATE A PROJECT FOLDER");
    }
    const bool dirtyNow = engine.isDirty() || ! hasFolder;

    if (upperName != projectTitle || sub != projectSubtitle || dirtyNow != projectDirty || hasFolder != projectHasFolder)
    {
        projectTitle = upperName;
        projectSubtitle = sub;
        projectDirty = dirtyNow;
        projectHasFolder = hasFolder;
        repaint (plaqueArea().expanded (4));
    }

    // ---- Alert expiry ---------------------------------------------------------------------
    bool footerNeedsRepaint = false;
    if (alertText.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > alertUntilMs)
    {
        alertText.clear();
        alertIsError = false;
        footerNeedsRepaint = true;
    }

    // ---- Plug-in scan state ----------------------------------------------------------------
    const bool scanning = engine.isPluginScanRunning();
    if (scanning && ! lastScanRunning)
    {
        lastScanRunning = true;
        lastScanStatusText.clear();
        setStatusExtra ("SCANNING PLUG-INS");
        setAlert ("SCANNING PLUG-IN LIBRARY...", false, 600000);
    }
    if (scanning)
    {
        const int done = engine.getPluginScanCompletedCount();
        const int total = engine.getPluginScanTotalCount();
        const auto current = engine.getPluginScanCurrentName();
        juce::String status = total > 0
                                  ? "Scanning plug-ins  " + juce::String (done) + " / " + juce::String (total)
                                        + (current.isNotEmpty() ? "  -  " + current : juce::String())
                                  : juce::String ("Scanning standard plug-in folders...");
        if (status != lastScanStatusText)
        {
            lastScanStatusText = status;
            setStatusMessage (status);
        }
    }
    else if (! scanning && lastScanRunning)
    {
        lastScanRunning = false;
        lastScanStatusText.clear();
        setStatusMessage (juce::String::fromUTF8 ("Plug-in library scan complete  \xC2\xB7  ")
                          + juce::String (engine.getAvailablePlugins().size()) + " plug-in(s) available.");
        setStatusExtra (juce::String());
        setAlert (juce::String::fromUTF8 ("LIBRARY SCAN COMPLETE  \xC2\xB7  ")
                  + juce::String (engine.getAvailablePlugins().size()) + " PLUG-INS", false, 3500);
        for (auto& s : strips)
            s->syncFromEngine (true);
    }

    buildTransportData();

    for (int t = 0; t < kNumTracks; ++t)
    {
        strips[static_cast<std::size_t> (t)]->syncFromEngine (false);
        vuMeters[static_cast<std::size_t> (t)]->setLevel (engine.getTrackMeter (t));
    }

    refreshMasterControls();

    const int inputsNow = engine.getInputChannelCount();
    if (inputsNow != lastInputChannels)
    {
        lastInputChannels = inputsNow;
        footerNeedsRepaint = true;
    }

    const double t = engine.getTransportSeconds();
    const int modeNow = static_cast<int> (engine.getTransportMode());
    if (std::abs (t - lastTransportSeconds) > 0.0005 || modeNow != lastTransportMode)
    {
        lastTransportSeconds = t;
        lastTransportMode = modeNow;
    }

    if (footerNeedsRepaint)
        repaint (footerArea());
}

void MainPanel::syncControlsFromEngine()
{
    paused = false;
    tempoKnob->setValue (juce::jlimit (40.0, 240.0, engine.getBpm()), juce::dontSendNotification);

    const float trimGain = engine.getMasterTrim();
    const double trimDb = trimGain <= 0.0001f
                              ? -20.0
                              : juce::jlimit (-20.0, 12.0,
                                              static_cast<double> (juce::Decibels::gainToDecibels (trimGain)));
    trimKnob->setValue (trimDb, juce::dontSendNotification);
    clickSwitch->setOn (engine.isClickEnabled());
    masterFader->setGain (engine.getMasterGain());

    for (auto& s : strips)
        s->syncFromEngine (true);

    refreshFromEngine();
}

void MainPanel::setStatusMessage (const juce::String& message, bool isError)
{
    if (message == statusMessage && isError == statusIsError)
        return;
    statusMessage = message;
    statusIsError = isError;
    repaint (footerArea());
}

void MainPanel::setAlert (const juce::String& message, bool isError, int durationMs)
{
    alertText = message;
    alertIsError = isError;
    alertUntilMs = juce::Time::getMillisecondCounterHiRes() + static_cast<double> (durationMs);
    repaint (footerArea());
}

//==============================================================================
// Right-click menus
//==============================================================================
void MainPanel::openRackForTrack (int track)
{
    if (onOpenPluginBrowser == nullptr || ! juce::isPositiveAndBelow (track, kNumTracks))
        return;
    int slot = trackSlotId (track, 0);
    for (int i = 0; i < kInsertSlots; ++i)
    {
        const int id = trackSlotId (track, i);
        if (! engine.getSlotInfo (id).hasPlugin)
        {
            slot = id;
            break;
        }
    }
    onOpenPluginBrowser (slot);
}

void MainPanel::setMasterTempo (double bpm)
{
    bpm = juce::jlimit (40.0, 240.0, bpm);
    engine.setBpm (bpm);
    tempoKnob->setValue (bpm, juce::dontSendNotification);
    setStatusMessage ("Tempo set to " + formatBpmKnob (bpm) + " - count-in and plug-ins follow it.");
}

void MainPanel::openSlotEditorOrBrowser (int slotId)
{
    const auto info = engine.getSlotInfo (slotId);
    if (info.loaded)
    {
        if (onOpenPluginEditor)
            onOpenPluginEditor (slotId);
    }
    else if (onOpenPluginBrowser)
    {
        onOpenPluginBrowser (slotId);
    }
}

void MainPanel::showTrackMenu (int track, juce::Component* target)
{
    if (! juce::isPositiveAndBelow (track, kNumTracks))
        return;

    const juce::Component::SafePointer<MainPanel> safe (this);
    const auto mode = engine.getTrackMode (track);
    MenuState state;

    state.menu.addSectionHeader ("TRACK " + juce::String (track + 1) + " OPTIONS");

    // ---- MODE -------------------------------------------------------------------------
    {
        juce::PopupMenu sub;
        state.add (sub, "AUDIO", [safe, track]
        {
            if (safe == nullptr) return;
            safe->engine.setTrackMode (track, TrackMode::audio);
            safe->syncControlsFromEngine();
            safe->setStatusMessage ("Track " + juce::String (track + 1) + " switched to AUDIO.");
        }, true, mode == TrackMode::audio);
        state.add (sub, "MIDI", [safe, track]
        {
            if (safe == nullptr) return;
            safe->engine.setTrackMode (track, TrackMode::midi);
            safe->syncControlsFromEngine();
            safe->setStatusMessage ("Track " + juce::String (track + 1) + " switched to MIDI.");
        }, true, mode == TrackMode::midi);
        state.menu.addSubMenu ("MODE", sub);
    }

    // ---- MIDI channel -------------------------------------------------------------------
    {
        juce::PopupMenu sub;
        const int current = engine.getTrackMidiChannel (track);
        state.add (sub, "OMNI (ALL CHANNELS)", [safe, track]
        {
            if (safe == nullptr) return;
            safe->engine.setTrackMidiChannel (track, 0);
            safe->syncControlsFromEngine();
            safe->setStatusMessage ("Track " + juce::String (track + 1) + " MIDI input: OMNI.");
        }, true, current == 0);
        for (int ch = 1; ch <= 16; ++ch)
        {
            state.add (sub, "MIDI CHANNEL " + juce::String (ch), [safe, track, ch]
            {
                if (safe == nullptr) return;
                safe->engine.setTrackMidiChannel (track, ch);
                safe->syncControlsFromEngine();
                safe->setStatusMessage ("Track " + juce::String (track + 1) + " MIDI input: channel " + juce::String (ch) + ".");
            }, mode == TrackMode::midi, current == ch);
        }
        state.menu.addSubMenu ("MIDI CHANNEL", sub, mode == TrackMode::midi);
    }

    // ---- Audio input routing -------------------------------------------------------------
    {
        juce::PopupMenu sub;
        const auto current = engine.getTrackInputRouting (track);
        for (int r = 0; r < 4; ++r)
        {
            const auto routing = static_cast<InputRouting> (r);
            const bool available = engine.isRoutingAvailable (track, routing);
            juce::String text = routingName (routing);
            if (routing == InputRouting::bounce)
                text += " - RECORDS THE PLAYING MIX";
            if (! available)
                text += "  (NEEDS 2-INPUT INTERFACE)";
            state.add (sub, text, [safe, track, routing]
            {
                if (safe == nullptr) return;
                if (! safe->engine.isRoutingAvailable (track, routing))
                {
                    safe->setStatusMessage ("That input needs a two-input audio interface. Choose one in SETTINGS.", true);
                    return;
                }
                safe->engine.setTrackInputRouting (track, routing);
                safe->syncControlsFromEngine();
                safe->setStatusMessage ("Track " + juce::String (track + 1) + " input: " + routingName (routing) + ".");
            }, available, current == routing);
        }
        state.menu.addSubMenu ("INPUT ROUTING", sub, mode == TrackMode::audio);
    }

    state.menu.addSeparator();

    // ---- ARM / MUTE -----------------------------------------------------------------------
    const bool armedNow = engine.isTrackArmed (track);
    state.add (state.menu, armedNow ? "DISARM TRACK" : "ARM TRACK", [safe, track]
    {
        if (safe == nullptr) return;
        safe->engine.setTrackArmed (track, ! safe->engine.isTrackArmed (track));
        safe->syncControlsFromEngine();
    }, true, armedNow);
    const bool mutedNow = engine.isTrackMuted (track);
    state.add (state.menu, "MUTE TRACK", [safe, track]
    {
        if (safe == nullptr) return;
        safe->engine.setTrackMuted (track, ! safe->engine.isTrackMuted (track));
        safe->syncControlsFromEngine();
    }, true, mutedNow);

    state.menu.addSeparator();

    // ---- Inserts --------------------------------------------------------------------------
    {
        juce::PopupMenu inserts;
        for (int i = 0; i < kInsertSlots; ++i)
        {
            const int slotId = trackSlotId (track, i);
            const auto info = engine.getSlotInfo (slotId);
            juce::PopupMenu slotMenu;
            state.add (slotMenu, "LOAD / CHANGE...", [safe, slotId]
            {
                if (safe != nullptr && safe->onOpenPluginBrowser)
                    safe->onOpenPluginBrowser (slotId);
            });
            state.add (slotMenu, "OPEN EDITOR", [safe, slotId]
            {
                if (safe != nullptr && safe->onOpenPluginEditor)
                    safe->onOpenPluginEditor (slotId);
            }, info.loaded);
            state.add (slotMenu, info.bypassed ? "UNBYPASS" : "BYPASS", [safe, slotId]
            {
                if (safe == nullptr) return;
                safe->engine.toggleBypass (slotId);
                safe->syncControlsFromEngine();
            }, info.hasPlugin);
            state.add (slotMenu, "REMOVE", [safe, slotId]
            {
                if (safe == nullptr) return;
                safe->engine.removePluginAt (slotId);
                safe->syncControlsFromEngine();
            }, info.hasPlugin);
            inserts.addSubMenu (slotMenuLabel (i, info), slotMenu);
        }
        state.menu.addSubMenu ("INSERTS", inserts);
    }
    state.add (state.menu, "OPEN PLUG-IN RACK...", [safe, track]
    {
        if (safe != nullptr)
            safe->openRackForTrack (track);
    });

    state.menu.addSeparator();

    const bool hasTake = engine.getAudioClip (track) != nullptr || engine.getMidiClip (track) != nullptr;
    state.add (state.menu, "CLEAR TRACK...", [safe, track]
    {
        if (safe != nullptr && safe->onClearTrack)
            safe->onClearTrack (track);
    }, hasTake);

    state.run (target != nullptr ? target : strips[static_cast<std::size_t> (track)].get());
}

void MainPanel::showMasterMenu (juce::Component* target)
{
    const juce::Component::SafePointer<MainPanel> safe (this);
    MenuState state;

    state.menu.addSectionHeader ("MASTER OPTIONS");

    // ---- Master inserts ---------------------------------------------------------------------
    {
        juce::PopupMenu inserts;
        for (int i = 0; i < kInsertSlots; ++i)
        {
            const int slotId = masterSlotId (i);
            const auto info = engine.getSlotInfo (slotId);
            juce::PopupMenu slotMenu;
            state.add (slotMenu, "LOAD / CHANGE...", [safe, slotId]
            {
                if (safe != nullptr && safe->onOpenPluginBrowser)
                    safe->onOpenPluginBrowser (slotId);
            });
            state.add (slotMenu, "OPEN EDITOR", [safe, slotId]
            {
                if (safe != nullptr && safe->onOpenPluginEditor)
                    safe->onOpenPluginEditor (slotId);
            }, info.loaded);
            state.add (slotMenu, info.bypassed ? "UNBYPASS" : "BYPASS", [safe, slotId]
            {
                if (safe == nullptr) return;
                safe->engine.toggleBypass (slotId);
                safe->syncControlsFromEngine();
            }, info.hasPlugin);
            state.add (slotMenu, "REMOVE", [safe, slotId]
            {
                if (safe == nullptr) return;
                safe->engine.removePluginAt (slotId);
                safe->syncControlsFromEngine();
            }, info.hasPlugin);
            inserts.addSubMenu (slotMenuLabel (i, info), slotMenu);
        }
        state.menu.addSubMenu ("MASTER INSERTS", inserts);
    }
    state.add (state.menu, "OPEN PLUG-IN RACK...", [safe]
    {
        if (safe != nullptr && safe->onOpenPluginBrowser)
            safe->onOpenPluginBrowser (masterSlotId (0));
    });

    state.menu.addSeparator();

    // ---- Tempo --------------------------------------------------------------------------------
    {
        juce::PopupMenu tempos;
        const double current = engine.getBpm();
        const double presets[] { 70.0, 80.0, 90.0, 100.0, 110.0, 120.0, 128.0, 140.0, 160.0, 180.0 };
        for (double v : presets)
        {
            state.add (tempos, juce::String (static_cast<int> (v)) + " BPM", [safe, v]
            {
                if (safe != nullptr)
                    safe->setMasterTempo (v);
            }, true, std::abs (current - v) < 0.5);
        }
        state.menu.addSubMenu ("TEMPO", tempos);
    }

    state.add (state.menu, "TEMPO DOWN 1 BPM", [safe]
    {
        if (safe != nullptr)
            safe->setMasterTempo (safe->engine.getBpm() - 1.0);
    });
    state.add (state.menu, "TEMPO UP 1 BPM", [safe]
    {
        if (safe != nullptr)
            safe->setMasterTempo (safe->engine.getBpm() + 1.0);
    });

    state.menu.addSeparator();

    const bool clickNow = engine.isClickEnabled();
    state.add (state.menu, "COUNT-IN CLICK", [safe]
    {
        if (safe == nullptr) return;
        safe->engine.setClickEnabled (! safe->engine.isClickEnabled());
        safe->syncControlsFromEngine();
        safe->setStatusMessage (safe->engine.isClickEnabled() ? "Count-in click enabled."
                                                              : "Count-in click muted (the two-bar pre-roll still runs).");
    }, true, clickNow);

    state.add (state.menu, "RESET TRIM TO 0 dB", [safe]
    {
        if (safe == nullptr) return;
        safe->engine.setMasterTrim (1.0f);
        safe->syncControlsFromEngine();
        safe->setStatusMessage ("Master trim reset to 0 dB.");
    });

    state.menu.addSeparator();

    state.add (state.menu, "CLEAR ALL TRACKS...", [safe]
    {
        if (safe != nullptr && safe->onClearTrack)
            safe->onClearTrack (-1);
    }, engine.hasAnyContent());

    state.run (target != nullptr ? target : tapeDisplay.get());
}

//==============================================================================
void MainPanel::paint (juce::Graphics& g)
{
    // The supplied device picture is the complete skin background.
    if (backgroundCache.isValid())
        g.drawImage (backgroundCache, 0, 0, getWidth(), getHeight(),
                     0, 0, backgroundCache.getWidth(), backgroundCache.getHeight());
    else
        g.fillAll (juce::Colour (0xff171614));

    // A soft darkening in the header and footer keeps the white silkscreen legible.
    {
        juce::ColourGradient headerShade (juce::Colours::black.withAlpha (0.42f), 0.0f, 0.0f,
                                          juce::Colours::black.withAlpha (0.0f), 0.0f, 88.0f, false);
        g.setGradientFill (headerShade);
        g.fillRect (headerArea());
    }

    paintHeader (g);
    paintFooter (g);
}

void MainPanel::paintHeader (juce::Graphics& g)
{
    // ---- Product name and description ------------------------------------------------
    {
        const auto titleFont = theme::font (34.0f, 2, 0.02f);
        g.setFont (titleFont);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawText ("LeMagneto", 24, 11, 240, 38, juce::Justification::centredLeft, false);

        const float width = juce::GlyphArrangement::getStringWidth (titleFont, "LeMagneto");
        juce::ColourGradient warm (juce::Colour (0xffffd58a), 22.0f, 10.0f,
                                   juce::Colour (0xffe9a23b), 22.0f + width, 48.0f, false);
        g.setGradientFill (warm);
        g.drawText ("LeMagneto", 22, 9, 240, 38, juce::Justification::centredLeft, false);

        drawSilkText (g, "4 TRACK STEREO HOME STUDIO", { 24.0f, 46.0f, 260.0f, 14.0f }, 10.0f,
                      creamDim, juce::Justification::centredLeft, 0.30f, true);
    }

    // ---- Project plaque ----------------------------------------------------------------
    {
        const auto plaque = plaqueArea();
        drawRecessedWell (g, plaque.toFloat(), 5.0f);

        const juce::Rectangle<int> inner = plaque.reduced (14, 5);

        g.setFont (theme::font (8.5f, 2, 0.18f));
        g.setColour (amber.withAlpha (0.92f));
        g.drawText ("PROJECT", inner.getX(), inner.getY() + 1, 52, 11, juce::Justification::centredLeft, false);

        g.setFont (theme::font (20.0f, 2, 0.025f));
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawText (projectTitle, inner.getX() + 54, inner.getY(), inner.getWidth() - 132, 24,
                    juce::Justification::centredLeft, true);
        g.setColour (creamBright);
        g.drawText (projectTitle, inner.getX() + 54, inner.getY() - 1, inner.getWidth() - 132, 24,
                    juce::Justification::centredLeft, true);

        g.setFont (theme::font (10.0f, 1, 0.03f));
        g.setColour (projectHasFolder ? vfdMint.withAlpha (0.74f) : creamFaint);
        g.drawText (projectSubtitle, inner.getX() + 54, inner.getY() + 23, inner.getWidth() - 132, 15,
                    juce::Justification::centredLeft, true);

        // Dirty / saved lamp.
        const juce::Rectangle<float> lamp (static_cast<float> (plaque.getRight() - 25), static_cast<float> (plaque.getY() + 11), 8.0f, 8.0f);
        drawLed (g, lamp, projectDirty ? recordRed : meterGreen, true, 1.0f);
        g.setFont (theme::font (8.5f, 2, 0.12f));
        g.setColour (projectDirty ? recordRed.brighter (0.25f) : creamDim);
        g.drawText (projectDirty ? "MODIFIED" : "SAVED", plaque.getRight() - 86, plaque.getY() + 23, 64, 13,
                    juce::Justification::centredRight, false);
    }
}

void MainPanel::paintFooter (juce::Graphics& g)
{
    const auto area = footerArea();

    // Darken the lower band of the skin so the status text and logo read cleanly.
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillRect (area);
    g.setColour (amber.withAlpha (0.22f));
    g.drawHorizontalLine (area.getY(), 0.0f, static_cast<float> (getWidth()));

    // ---- Status line ------------------------------------------------------------------------
    const int line1Y = area.getY() + 9;
    const juce::Rectangle<float> lamp (22.0f, static_cast<float> (line1Y + 4), 8.0f, 8.0f);
    const auto lampColour = statusIsError ? recordRed : (engine.isPluginScanRunning() ? amber : meterGreen);
    drawLed (g, lamp, lampColour, true, 0.9f);

    g.setFont (theme::font (12.5f, 1, 0.03f));
    g.setColour (statusIsError ? recordRed.brighter (0.3f) : cream);
    g.drawFittedText (statusMessage, 38, line1Y, 740, 18, juce::Justification::centredLeft, 1);

    // Export progress bar or a transient status tag on the right.
    if (exportProgress >= 0.0f)
    {
        const juce::Rectangle<float> bar (826.0f, static_cast<float> (line1Y + 3), 150.0f, 10.0f);
        drawRecessedWell (g, bar, 3.0f);
        g.setColour (amber);
        g.fillRoundedRectangle (bar.reduced (2.0f).withWidth (juce::jmax (4.0f, (bar.getWidth() - 4.0f) * juce::jlimit (0.0f, 1.0f, exportProgress))), 2.0f);
        g.setFont (theme::font (10.5f, 2, 0.08f));
        g.setColour (creamBright);
        g.drawText ("EXPORTING  " + juce::String (static_cast<int> (std::round (juce::jlimit (0.0f, 1.0f, exportProgress) * 100.0f))) + "%",
                    984, line1Y, 84, 18, juce::Justification::centredRight, false);
    }
    else if (statusExtra.isNotEmpty())
    {
        g.setFont (theme::font (10.5f, 2, 0.12f));
        g.setColour (amber);
        g.drawText (statusExtra, 800, line1Y, 268, 18, juce::Justification::centredRight, true);
    }

    // ---- Alert or keyboard hints -------------------------------------------------------------
    const int line2Y = area.getY() + 30;
    const bool alertActive = alertText.isNotEmpty();
    g.setFont (theme::font (10.8f, 2, 0.10f));
    g.setColour (alertActive ? (alertIsError ? recordRed.brighter (0.3f) : amber) : creamFaint.withAlpha (0.9f));
    g.drawText (alertActive ? alertText
                            : juce::String (juce::String::fromUTF8 ("SPACE PLAY/PAUSE   \xC2\xB7   R RECORD   \xC2\xB7   HOME RTZ   \xC2\xB7   RIGHT-CLICK ANY STRIP FOR OPTIONS")),
                  38, line2Y, 1030, 15, juce::Justification::centredLeft, true);

    // ---- Device / engine line --------------------------------------------------------------------
    {
        juce::String device = engine.getAudioDeviceDescription().toUpperCase();
        if (device.isEmpty())
            device = "NO AUDIO DEVICE";
        juce::String midi = engine.getMidiStatusText().toUpperCase();
        if (midi.isEmpty())
            midi = "NO MIDI INPUT";
        const juce::String line = "AUDIO: " + device + juce::String::fromUTF8 ("   \xC2\xB7   MIDI: ") + midi
                                + "   " + juce::String::fromUTF8 ("\xC2\xB7   ") + juce::String (engine.getSampleRate() / 1000.0, 1)
                                + " kHz   " + juce::String::fromUTF8 ("\xC2\xB7   ") + juce::String (engine.getInputChannelCount()) + " IN"
                                + juce::String::fromUTF8 ("   \xC2\xB7   24-BIT WAV EXPORT   \xC2\xB7   2-BAR COUNT-IN");
        g.setFont (theme::font (9.5f, 1, 0.05f));
        g.setColour (creamFaint);
        g.drawFittedText (line, 38, line2Y + 17, 1030, 14, juce::Justification::centredLeft, 1);
    }

    // ---- oncTom logo, bottom-right corner of the background ------------------------------------------
    if (logoImage.isValid())
    {
        const juce::Rectangle<float> logoRect (1240.0f, 662.0f, 86.0f, 86.0f);
        g.drawImage (logoImage, logoRect, juce::RectanglePlacement::centred, false);
    }

    juce::ignoreUnused (formatPeakDb);
}
} // namespace lemagneto

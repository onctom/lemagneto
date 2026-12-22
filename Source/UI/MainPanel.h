#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Engine/AudioEngine.h"
#include "Theme.h"
#include "Widgets.h"
#include "LeMagnetoAssets.h"

#include <array>
#include <memory>

namespace lemagneto
{
class TrackStrip;
class SkinButton;

/**
    The complete LeMagneto control surface drawn over the vintage four-track skin
    at a fixed 1344 x 756 logical size. MainComponent scales the panel to fit the
    window. All controls talk to the AudioEngine directly; refreshFromEngine() is
    cheap enough to run at 30 Hz.
*/
class MainPanel final : public juce::Component
{
public:
    static constexpr int kCanvasWidth  = 1344;
    static constexpr int kCanvasHeight = 756;

    explicit MainPanel (AudioEngine& engineToUse);
    ~MainPanel() override;

    // Actions that need windows or file choosers are routed to MainComponent.
    std::function<void()> onNewProject;
    std::function<void()> onOpenProject;
    std::function<void()> onSaveProject;
    std::function<void()> onExportMix;
    std::function<void()> onOpenSettings;
    std::function<void (int)> onOpenPluginBrowser;
    std::function<void (int)> onOpenPluginEditor;
    /** Track edit actions routed to MainComponent for confirmation. track == -1 means all tracks. */
    std::function<void (int)> onClearTrack;

    /** Called at timer rate: meters, read-outs, slot states, tape display, counter. */
    void refreshFromEngine();
    /** Called after project loads / resets: pulls every control from the engine. */
    void syncControlsFromEngine();

    void setStatusMessage (const juce::String& message, bool isError = false);
    void setAlert (const juce::String& message, bool isError = false, int durationMs = 3500);
    void setStatusExtra (const juce::String& message) { statusExtra = message; repaint (footerArea()); }

    void paint (juce::Graphics&) override;
    void resized() override;

    /** For the preview renderer / mixdown: choose the export progress shown in the footer. */
    void setExportProgress (float progress) { exportProgress = progress; repaint (footerArea()); }

    /** Keyboard shortcut entry point for the REC key. */
    void triggerRecord() { handleRecordButton(); }
    /** Keyboard shortcut entry point for REW / FF (delta in seconds). */
    void triggerWind (double deltaSeconds) { handleWind (deltaSeconds); }
    /** Space / PLAY / PAUSE: starts playback or pauses in place, keeping the tape position. */
    void togglePlayPause();

private:
    friend class TrackStrip;

    juce::Rectangle<int> headerArea() const { return { 0, 0, kCanvasWidth, 88 }; }
    juce::Rectangle<int> footerArea() const { return { 0, 662, kCanvasWidth, 94 }; }
    juce::Rectangle<int> plaqueArea() const { return { 236, 16, 610, 46 }; }

    void buildTransportData();
    void handleRecordButton();
    void handlePlayButton();
    void handlePauseButton();
    void handleWind (double deltaSeconds);
    void refreshMasterControls();
    void paintHeader (juce::Graphics&);
    void paintFooter (juce::Graphics&);

    void showTrackMenu (int track, juce::Component* target);
    void showMasterMenu (juce::Component* target);
    void openRackForTrack (int track);
    void setMasterTempo (double bpm);
    void openSlotEditorOrBrowser (int slotId);

    AudioEngine& engine;
    juce::Component::SafePointer<MainPanel> self { this };

    // Background skin and brand logo.
    juce::Image backgroundCache;
    juce::Image logoImage;

    // Header
    std::unique_ptr<SkinButton> newButton, openButton, saveButton, exportButton, pluginsButton, settingsButton;
    juce::String projectTitle;
    juce::String projectSubtitle;
    bool projectDirty = false;
    bool projectHasFolder = false;

    // Track strips and their VU meters (the meters live outside the strips in the skin).
    std::array<std::unique_ptr<TrackStrip>, kNumTracks> strips;
    std::array<std::unique_ptr<VuMeter3D>, kNumTracks> vuMeters;

    // Master strip controls
    std::unique_ptr<LabeledKnob3D> tempoKnob;
    std::unique_ptr<Rocker3D> clickSwitch;
    std::unique_ptr<LabeledKnob3D> trimKnob;
    std::unique_ptr<Fader3D> masterFader;
    std::unique_ptr<MasterLedLadder> masterLadder;

    // Recorder bay: cassette display, counter and the six transport keys.
    std::unique_ptr<TapeDisplay> tapeDisplay;
    std::unique_ptr<CounterDisplay3D> counter;
    std::array<std::unique_ptr<TransportKey3D>, 6> transportKeys;
    bool paused = false;

    // Footer / status
    juce::String alertText;
    bool alertIsError = false;
    double alertUntilMs = 0.0;
    juce::String statusMessage { "Ready. Arm a track and press REC, or right-click any strip for options." };
    bool statusIsError = false;
    juce::String statusExtra;
    juce::String lastScanStatusText;
    float exportProgress = -1.0f;

    // Cached state to avoid needless repaints
    bool lastScanRunning = false;
    double lastTransportSeconds = -1.0;
    int lastInputChannels = -1;
    int lastTransportMode = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};

//==============================================================================
/** One of the four mixer channel strips, laid out over its printed skin strip. */
class TrackStrip final : public juce::Component
{
public:
    TrackStrip (AudioEngine& engineToUse, int trackIndex);
    ~TrackStrip() override;

    std::function<void (int)> onOpenBrowser;
    std::function<void (int)> onOpenEditor;
    std::function<void (int)> onOpenMenu;
    std::function<void (const juce::String&, bool)> onNotice;

    /** Pulls every control from the engine. When force is false only changed widgets are touched. */
    void syncFromEngine (bool force);
    /** Timer-rate update: insert pill count and switch states. */
    void refreshDynamic();

    void paint (juce::Graphics&) override;
    void resized() override;

    int getTrackIndex() const noexcept { return track; }

private:
    void rebuildInputTooltip();
    int loadedInsertCount() const;
    void openRack();

    juce::Rectangle<int> headerRect() const { return { 7, 7, 98, 14 }; }
    juce::Rectangle<int> knobRect (int col, int row) const;
    juce::Rectangle<int> rockerRect (int row) const;
    juce::Rectangle<int> modeRect() const;
    juce::Rectangle<int> faderRect() const;

    AudioEngine& engine;
    int track;
    bool syncing = false;
    int lastInputKey = -1;

    std::unique_ptr<LabeledKnob3D> inputKnob;
    std::unique_ptr<LabeledKnob3D> gainKnob;
    std::unique_ptr<LabeledKnob3D> highKnob;
    std::unique_ptr<LabeledKnob3D> lowKnob;
    std::unique_ptr<LabeledKnob3D> panKnob;
    std::unique_ptr<Rocker3D> armSwitch;
    std::unique_ptr<Rocker3D> muteSwitch;
    std::unique_ptr<ModeSwitch3D> modeSwitch;
    std::unique_ptr<Fader3D> fader;
    std::unique_ptr<InsertPill> insertPill;

    // Snapshot values for painting the header.
    TrackMode mode = TrackMode::audio;
    bool armed = false;
    bool muted = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrackStrip)
};
} // namespace lemagneto

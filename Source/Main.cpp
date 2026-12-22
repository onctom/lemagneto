#include <juce_gui_extra/juce_gui_extra.h>

#include "MainComponent.h"

namespace
{
class LeMagnetoMainWindow final : public juce::DocumentWindow
{
public:
    LeMagnetoMainWindow()
        : juce::DocumentWindow (juce::String::fromUTF8 ("LeMagneto  \xC2\xB7  4 Track Stereo Home Studio"),
                                juce::Colour (0xff141312),
                                juce::DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar (true);

        auto* content = new lemagneto::MainComponent();
        content->setSize (lemagneto::MainPanel::kCanvasWidth, lemagneto::MainPanel::kCanvasHeight);
        setContentOwned (content, true);

        setResizable (true, true);
        setResizeLimits (750, 450, 2700, 1620);
        if (auto* ratioConstrainer = getConstrainer())
            ratioConstrainer->setFixedAspectRatio (static_cast<double> (lemagneto::MainPanel::kCanvasWidth)
                                               / static_cast<double> (lemagneto::MainPanel::kCanvasHeight));

        // Fit comfortably on the primary display.
        int width = lemagneto::MainPanel::kCanvasWidth;
        int height = lemagneto::MainPanel::kCanvasHeight;

        if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        {
            const auto userArea = display->userBounds.toNearestInt();
            const double fitW = static_cast<double> (userArea.getWidth() - 60) / static_cast<double> (width);
            const double fitH = static_cast<double> (userArea.getHeight() - 90) / static_cast<double> (height);
            const double fit = juce::jmin (1.0, juce::jmin (fitW, fitH));
            if (fit < 1.0)
            {
                width = juce::jmax (750, static_cast<int> (std::floor (static_cast<double> (width) * fit)));
                height = juce::jmax (450, static_cast<int> (std::floor (static_cast<double> (height) * fit)));
            }
        }

        centreWithSize (width, height);
        setVisible (true);

        juce::Component::SafePointer<lemagneto::MainComponent> safeContent (content);
        juce::MessageManager::callAsync ([safeContent]
                                         {
                                             if (safeContent != nullptr)
                                                 safeContent->grabKeyboardFocus();
                                         });
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LeMagnetoMainWindow)
};
} // namespace

//==============================================================================
class LeMagnetoApplication final : public juce::JUCEApplication
{
public:
    LeMagnetoApplication() = default;

    const juce::String getApplicationName() override    { return "LeMagneto"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override          { return true; }

    void initialise (const juce::String&) override
    {
        mainWindow = std::make_unique<LeMagnetoMainWindow>();
    }

    void shutdown() override
    {
        mainWindow = nullptr;
    }

    void systemRequestedQuit() override
    {
        quit();
    }

    void anotherInstanceStarted (const juce::String&) override
    {
    }

private:
    std::unique_ptr<LeMagnetoMainWindow> mainWindow;
};

START_JUCE_APPLICATION (LeMagnetoApplication)

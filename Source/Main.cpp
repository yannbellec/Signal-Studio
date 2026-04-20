/*
  ==============================================================================

    This file contains the basic startup code for a JUCE application.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MainComponent.h"
#include "Tools/ModernLookAndFeel.h"
#include "DebugLog.h"

//==============================================================================
class SignalStudioApplication  : public juce::JUCEApplication
{
public:
    //==============================================================================
    SignalStudioApplication() {}

    const juce::String getApplicationName() override       { return ProjectInfo::projectName; }
    const juce::String getApplicationVersion() override    { return ProjectInfo::versionString; }
    bool moreThanOneInstanceAllowed() override             { return true; }

    //==============================================================================
    void initialise (const juce::String& commandLine) override
    {
        defaultLookAndFeel = std::make_unique<ModernLookAndFeel>();
        juce::Desktop::getInstance().setDefaultLookAndFeel (defaultLookAndFeel.get());

        tooltipWindow = std::make_unique<juce::TooltipWindow>();
        tooltipWindow->addToDesktop (0);

        mainWindow.reset (new MainWindow (getApplicationName()));
    }

    void shutdown() override
    {
        tooltipWindow = nullptr;
        juce::Desktop::getInstance().setDefaultLookAndFeel (nullptr);
        mainWindow = nullptr;
        defaultLookAndFeel = nullptr;
    }

    //==============================================================================
    void systemRequestedQuit() override
    {
        // This is called when the app is being asked to quit: you can ignore this
        // request and let the app carry on running, or call quit() to allow the app to close.
        quit();
    }

    void anotherInstanceStarted (const juce::String& commandLine) override
    {
        // When another instance of the app is launched while this one is running,
        // this method is invoked, and the commandLine parameter tells you what
        // the other instance's command-line arguments were.
    }

    //==============================================================================
    /** Pendant le chargement : affiche uniquement back.png (pas de fenêtre freezée). */
    class SplashComponent : public juce::Component
    {
    public:
        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colour (0xff1a1a1e));
            juce::Image bg = juce::ImageCache::getFromMemory (BinaryData::back_png, BinaryData::back_pngSize);
            if (bg.isValid())
            {
                auto r = getLocalBounds().toFloat();
                float w = r.getWidth() * 0.35f;
                float h = (float) bg.getHeight() * (w / (float) bg.getWidth());
                g.drawImageWithin (bg,
                                  (int) ((r.getWidth() - w) * 0.5f),
                                  (int) ((r.getHeight() - h) * 0.5f),
                                  (int) w, (int) h,
                                  juce::RectanglePlacement::centred);
            }
        }
    };

    //==============================================================================
    //==============================================================================
    // Pas de barre de titre : tout est dans la 1re ligne du contenu (logo, menus, boutons).
    //==============================================================================
    class MainWindow    : public juce::DocumentWindow,
                          public juce::FileDragAndDropTarget
    {
    public:
        MainWindow (juce::String name)
            : DocumentWindow (name,
                              juce::Colour (0xff1a1a1e),  // Fond sombre
                              0)  // Aucun bouton dans la barre titre (tout dans la barre du contenu)
        {
            setUsingNativeTitleBar (false);
            setTitleBarHeight (0);  // Aucune première barre

            setContentOwned (new SplashComponent(), true);
            setVisible (true);

            auto iconData = BinaryData::log_png;
            int iconSize = BinaryData::log_pngSize;
            auto icon = juce::ImageFileFormat::loadFrom (iconData, iconSize);
            if (icon.isValid())
                setIcon (icon);  // Icône du logiciel = log.png

           #if JUCE_IOS || JUCE_ANDROID
            setFullScreen (true);
           #else
            setResizable (true, true);
            setFullScreen (false);
           #endif

            juce::MessageManager::callAsync ([this]()
            {
                auto* mainContent = new MainComponent();
                setContentOwned (mainContent, true);
                // Pas de setMenuBarComponent : la barre de menus est dans MainComponent.
                setMenuBar (nullptr, 0);  // Hauteur 0 pour que le contenu commence juste sous la barre titre (60px).
            });
        }

        void resized() override
        {
            DocumentWindow::resized();
        }

        void closeButtonPressed() override
        {
            // This is called when the user tries to close this window. Here, we'll just
            // ask the app to quit when this happens, but you can change this to do
            // whatever you need.
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

        bool isInterestedInFileDrag (const juce::StringArray& files) override
        {
            return files.size() > 0;
        }

        void filesDropped (const juce::StringArray& files, int, int) override
        {
            DBG_TO_FILE ("[FileDrop] MainWindow::filesDropped (secours fenêtre) nb=" << files.size());
            if (auto* mc = dynamic_cast<MainComponent*> (getContentComponent()))
                mc->importDroppedPaths (files);
        }

        /* Note: Be careful if you override any DocumentWindow methods - the base
           class uses a lot of them, so by overriding you might break its functionality.
           It's best to do all your work in your content component instead, but if
           you really have to override any DocumentWindow methods, make sure your
           subclass also calls the superclass's method.
        */

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

private:
    std::unique_ptr<ModernLookAndFeel> defaultLookAndFeel;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    std::unique_ptr<MainWindow> mainWindow;
};

//==============================================================================
// This macro generates the main() routine that launches the app.
START_JUCE_APPLICATION (SignalStudioApplication)

#include "KnobWindow.h"

namespace
{
[[nodiscard]] juce::WebBrowserComponent::Options makeKnobWebBrowserOptions()
{
    juce::WebBrowserComponent::Options opts;
#if JUCE_WINDOWS && JUCE_USE_WIN_WEBVIEW2
    opts = opts.withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
               .withWinWebView2Options (
                   juce::WebBrowserComponent::Options::WinWebView2{}.withBackgroundColour (juce::Colours::darkgrey));
#endif
    return opts.withAppleWkWebViewOptions (
               juce::WebBrowserComponent::Options::AppleWkWebView{}.withAllowAccessToEnclosingDirectory (true))
        .withNativeIntegrationEnabled (true);
}

/** index.html + knobs.js + sprites : bundle Resources/JSAudioKnobs (copié au build), aucune requête réseau.
    Plusieurs chemins peuvent exister (bundle vs copie dans l’arborescence du dépôt) : on prend le fichier
    le plus récemment modifié pour que les changements dans Resources/ s’appliquent sans rebuild obligatoire. */
[[nodiscard]] juce::File findJsAudioKnobGalleryIndexHtml()
{
    juce::Array<juce::File> candidates;

    auto addIf = [&candidates] (const juce::File& f)
    {
        if (! f.existsAsFile())
            return;
        for (const auto& e : candidates)
            if (e == f)
                return;
        candidates.add (f);
    };

#if JUCE_MAC
    {
        const juce::File app (juce::File::getSpecialLocation (juce::File::currentApplicationFile));
        const juce::File index (app.getChildFile ("Contents")
                                    .getChildFile ("Resources")
                                    .getChildFile ("JSAudioKnobs")
                                    .getChildFile ("index.html"));
        addIf (index);
    }
#endif
    juce::File dir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    for (int i = 0; i < 24; ++i)
    {
        addIf (dir.getChildFile ("Resources").getChildFile ("JSAudioKnobs").getChildFile ("index.html"));
        addIf (dir.getChildFile ("JSAudioKnobs").getChildFile ("index.html"));
        dir = dir.getParentDirectory();
        if (! dir.exists())
            break;
    }

    juce::File best;
    juce::int64 bestMs = -1;
    for (const auto& f : candidates)
    {
        const juce::int64 ms = f.getLastModificationTime().toMilliseconds();
        if (ms > bestMs)
        {
            bestMs = ms;
            best = f;
        }
    }
    return best;
}
} // namespace

//==============================================================================
KnobWindow::Content::Content()
    : browser (makeKnobWebBrowserOptions())
{
    addAndMakeVisible (browser);
}

void KnobWindow::Content::resized()
{
    browser.setBounds (getLocalBounds());
}

//==============================================================================
KnobWindow::KnobWindow()
    : DocumentWindow ("KNOB", juce::Colours::darkgrey, DocumentWindow::allButtons)
{
    setUsingNativeTitleBar (false);
    setAlwaysOnTop (false);
    setWantsKeyboardFocus (false);
    setContentNonOwned (&content_, false);
    setResizable (true, true);
    setResizeLimits (640, 480, 2200, 1600);

    const juce::File indexHtml = findJsAudioKnobGalleryIndexHtml();
    if (indexHtml.existsAsFile())
    {
        juce::URL page (indexHtml);
        page = page.withParameter ("_k", juce::String (indexHtml.getLastModificationTime().toMilliseconds()));
        content_.browser.goToURL (page.toString (true));
    }
    else
        juce::Logger::writeToLog ("KNOB: Resources/JSAudioKnobs/index.html introuvable (relancez un build CMake).");

    centreWithSize (980, 720);
    setVisible (true);
    toBack();
    setMinimised (false);
}

KnobWindow::~KnobWindow()
{
    content_.browser.goToURL ("about:blank");
}

void KnobWindow::closeButtonPressed()
{
    if (onClose != nullptr)
        onClose();
}

void KnobWindow::minimiseButtonPressed()
{
    setMinimised (true);
}

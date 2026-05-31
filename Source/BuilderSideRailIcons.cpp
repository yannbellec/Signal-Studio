#include "BuilderSideRailIcons.h"
#include "BinaryData.h"

namespace
{
using Kind = BuilderSideRail::IconKind;

std::unique_ptr<juce::Drawable> loadSvg (const char* svg)
{
    if (auto xml = juce::parseXML (svg))
        if (auto d = juce::Drawable::createFromSVG (*xml))
            return d;
    return nullptr;
}

void tintDrawable (juce::Drawable& drawable, juce::Colour colour)
{
    drawable.replaceColour (juce::Colours::white, colour);
    drawable.replaceColour (juce::Colour (0xff000000), colour);
    drawable.replaceColour (juce::Colours::black, colour);
}

const char* svgForKind (Kind kind)
{
    // Lucide icons (MIT): white stroke, tinted at draw time.
    static constexpr const char* kNeuralSignal =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><path d="M3 12h2"/><path d="M19 12h2"/><circle cx="5" cy="12" r="1.25" fill="#FFFFFF" stroke="none"/><circle cx="19" cy="12" r="1.25" fill="#FFFFFF" stroke="none"/><path d="M7 12c1.2-2.5 2.2-2.5 3.2 0s2 2.5 3.2 0 2.2-2.5 3.2 0"/></svg>)";
    static constexpr const char* kWorkflow =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><rect width="8" height="8" x="3" y="3" rx="2"/><path d="M7 11v4a2 2 0 0 0 2 2h4"/><rect width="8" height="8" x="13" y="13" rx="2"/></svg>)";
    static constexpr const char* kPlayingCard =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><rect x="5" y="2.5" width="14" height="19" rx="2.2"/><path d="M8.5 6.5h.01"/><path d="M15.5 17.5h.01"/><path d="M12 16.2c-2.1-1.35-3.4-2.75-3.4-4.55a2.05 2.05 0 0 1 3.4-1.45 2.05 2.05 0 0 1 3.4 1.45c0 1.8-1.3 3.2-3.4 4.55z"/></svg>)";
    static constexpr const char* kLayoutGrid =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><rect width="7" height="7" x="3" y="3" rx="1"/><rect width="7" height="7" x="14" y="3" rx="1"/><rect width="7" height="7" x="14" y="14" rx="1"/><rect width="7" height="7" x="3" y="14" rx="1"/></svg>)";
    static constexpr const char* kGitBranch =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><line x1="6" x2="6" y1="3" y2="15"/><circle cx="18" cy="6" r="3"/><circle cx="6" cy="18" r="3"/><path d="M18 9a9 9 0 0 1-9 9"/></svg>)";
    static constexpr const char* kNetwork =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><rect x="16" y="16" width="6" height="6" rx="1"/><rect x="2" y="16" width="6" height="6" rx="1"/><rect x="9" y="2" width="6" height="6" rx="1"/><path d="M5 16v-3a1 1 0 0 1 1-1h12a1 1 0 0 1 1 1v3"/><path d="M12 12V8"/></svg>)";
    static constexpr const char* kStar =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><polygon points="12 2 15.09 8.26 22 9.27 17 14.14 18.18 21.02 12 17.77 5.82 21.02 7 14.14 2 9.27 8.91 8.26 12 2"/></svg>)";
    static constexpr const char* kLayers =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><path d="m12.83 2.18 8.49 4.52a1 1 0 0 1 0 1.74L12.83 12.6a2 2 0 0 1-1.66 0L2.68 8.44a1 1 0 0 1 0-1.74l8.49-4.52a2 2 0 0 1 1.66 0Z"/><path d="m22 12.65-8.97 4.7a2 2 0 0 1-1.94 0L2 12.65"/><path d="m22 17.65-8.97 4.7a2 2 0 0 1-1.94 0L2 17.65"/></svg>)";
    static constexpr const char* kCircleHelp =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="10"/><path d="M9.09 9a3 3 0 0 1 5.83 1c0 2-3 3-3 3"/><path d="M12 17h.01"/></svg>)";
    static constexpr const char* kTerminal =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><polyline points="4 17 10 11 4 5"/><line x1="12" x2="20" y1="19" y2="19"/></svg>)";
    static constexpr const char* kKeyboard =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><path d="M10 8h.01"/><path d="M12 12h.01"/><path d="M14 8h.01"/><path d="M16 12h.01"/><path d="M18 8h.01"/><path d="M6 8h.01"/><path d="M7 16h10"/><path d="M8 12h.01"/><rect width="20" height="16" x="2" y="4" rx="2"/></svg>)";
    static constexpr const char* kSettings =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><path d="M12.22 2h-.44a2 2 0 0 0-2 2v.18a2 2 0 0 1-1 1.73l-.43.25a2 2 0 0 1-2 0l-.15-.08a2 2 0 0 0-2.73.73l-.22.38a2 2 0 0 0 .73 2.73l.15.1a2 2 0 0 1 1 1.72v.51a2 2 0 0 1-1 1.74l-.15.09a2 2 0 0 0-.73 2.73l.22.38a2 2 0 0 0 2.73.73l.15-.08a2 2 0 0 1 2 0l.43.25a2 2 0 0 1 1 1.73V20a2 2 0 0 0 2 2h.44a2 2 0 0 0 2-2v-.18a2 2 0 0 1 1-1.73l.43-.25a2 2 0 0 1 2 0l.15.08a2 2 0 0 0 2.73-.73l.22-.39a2 2 0 0 0-.73-2.73l-.15-.08a2 2 0 0 1-1-1.74v-.5a2 2 0 0 1 1-1.74l.15-.09a2 2 0 0 0 .73-2.73l-.22-.38a2 2 0 0 0-2.73-.73l-.15.08a2 2 0 0 1-2 0l-.43-.25a2 2 0 0 1-1-1.73V4a2 2 0 0 0-2-2z"/><circle cx="12" cy="12" r="3"/></svg>)";
    static constexpr const char* kBoxes =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><path d="M21 8a2 2 0 0 0-1-1.73l-7-4a2 2 0 0 0-2 0l-7 4A2 2 0 0 0 3 8v8a2 2 0 0 0 1 1.73l7 4a2 2 0 0 0 2 0l7-4A2 2 0 0 0 21 16Z"/><path d="m3.3 7 8.7 5 8.7-5"/><path d="M12 22V12"/></svg>)";
    static constexpr const char* kDatabase =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.25" stroke-linecap="round" stroke-linejoin="round"><ellipse cx="12" cy="5" rx="9" ry="3"/><path d="M3 5v14c0 1.66 4.03 3 9 3s9-1.34 9-3V5"/><path d="M3 12c0 1.66 4.03 3 9 3s9-1.34 9-3"/></svg>)";

    switch (kind)
    {
        case Kind::files:     return kNeuralSignal;
        case Kind::carte:     return kPlayingCard;
        case Kind::models:    return kBoxes;
        case Kind::workflows: return kGitBranch;
        case Kind::datasets:  return kDatabase;
        case Kind::nodesMap:  return kNetwork;
        case Kind::favorite:  return kStar;
        case Kind::templates: return kLayers;
        case Kind::help:      return kCircleHelp;
        case Kind::console:   return kTerminal;
        case Kind::shortcuts: return kKeyboard;
        case Kind::settings:  return kSettings;
        default:              return kWorkflow;
    }
}

struct IconCache
{
    std::array<std::unique_ptr<juce::Drawable>, 13> drawables;
    bool loaded = false;

    void ensureLoaded()
    {
        if (loaded)
            return;
        loaded = true;
        const Kind kinds[] = {
            Kind::files, Kind::carte, Kind::models, Kind::workflows, Kind::datasets, Kind::nodesMap,
            Kind::favorite, Kind::templates, Kind::help, Kind::console, Kind::shortcuts, Kind::settings,
            Kind::custom
        };
        for (size_t i = 0; i < std::size (kinds); ++i)
            drawables[i] = loadSvg (svgForKind (kinds[i]));
    }

    const juce::Drawable* get (Kind kind)
    {
        ensureLoaded();
        const Kind keys[] = {
            Kind::files, Kind::carte, Kind::models, Kind::workflows, Kind::datasets, Kind::nodesMap,
            Kind::favorite, Kind::templates, Kind::help, Kind::console, Kind::shortcuts, Kind::settings,
            Kind::custom
        };
        for (size_t i = 0; i < std::size (keys); ++i)
            if (keys[i] == kind)
                return drawables[i].get();
        return drawables[0].get();
    }
};

IconCache& cache()
{
    static IconCache c;
    return c;
}

void drawLogo (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    auto img = juce::ImageCache::getFromMemory (BinaryData::log_png, BinaryData::log_pngSize);
    if (! img.isValid())
        return;
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.62f;
    auto r = bounds.withSizeKeepingCentre (size, size);
    g.setOpacity (0.92f);
    g.drawImageWithin (img, (int) r.getX(), (int) r.getY(), (int) r.getWidth(), (int) r.getHeight(),
                       juce::RectanglePlacement::centred);
    g.setOpacity (1.0f);
}
} // namespace

namespace BuilderSideRailIcons
{
void draw (juce::Graphics& g, Kind kind, juce::Rectangle<float> bounds, juce::Colour colour)
{
    if (bounds.isEmpty())
        return;

    if (kind == Kind::logo)
    {
        drawLogo (g, bounds);
        return;
    }

    if (const auto* src = cache().get (kind))
    {
        if (auto copy = src->createCopy())
        {
            tintDrawable (*copy, colour);
            const float shrink = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.18f;
            copy->drawWithin (g, bounds.reduced (shrink), juce::RectanglePlacement::centred, 1.0f);
            return;
        }
    }

    g.setColour (colour);
    g.drawEllipse (bounds.reduced (bounds.getWidth() * 0.22f), 1.15f);
}
} // namespace BuilderSideRailIcons

#include "BuilderLibraryModalIcons.h"

namespace
{
using Kind = BuilderLibraryModalIcons::Kind;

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
    static constexpr const char* kSearch =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><circle cx="11" cy="11" r="8"/><path d="m21 21-4.35-4.35"/></svg>)";
    static constexpr const char* kFolderPlus =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M12 10v6"/><path d="M9 13h6"/><path d="M20 20a2 2 0 0 0 2-2V8a2 2 0 0 0-2-2h-7.9a2 2 0 0 1-1.69-.9L9.6 3.9A2 2 0 0 0 7.93 3H4a2 2 0 0 0-2 2v13a2 2 0 0 0 2 2Z"/></svg>)";
    static constexpr const char* kPlus =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12h14"/><path d="M12 5v14"/></svg>)";
    static constexpr const char* kPanelLeft =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><rect width="18" height="18" x="3" y="3" rx="2"/><path d="M9 3v18"/></svg>)";
    static constexpr const char* kClose =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M18 6 6 18"/><path d="m6 6 12 12"/></svg>)";
    static constexpr const char* kList =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M3 12h.01"/><path d="M3 18h.01"/><path d="M3 6h.01"/><path d="M8 12h13"/><path d="M8 18h13"/><path d="M8 6h13"/></svg>)";
    static constexpr const char* kFolderInput =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M2 9V5a2 2 0 0 1 2-2h3.9a2 2 0 0 1 1.69.9l1.48 1.48A2 2 0 0 0 12.1 7H20a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2v-1"/><path d="M2 13h10"/><path d="m9 16 3-3-3-3"/></svg>)";
    static constexpr const char* kSliders =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><line x1="21" x2="14" y1="4" y2="4"/><line x1="10" x2="3" y1="4" y2="4"/><line x1="21" x2="12" y1="12" y2="12"/><line x1="8" x2="3" y1="12" y2="12"/><line x1="21" x2="16" y1="20" y2="20"/><line x1="12" x2="3" y1="20" y2="20"/><line x1="14" x2="14" y1="2" y2="6"/><line x1="8" x2="8" y1="10" y2="14"/><line x1="16" x2="16" y1="18" y2="22"/></svg>)";
    static constexpr const char* kActivity =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M22 12h-2.48a2 2 0 0 0-1.93 1.46l-2.35 8.36a2 2 0 0 1-3.88 0L9.24 2.18a2 2 0 0 0-3.88 0l-2.35 8.36A2 2 0 0 1 1.49 12H1"/></svg>)";
    static constexpr const char* kWaves =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M2 10v3"/><path d="M6 6v11"/><path d="M10 3v18"/><path d="M14 8v7"/><path d="M18 5v13"/><path d="M22 10v3"/></svg>)";
    static constexpr const char* kBrain =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M12 5a3 3 0 1 0-5.997.125 4 4 0 0 0-2.526 5.77 4 4 0 0 0 .556 6.588A4 4 0 1 0 12 18Z"/><path d="M12 5a3 3 0 1 1 5.997.125 4 4 0 0 1 2.526 5.77 4 4 0 0 1-.556 6.588A4 4 0 1 1 12 18Z"/></svg>)";
    static constexpr const char* kMoon =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#FFFFFF" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3a6 6 0 0 0 9 9 9 9 0 1 1-9-9Z"/></svg>)";

    switch (kind)
    {
        case Kind::search:       return kSearch;
        case Kind::folderPlus:   return kFolderPlus;
        case Kind::plus:         return kPlus;
        case Kind::panelLeft:    return kPanelLeft;
        case Kind::closeX:       return kClose;
        case Kind::list:         return kList;
        case Kind::folderInput:  return kFolderInput;
        case Kind::sliders:      return kSliders;
        case Kind::activity:     return kActivity;
        case Kind::waves:        return kWaves;
        case Kind::brain:        return kBrain;
        case Kind::moon:         return kMoon;
        default:                 return kSearch;
    }
}

struct IconCache
{
    static constexpr int kCount = 12;
    std::array<std::unique_ptr<juce::Drawable>, kCount> drawables;
    bool loaded = false;

    void ensureLoaded()
    {
        if (loaded)
            return;
        loaded = true;
        for (int i = 0; i < kCount; ++i)
            drawables[(size_t) i] = loadSvg (svgForKind (static_cast<Kind> (i)));
    }

    const juce::Drawable* get (Kind kind)
    {
        ensureLoaded();
        const int idx = (int) kind;
        if (idx >= 0 && idx < kCount)
            return drawables[(size_t) idx].get();
        return drawables[0].get();
    }
};

IconCache& cache()
{
    static IconCache c;
    return c;
}
} // namespace

namespace BuilderLibraryModalIcons
{
void draw (juce::Graphics& g, Kind kind, juce::Rectangle<float> bounds, juce::Colour colour)
{
    if (bounds.isEmpty())
        return;

    if (const auto* src = cache().get (kind))
    {
        if (auto copy = src->createCopy())
        {
            tintDrawable (*copy, colour);
            const float pad = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.14f;
            copy->drawWithin (g, bounds.reduced (pad), juce::RectanglePlacement::centred, 1.0f);
            return;
        }
    }
}
} // namespace BuilderLibraryModalIcons

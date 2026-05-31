#pragma once

#include "Map2DWindow.h"

//==============================================================================
/** Outil TOPOMAP : même rendu topographique que 2D MAP, instance et cycle de vie indépendants. */
class TopomapWindow : public Map2DWindow
{
public:
    explicit TopomapWindow(const juce::String& name, Recording* recording = nullptr);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TopomapWindow)
};

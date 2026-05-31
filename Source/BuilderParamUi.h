#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <functional>

namespace BuilderParamUi
{
constexpr int kStepperArrowWidth = 18;
constexpr int kDropdownChevronWidth = 22;

juce::Rectangle<int> paramStepperPrevBounds (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> paramStepperNextBounds (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> paramDropdownChevronBounds (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> paramStepperValueBounds (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> paramDropdownValueBounds (const BuilderGraph::Node& node, int paramIndex);

/** Stepper: prev/next arrow zones only. Dropdown: full control opens menu. */
BuilderGraph::NotchParamHitResult classifyParamControlHit (const BuilderGraph::Node& node,
                                                             int paramIndex,
                                                             juce::Point<int> p,
                                                             bool isDropdown);

/** Paint helpers (BuilderPipelinePaint). */
void drawStepperArrows (juce::Graphics& g,
                        const BuilderGraph::Node& node,
                        int paramIndex,
                        juce::Colour arrowColour);
void drawDropdownChevron (juce::Graphics& g,
                          const BuilderGraph::Node& node,
                          int paramIndex,
                          juce::Colour colour);

/** Assign hit when control contains p; returns true if a hit was recorded. */
bool tryAssignParamControlHit (BuilderGraph::NotchParamHitResult& result,
                               const BuilderGraph::Node& node,
                               int paramIndex,
                               juce::Point<int> p,
                               bool isDropdown);

/** Canvas content coords -> global screen rect for PopupMenu anchoring. */
juce::Rectangle<int> paramControlScreenArea (const juce::Component& canvasContent,
                                              const BuilderGraph::Node& node,
                                              int paramIndex);

void showPopupMenuForNodeParam (juce::Component& canvasContent,
                                const BuilderGraph::Node& node,
                                int paramIndex,
                                juce::PopupMenu& menu,
                                std::function<void (int result)> onResult);

void showIndexedChoiceMenu (juce::Component& canvasContent,
                            const BuilderGraph::Node& node,
                            int paramIndex,
                            const juce::StringArray& choices,
                            int currentIndex,
                            std::function<void (int choiceIndex)> onPick);

/** True if a popup menu was shown for this param (ML/SVM/reject/monitor/tool). */
bool showCardParamDropdownMenu (juce::Component& canvasContent,
                                BuilderGraph& graph,
                                int nodeId,
                                int paramIndex);
} // namespace BuilderParamUi

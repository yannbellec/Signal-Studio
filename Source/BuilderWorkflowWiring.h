#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

/** Default Model Library workflow wiring with link validation (no silent setNode* failures). */
namespace BuilderWorkflowWiring
{
/** Split defaults used by library workflows (20% test, shuffled). */
void configureDefaultSplitNode (BuilderGraph& graph, int splitId);

/** Fit <- model spec; DATA/TGT from split; Predict <- fit, DATA from split X te (port 1). */
bool wireSupervisedSplitPredictChain (BuilderGraph& graph,
                                      int fitId,
                                      int modelSpecId,
                                      int splitId,
                                      int predictId,
                                      juce::StringArray* errors = nullptr);

/** Split -> Scaler (X tr) -> Fit; Predict from Scaler X te (port 1); y train from Split. */
bool wireSupervisedScalerSplitPredictChain (BuilderGraph& graph,
                                            int fitId,
                                            int modelSpecId,
                                            int splitId,
                                            int scalerId,
                                            int predictId,
                                            juce::StringArray* errors = nullptr);

void wireEvalMonitorsFromSplitTruth (BuilderGraph& graph,
                                     int predictId,
                                     int splitId,
                                     int cmId,
                                     int reportId,
                                     int rocId,
                                     int predPort = 0,
                                     int truthTestPort = 1);

juce::String formatWiringErrors (const juce::StringArray& errors);
} // namespace BuilderWorkflowWiring

#pragma once

#include "BuilderGraph.h"
#include "BuilderEventsStemRenderer.h"

/** Events stem plot monitor (MNE plot_events style). */
struct BuilderGraphEventsStem
{
    static bool isEventsStemMonitorToolNode (const BuilderGraph::Node& node);

    static BuilderEventsStemRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
    static void syncEventsStemMonitorNodeState (BuilderGraph::Node& node);
};

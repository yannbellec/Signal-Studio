#pragma once

#include "BuilderGraph.h"

/** Sync declarative card identity onto graph nodes. */
namespace CardGraphSync
{
void ensureNodeCardId (BuilderGraph::Node& node);
void syncAllNodes (BuilderGraph& graph);
}

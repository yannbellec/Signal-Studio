#include "CardGraphSync.h"
#include "BuilderGraphMl.h"
#include "CardRegistry.h"

namespace CardGraphSync
{
void ensureNodeCardId (BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return;
    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();
    const juce::String resolved = reg.resolveCardIdForNode (node);
    if (resolved.isNotEmpty())
        node.cardId = resolved;
    if (BuilderGraphMl::isMlPipelineNode (node))
        BuilderGraphMl::syncNodeState (node);
}

void syncAllNodes (BuilderGraph& graph)
{
    for (const auto& n : graph.getNodes())
        if (auto* live = graph.findNode (n.id))
            ensureNodeCardId (*live);
}
} // namespace CardGraphSync

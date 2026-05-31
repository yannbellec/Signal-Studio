#include "BuilderCardWebEditorHost.h"
#include "BuilderCardRenderer.h"
#include "CardRegistry.h"

void BuilderCardWebEditorHost::syncLayout (BuilderGraph& graph,
                                           RecordingResolver recordingFor,
                                           std::function<void (int nodeId)> onParamsChanged)
{
    onParamsChanged_ = std::move (onParamsChanged);

    juce::Array<int> activeIds;
    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();

    for (const auto& node : graph.getNodes())
    {
        if (node.collapsed || ! BuilderCardRenderer::nodeUsesWebViewEditor (node))
            continue;

        const auto* manifest = reg.resolveForNode (node);
        if (manifest == nullptr || ! manifest->editorUi.isWebView())
            continue;

        activeIds.add (node.id);

        auto it = editors_.find (node.id);
        if (it == editors_.end())
        {
            auto editor = std::make_unique<BuilderCardWebEditor>();
            editor->onParamsChanged = [this] (const int nodeId)
            {
                if (onParamsChanged_)
                    onParamsChanged_ (nodeId);
            };
            editor->bind (&graph, node.id, *manifest);
            addAndMakeVisible (*editor);
            editors_.emplace (node.id, std::move (editor));
            it = editors_.find (node.id);
        }

        const auto* rec = recordingFor ? recordingFor (node) : nullptr;
        const auto bounds = BuilderGraph::paramBodyBounds (node, rec);
        it->second->setBounds (bounds);
        it->second->setVisible (true);
        it->second->toFront (false);
    }

    for (auto it = editors_.begin(); it != editors_.end();)
    {
        if (! activeIds.contains (it->first))
        {
            removeChildComponent (it->second.get());
            it = editors_.erase (it);
        }
        else
        {
            ++it;
        }
    }
}

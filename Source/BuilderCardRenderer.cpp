#include "BuilderCardRenderer.h"
#include "BuilderGraphMl.h"
#include "BuilderParamUi.h"
#include "CardParamStore.h"
#include <optional>

namespace BuilderCardRenderer
{
const CardManifest* manifestForNode (const BuilderGraph::Node& node)
{
    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();
    return reg.resolveForNode (node);
}

bool nodeUsesLegacyParamEditor (const BuilderGraph::Node& node)
{
    // Label Extractor still uses the dedicated C++ editor (dynamic class rows,
    // add/remove, cutoff dropdown). Manifest `text_list` is not wired to canvas yet.
    if (BuilderGraphMl::cardKind (node) == BuilderGraphMl::CardKind::labelExtractor)
        return true;
    const auto* m = manifestForNode (node);
    return m != nullptr && (m->legacyStep.equalsIgnoreCase ("label_extractor")
                            || m->legacyFilterType.equalsIgnoreCase ("MlLabelExtractor"));
}

bool nodeUsesManifestParams (const BuilderGraph::Node& node)
{
    if (nodeUsesLegacyParamEditor (node) || nodeUsesWebViewEditor (node))
        return false;
    const auto* m = manifestForNode (node);
    return m != nullptr && ! m->params().isEmpty();
}

bool nodeUsesWebViewEditor (const BuilderGraph::Node& node)
{
    const auto* m = manifestForNode (node);
    return m != nullptr && m->editorUi.isWebView() && ! m->params().isEmpty();
}

bool nodeUsesJuceGenericEditor (const BuilderGraph::Node& node)
{
    return nodeUsesManifestParams (node) && ! nodeUsesWebViewEditor (node);
}

int webViewPanelHeight (const BuilderGraph::Node& node)
{
    const auto* m = manifestForNode (node);
    if (m == nullptr)
        return 180;
    return m->editorUi.panelHeightPx;
}

namespace
{
juce::String boolDisplayValue (const juce::var& value)
{
    return (bool) value ? "On" : "Off";
}

bool parseBoolValue (const juce::var& value)
{
    if (value.isBool())
        return (bool) value;
    const auto s = value.toString().trim().toLowerCase();
    return s == "1" || s == "true" || s == "on" || s == "yes";
}

std::optional<juce::var> manifestParamDefForKey (const BuilderGraph::Node& node, const juce::String& paramKey)
{
    const auto* m = manifestForNode (node);
    if (m == nullptr || paramKey.isEmpty())
        return std::nullopt;

    const auto def = m->paramDefByKey (paramKey);
    if (def.isObject())
        return def;
    return std::nullopt;
}

std::optional<ParamRow> paramRowAt (const BuilderGraph::Node& node, const int paramIndex)
{
    const auto rows = paramRowsForNode (node);
    if (paramIndex < 0 || paramIndex >= (int) rows.size())
        return std::nullopt;
    return rows[(size_t) paramIndex];
}
} // namespace

std::vector<ParamRow> paramRowsForNode (const BuilderGraph::Node& node)
{
    std::vector<ParamRow> rows;
    const auto* m = manifestForNode (node);
    if (m == nullptr || nodeUsesWebViewEditor (node))
        return rows;

    const auto values = CardParamStore::mergedParamsObject (node, *m);
    for (const auto& p : m->params())
    {
        if (! p.isObject())
            continue;
        ParamRow row;
        row.paramKey = p.getProperty ("key", juce::String()).toString();
        row.label = p.getProperty ("label", row.paramKey).toString();
        row.widget = p.getProperty ("widget", "text").toString();
        row.value = paramDisplayValue (node, row.paramKey, p);
        if (row.widget.equalsIgnoreCase ("bool"))
            row.value = boolDisplayValue (CardParamStore::getParam (node, *m, row.paramKey));
        else if (row.value.isEmpty() && values.isObject())
            row.value = values.getProperty (row.paramKey, p.getProperty ("default", juce::String())).toString();
        rows.push_back (std::move (row));
    }
    return rows;
}

bool manifestParamIsToggle (const ParamRow& row)
{
    return row.widget.equalsIgnoreCase ("bool");
}

bool manifestParamIsDropdown (const ParamRow& row)
{
    return row.widget.equalsIgnoreCase ("enum");
}

bool manifestParamValueIsOn (const ParamRow& row)
{
    return row.value.equalsIgnoreCase ("On") || row.value.equalsIgnoreCase ("true") || row.value == "1";
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (! nodeUsesManifestParams (node))
        return 0;
    return (int) paramRowsForNode (node).size();
}

bool paramIsToggle (const BuilderGraph::Node& node, const int paramIndex)
{
    const auto row = paramRowAt (node, paramIndex);
    return row.has_value() && row->widget.equalsIgnoreCase ("bool");
}

bool paramIsDropdown (const BuilderGraph::Node& node, const int paramIndex)
{
    const auto row = paramRowAt (node, paramIndex);
    return row.has_value() && row->widget.equalsIgnoreCase ("enum");
}

bool paramIsSlider (const BuilderGraph::Node& node, const int paramIndex)
{
    const auto row = paramRowAt (node, paramIndex);
    return row.has_value()
           && (row->widget.equalsIgnoreCase ("slider") || row->widget.equalsIgnoreCase ("float"));
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsToggle (node, paramIndex))
        return {};
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    constexpr int trackW = 36;
    constexpr int trackH = 16;
    const int w = juce::jmin (trackW, control.getWidth());
    const int h = juce::jmin (trackH, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    juce::ignoreUnused (next);
    const auto row = paramRowAt (node, paramIndex);
    const auto def = row.has_value() ? manifestParamDefForKey (node, row->paramKey) : std::nullopt;
    const auto* m = manifestForNode (node);
    if (! row.has_value() || ! def.has_value() || m == nullptr)
        return;

    if (row->widget.equalsIgnoreCase ("bool"))
    {
        const auto current = CardParamStore::getParam (node, *m, row->paramKey);
        CardParamStore::setParam (node, *m, row->paramKey, ! parseBoolValue (current));
        return;
    }

    if (row->widget.equalsIgnoreCase ("enum"))
    {
        const auto* opts = def->getProperty ("options", juce::var()).getArray();
        if (opts == nullptr || opts->isEmpty())
            return;
        const juce::String current = CardParamStore::getParam (node, *m, row->paramKey).toString();
        int idx = 0;
        for (int i = 0; i < opts->size(); ++i)
        {
            if (opts->getReference (i).toString().equalsIgnoreCase (current))
            {
                idx = i;
                break;
            }
        }
        idx = next ? (idx + 1) % opts->size() : (idx + opts->size() - 1) % opts->size();
        CardParamStore::setParam (node, *m, row->paramKey, opts->getReference (idx));
    }
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed || ! nodeUsesManifestParams (node))
        return result;

    for (int i = 0; i < paramRowCount (node); ++i)
    {
        if (paramIsToggle (node, i))
        {
            if (BuilderGraph::paramControlBounds (node, i).contains (p))
            {
                result.paramIndex = i;
                result.kind = BuilderGraph::NotchParamHitKind::toggle;
                return result;
            }
            continue;
        }
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, paramIsDropdown (node, i)))
            return result;
    }
    return result;
}

bool manifestDropdownChoices (const BuilderGraph::Node& node,
                              const int paramIndex,
                              juce::StringArray& choices,
                              int& current)
{
    const auto row = paramRowAt (node, paramIndex);
    const auto def = row.has_value() ? manifestParamDefForKey (node, row->paramKey) : std::nullopt;
    const auto* m = manifestForNode (node);
    if (! row.has_value() || ! def.has_value() || m == nullptr || ! row->widget.equalsIgnoreCase ("enum"))
        return false;

    const auto* opts = def->getProperty ("options", juce::var()).getArray();
    if (opts == nullptr || opts->isEmpty())
        return false;

    for (const auto& o : *opts)
        choices.add (o.toString());

    const juce::String currentValue = CardParamStore::getParam (node, *m, row->paramKey).toString();
    current = 0;
    for (int i = 0; i < choices.size(); ++i)
    {
        if (choices[i].equalsIgnoreCase (currentValue))
        {
            current = i;
            break;
        }
    }
    return true;
}

void applyManifestDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    const auto row = paramRowAt (node, paramIndex);
    const auto def = row.has_value() ? manifestParamDefForKey (node, row->paramKey) : std::nullopt;
    const auto* m = manifestForNode (node);
    if (! row.has_value() || ! def.has_value() || m == nullptr)
        return;

    const auto* opts = def->getProperty ("options", juce::var()).getArray();
    if (opts == nullptr || opts->isEmpty())
        return;

    const int idx = juce::jlimit (0, opts->size() - 1, choiceIndex);
    CardParamStore::setParam (node, *m, row->paramKey, opts->getReference (idx));
}

juce::String paramDisplayValue (const BuilderGraph::Node& node, const juce::String& paramKey, const juce::var& paramDef)
{
    const auto* m = manifestForNode (node);
    if (m != nullptr)
    {
        const auto v = CardParamStore::getParam (node, *m, paramKey);
        if (! v.isVoid() && ! v.isUndefined())
            return v.toString();
    }
    return paramDef.getProperty ("default", juce::String()).toString();
}

void setNodeParamFromString (BuilderGraph::Node& node, const juce::String& paramKey, const juce::String& text)
{
    const auto* m = manifestForNode (node);
    if (m != nullptr)
    {
        juce::ignoreUnused (CardParamStore::setParam (node, *m, paramKey, text.trim()));
        return;
    }

    juce::DynamicObject::Ptr obj (new juce::DynamicObject());
    if (node.paramsJson.isNotEmpty() && node.paramsJson != "{}")
    {
        const auto parsed = juce::JSON::parse (node.paramsJson);
        if (parsed.isObject())
            for (const auto& prop : parsed.getDynamicObject()->getProperties())
                obj->setProperty (prop.name, prop.value);
    }
    obj->setProperty (paramKey, text.trim());
    node.paramsJson = juce::JSON::toString (juce::var (obj.get()), false);
}

juce::uint32 portColourArgb (const juce::String& portType)
{
    if (portType == "data_in" || portType == "data_out" || portType == "test_data_in")
        return BuilderGraphMl::dataWireColour().getARGB();
    if (portType == "target_in" || portType == "target_out" || portType == "pred_in" || portType == "truth_in")
        return BuilderGraphMl::targetWireColour().getARGB();
    if (portType == "hist_in")
        return (juce::uint32) 0xff60a8e8;
    if (portType == "graph_in" || portType == "graph_out")
        return (juce::uint32) 0xffe88840;
    if (portType == "spikes_in" || portType == "spikes_out")
        return (juce::uint32) 0xff50ff90;
    if (portType == "domain_target_data_in")
        return (juce::uint32) 0xff48d8d0;
    if (portType == "synthetic_data_in")
        return (juce::uint32) 0xffc878ff;
    if (portType == "model_in" || portType == "model_out")
        return (juce::uint32) 0xffe8c040;
    return (juce::uint32) 0xff808080;
}
} // namespace BuilderCardRenderer

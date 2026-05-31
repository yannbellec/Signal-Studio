#include "EventMapper.h"
#include <algorithm>
#include <map>

namespace EventMapper
{
namespace
{
bool markerMatchesCode (const juce::String& markerText,
                        const juce::String& code,
                        const bool brainVisionTrim)
{
    const juce::String m = markerText.trim();
    const juce::String c = code.trim();
    if (m.isEmpty() || c.isEmpty())
        return false;
    if (m.equalsIgnoreCase (c))
        return true;

    if (! brainVisionTrim)
        return false;

    const int sp = m.lastIndexOfChar (' ');
    if (sp >= 0)
    {
        const juce::String tail = m.substring (sp + 1).trim();
        if (tail.equalsIgnoreCase (c))
            return true;
    }
    return false;
}

juce::StringArray splitCodes (const juce::String& codesCsv)
{
    juce::StringArray parts;
    parts.addTokens (codesCsv, ",", "");
    for (auto& p : parts)
        p = p.trim();
    parts.removeEmptyStrings();
    return parts;
}
} // namespace

juce::String defaultRulesJson()
{
    return "[]";
}

std::vector<Rule> parseRulesJson (const juce::String& json)
{
    std::vector<Rule> rules;
    const juce::var parsed = juce::JSON::parse (json);
    const auto* arr = parsed.getArray();
    if (arr == nullptr)
        return rules;

    for (const auto& item : *arr)
    {
        if (! item.isObject())
            continue;
        Rule r;
        r.codesCsv = item.getProperty ("codes", "").toString().trim();
        r.label = item.getProperty ("label", "").toString().trim();
        if (r.codesCsv.isNotEmpty() && r.label.isNotEmpty())
            rules.push_back (std::move (r));
    }
    return rules;
}

juce::String rulesToJson (const std::vector<Rule>& rules)
{
    juce::Array<juce::var> arr;
    for (const auto& r : rules)
    {
        auto* obj = new juce::DynamicObject();
        obj->setProperty ("codes", r.codesCsv);
        obj->setProperty ("label", r.label);
        arr.add (juce::var (obj));
    }
    return juce::JSON::toString (juce::var (arr), false);
}

std::vector<Recording::Marker> applyMapping (const std::vector<Recording::Marker>& in,
                                              const std::vector<Rule>& rules,
                                              const bool keepUnmapped,
                                              const bool brainVisionTrim)
{
    std::vector<Recording::Marker> out;
    out.reserve (in.size());

    for (const auto& m : in)
    {
        juce::String newLabel;
        for (const auto& rule : rules)
        {
            const auto codes = splitCodes (rule.codesCsv);
            for (const auto& code : codes)
            {
                if (markerMatchesCode (m.text, code, brainVisionTrim))
                {
                    newLabel = rule.label;
                    break;
                }
            }
            if (newLabel.isNotEmpty())
                break;
        }

        if (newLabel.isNotEmpty())
        {
            Recording::Marker mapped = m;
            mapped.text = newLabel;
            out.push_back (std::move (mapped));
        }
        else if (keepUnmapped)
        {
            out.push_back (m);
        }
    }
    return out;
}

juce::String markersToJson (const std::vector<Recording::Marker>& markers)
{
    juce::Array<juce::var> arr;
    for (const auto& m : markers)
    {
        auto* obj = new juce::DynamicObject();
        obj->setProperty ("time", m.time);
        obj->setProperty ("text", m.text);
        arr.add (juce::var (obj));
    }
    return juce::JSON::toString (juce::var (arr), false);
}

std::vector<Recording::Marker> markersFromJson (const juce::String& json)
{
    std::vector<Recording::Marker> out;
    const juce::var parsed = juce::JSON::parse (json);
    const auto* arr = parsed.getArray();
    if (arr == nullptr)
        return out;

    for (const auto& item : *arr)
    {
        if (! item.isObject())
            continue;
        Recording::Marker m;
        m.time = (double) item.getProperty ("time", 0.0);
        m.text = item.getProperty ("text", "").toString();
        out.push_back (std::move (m));
    }
    return out;
}

std::vector<LabelCount> histogramFromMarkers (const std::vector<Recording::Marker>& markers, const int maxBars)
{
    std::map<juce::String, int, std::less<>> counts;
    for (const auto& m : markers)
    {
        juce::String key = m.text.trim();
        if (key.isEmpty())
            key = "?";
        counts[key] += 1;
    }

    std::vector<LabelCount> out;
    out.reserve (counts.size());
    for (const auto& kv : counts)
        out.push_back ({ kv.first, kv.second });

    std::sort (out.begin(), out.end(), [] (const LabelCount& a, const LabelCount& b)
    {
        if (a.count != b.count)
            return a.count > b.count;
        return a.label.compareIgnoreCase (b.label) < 0;
    });

    if (maxBars > 0 && (int) out.size() > maxBars)
        out.resize ((size_t) maxBars);
    return out;
}

} // namespace EventMapper

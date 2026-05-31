#include "BuilderTopoRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include "Tools/TopoEngine.h"
#include <cmath>
#include <limits>

namespace BuilderTopoRenderer
{
bool renderSnapshotTopo (const std::vector<Recording::Channel>& channels,
                         const int widthPx,
                         const int heightPx,
                         juce::Image& outImage)
{
    std::vector<std::pair<float, float>> positions;
    std::vector<bool> includeFlags;
    std::vector<float> values;
    positions.reserve (channels.size());
    includeFlags.reserve (channels.size());
    values.reserve (channels.size());

    for (const auto& ch : channels)
    {
        if (ch.excluded || ! ch.hasPosition
            || ! std::isfinite (ch.positionX) || ! std::isfinite (ch.positionY))
            continue;

        const auto& src = ! ch.samples.empty() ? ch.samples : ch.originalSamples;
        if (src.empty())
            continue;

        double sum = 0.0;
        for (float s : src)
            sum += (double) s;
        const float mean = (float) (sum / (double) src.size());
        if (! std::isfinite (mean))
            continue;

        positions.push_back ({ ch.positionX, ch.positionY });
        includeFlags.push_back (true);
        values.push_back (mean);
    }

    if (positions.size() < 3)
        return false;

    TopoEngine engine;
    engine.setElectrodes (positions, includeFlags);
    engine.setValues (values);
    engine.setMode (false);
    engine.ensureIdwReady();
    juce::Image native;
    if (! engine.render (native))
        return false;

    outImage = BuilderMonitorPlotRender::resampleToSize (native, widthPx, heightPx);
    return outImage.isValid();
}
} // namespace BuilderTopoRenderer

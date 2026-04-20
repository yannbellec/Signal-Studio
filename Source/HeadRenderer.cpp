#include "HeadRenderer.h"
#include "DebugLog.h"

juce::File getHeadMeshFile()
{
    juce::File directFile = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                .getChildFile("Signal Studio")
                                .getChildFile("Resources")
                                .getChildFile("head_mesh.json");

    if (!directFile.existsAsFile())
    {
        juce::Logger::writeToLog("ERREUR CRITIQUE : Le fichier head_mesh.json est introuvable dans "
                                 + directFile.getFullPathName());
    }
    else
    {
        juce::Logger::writeToLog("SUCCÈS : Chargement du maillage depuis " + directFile.getFullPathName());
    }

    return directFile;
}

HeadRenderer::HeadRenderer()
{
    setOpaque(true);
    setMouseCursor(juce::MouseCursor::NormalCursor);
}

bool HeadRenderer::loadMeshFromFile()
{
    const juce::ScopedLock lock(mutex_);

    contours_.clear();

    const juce::File jsonFile = getHeadMeshFile();
    const juce::String absPath = jsonFile.getFullPathName();
    DBG_TO_FILE("HeadRenderer::loadMeshFromFile opening: " << absPath);
    juce::Logger::writeToLog("[HeadRenderer] loadMeshFromFile opening: " + absPath);

    if (!jsonFile.existsAsFile())
    {
        DBG_TO_FILE("HeadRenderer::loadMeshFromFile FAILED: file does not exist: " << absPath);
        juce::Logger::writeToLog("[HeadRenderer] FAILED: file does not exist: " + absPath);
        return false;
    }

    const auto text = jsonFile.loadFileAsString();
    const auto v = juce::JSON::parse(text);
    if (!v.isObject())
    {
        DBG_TO_FILE("HeadRenderer::loadMeshFromFile FAILED: JSON root is not an object: " << absPath);
        juce::Logger::writeToLog("[HeadRenderer] FAILED: JSON root is not an object: " + absPath);
        return false;
    }

    auto* obj = v.getDynamicObject();
    if (obj == nullptr)
    {
        DBG_TO_FILE("HeadRenderer::loadMeshFromFile FAILED: no JSON object: " << absPath);
        juce::Logger::writeToLog("[HeadRenderer] FAILED: no JSON object: " + absPath);
        return false;
    }

    const auto contoursVar = obj->getProperty("contours");
    if (!contoursVar.isArray())
    {
        DBG_TO_FILE("HeadRenderer::loadMeshFromFile FAILED: \"contours\" missing or not array: " << absPath);
        juce::Logger::writeToLog("[HeadRenderer] FAILED: \"contours\" missing or not array: " + absPath);
        return false;
    }

    const auto* arr = contoursVar.getArray();
    if (arr == nullptr)
    {
        DBG_TO_FILE("HeadRenderer::loadMeshFromFile FAILED: contours array is null: " << absPath);
        juce::Logger::writeToLog("[HeadRenderer] FAILED: contours array is null: " + absPath);
        return false;
    }

    contours_.reserve((size_t)arr->size());

    for (const auto& cv : *arr)
    {
        if (!cv.isObject())
            continue;
        auto* cobj = cv.getDynamicObject();
        if (cobj == nullptr)
            continue;

        (void)cobj->getProperty("z_level");

        const auto ptsVar = cobj->getProperty("points");
        if (!ptsVar.isArray())
            continue;

        const auto* ptsArr = ptsVar.getArray();
        if (ptsArr == nullptr || ptsArr->isEmpty())
            continue;

        Contour c;
        c.points.reserve((size_t)ptsArr->size());

        for (const auto& pv : *ptsArr)
        {
            auto* pair = pv.getArray();
            if (pair == nullptr || pair->size() < 2)
                continue;
            const float x = (float)(double)pair->getUnchecked(0);
            const float y = (float)(double)pair->getUnchecked(1);
            c.points.push_back({ x, y });
        }

        if (c.points.size() < 2)
            continue;

        contours_.push_back(std::move(c));
    }

    if (contours_.empty())
    {
        DBG_TO_FILE("HeadRenderer::loadMeshFromFile FAILED: zero contours after parse: " << absPath);
        juce::Logger::writeToLog("[HeadRenderer] FAILED: zero contours after parse: " + absPath);
        return false;
    }

    DBG_TO_FILE("HeadRenderer::loadMeshFromFile OK: " << (int)contours_.size() << " contours (2D), path=" << absPath);
    juce::Logger::writeToLog("[HeadRenderer] OK: " + juce::String((int)contours_.size()) + " contours (2D) | " + absPath);

    repaint();
    return true;
}

void HeadRenderer::setElectrodes(const std::vector<juce::String>& channelNames)
{
    const juce::ScopedLock lock(mutex_);

    electrodes_.clear();
    electrodes_.reserve(channelNames.size());

    auto& reg = ElectrodeRegistry::getInstance();
    for (const auto& raw : channelNames)
    {
        ElectrodeRegistry::ElectrodeCoords c{};
        if (!reg.resolve(raw, c))
            continue;

        const auto canon = reg.canonicalize(raw);
        if (canon.isEmpty())
            continue;

        float xr, yr, zr;
        ElectrodeRegistry::toRenderSpace(c.x3d, c.y3d, c.z3d, xr, yr, zr);

        Electrode e{};
        e.canonical = canon;
        e.label = canon;
        e.coords = c;
        e.xr = xr;
        e.yr = yr;
        e.zr = zr;

        auto it = valuesByCanonical_.find(canon);
        if (it != valuesByCanonical_.end())
        {
            e.hasValue = true;
            e.value = it->second;
        }

        electrodes_.push_back(std::move(e));
    }

    repaint();
}

void HeadRenderer::setElectrodeValues(const std::map<juce::String, float>& values)
{
    const juce::ScopedLock lock(mutex_);
    valuesByCanonical_ = values;

    for (auto& e : electrodes_)
    {
        auto it = valuesByCanonical_.find(e.canonical);
        if (it != valuesByCanonical_.end())
        {
            e.hasValue = true;
            e.value = it->second;
        }
        else
        {
            e.hasValue = false;
            e.value = 0.0f;
        }
    }

    repaint();
}

void HeadRenderer::mouseDown(const juce::MouseEvent& e)
{
    dragging_ = true;
    lastMouse_ = e.position;
}

void HeadRenderer::mouseDrag(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);
    (void)dragging_;
}

void HeadRenderer::mouseUp(const juce::MouseEvent&)
{
    dragging_ = false;
}

juce::Point<float> HeadRenderer::projectWorldPoint(float xJson, float yJson, float /*zJson*/) const
{
    const float w = (float)getWidth();
    const float h = (float)getHeight();
    const float halfW = w * 0.5f;
    const float halfH = h * 0.5f;

    const float screenScale = juce::jmin(w, h) * 0.4f * zoom;

    const float screenX = halfW + xJson * screenScale;
    const float screenY = halfH - yJson * screenScale;
    return { screenX, screenY };
}

juce::Colour HeadRenderer::divergingBlueWhiteRed(float v)
{
    v = juce::jlimit(-1.0f, 1.0f, v);
    if (v < 0.0f)
    {
        const float t = (v + 1.0f);
        return juce::Colour::fromFloatRGBA(t, t, 1.0f, 1.0f);
    }
    const float t = (1.0f - v);
    return juce::Colour::fromFloatRGBA(1.0f, t, t, 1.0f);
}

void HeadRenderer::paint(juce::Graphics& g)
{
    static constexpr juce::uint32 backgroundArgb = 0xff040404;
    g.fillAll(juce::Colour(backgroundArgb));

    std::vector<Contour> contours;
    std::vector<Electrode> els;
    {
        const juce::ScopedLock lock(mutex_);
        contours = contours_;
        els = electrodes_;
    }

    // Ridgeline + masque d’occlusion : désactivés (vue ortho 2D, polylignes seules).

    for (const auto& contour : contours)
    {
        const auto n = contour.points.size();
        if (n < 2)
            continue;

        juce::Path path;
        const auto p0 = projectWorldPoint(contour.points[0][0], contour.points[0][1], 0.0f);
        path.startNewSubPath(p0.x, p0.y);
        for (size_t i = 1; i < n; ++i)
        {
            const auto pi = projectWorldPoint(contour.points[i][0], contour.points[i][1], 0.0f);
            path.lineTo(pi.x, pi.y);
        }

        g.setColour(juce::Colours::white);
        g.strokePath(path, juce::PathStrokeType(1.0f));
    }

    const float r = 5.0f;
    const bool showLabels = (zoom > 1.2f);
    if (showLabels)
        g.setFont(juce::FontOptions(10.0f, juce::Font::plain));

    for (auto& e : els)
    {
        const auto pt = projectWorldPoint(e.xr, e.yr, e.zr);

        juce::Colour col = juce::Colours::white;
        if (e.hasValue)
            col = divergingBlueWhiteRed(e.value);

        g.setColour(col);
        g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);

        if (showLabels)
        {
            g.setColour(juce::Colours::white.withAlpha(0.85f));
            g.drawText(e.label, (int)(pt.x - 30), (int)(pt.y + r + 2), 60, 14, juce::Justification::centred, true);
        }
    }
}

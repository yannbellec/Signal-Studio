#include "MainComponent.h"
#include "DebugLog.h"
#include "Tools/Recording.h" // Explicitly include Recording.h for struct definition
#include "Tools/HDF5Serializer.h"
#include "Tools/PresetManager.h"
#include "Tools/SignalProcessor.h"
#include <highfive/H5File.hpp>
#include <highfive/H5DataSet.hpp>
#include <highfive/H5DataSpace.hpp>
#include <zlib.h>
#include <functional>
#include <cmath>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h> // Required for juce::File and juce::FileOutputStream

juce::FileOutputStream* debugLogStream = nullptr;

namespace {
/** Calcule PSD z-score (μ, σ sur la baseline) et met à jour le content Band B2. Si pas de baseline, vide les données Z. */
void updateBandB2ZScorePsd(Recording* rec, BandB1Window::ContentComponent* content)
{
    if (!rec || !content) return;
    if (!rec->hasPsdBaseline())
    {
        content->setPsdInZ({}, {});
        content->setPsdOutZ({}, {});
        return;
    }
    const int fftSize = 4096;
    const int nBins = fftSize / 2;
    if (rec->originalChannels.empty() || rec->originalFftDataDb.size() != (size_t)nBins || rec->fftDataDb.size() != (size_t)nBins
        || rec->fftFreqs.size() != (size_t)nBins)
    {
        content->setPsdInZ({}, {});
        content->setPsdOutZ({}, {});
        return;
    }
    const int startS = (int)(rec->psdBaselineStartSec * rec->sampleRate);
    const int endS = (int)(rec->psdBaselineEndSec * rec->sampleRate);
    if (endS - startS < 2 * fftSize)
    {
        content->setPsdInZ({}, {});
        content->setPsdOutZ({}, {});
        return;
    }
    const std::vector<float>& ch0 = rec->originalChannels[0].samples;
    const int numEpochs = (endS - startS) / fftSize;
    if (numEpochs < 1) { content->setPsdInZ({}, {}); content->setPsdOutZ({}, {}); return; }

    std::vector<double> sum(nBins, 0.0), sumSq(nBins, 0.0);
    for (int e = 0; e < numEpochs; ++e)
    {
        const int off = startS + e * fftSize;
        if (off + fftSize > (int)ch0.size()) break;
        std::vector<float> epoch(ch0.begin() + off, ch0.begin() + off + fftSize);
        std::vector<float> spec = SignalProcessor::calculateFFT(epoch, rec->sampleRate, fftSize);
        for (int b = 0; b < nBins && b < (int)spec.size(); ++b)
        {
            const double v = (double)spec[b];
            sum[b] += v;
            sumSq[b] += v * v;
        }
    }
    std::vector<float> mu(nBins), sigma(nBins);
    for (int b = 0; b < nBins; ++b)
    {
        mu[b] = (float)(sum[b] / numEpochs);
        double var = (sumSq[b] / numEpochs) - ((double)mu[b] * (double)mu[b]);
        sigma[b] = (float)std::sqrt(std::max(var, 0.0));
        if (sigma[b] < 1e-6f) sigma[b] = 1e-6f;
    }
    std::vector<float> zIn(nBins), zOut(nBins);
    for (int b = 0; b < nBins; ++b)
    {
        zIn[b] = (rec->originalFftDataDb[b] - mu[b]) / sigma[b];
        zOut[b] = (rec->fftDataDb[b] - mu[b]) / sigma[b];
    }
    content->setPsdInZ(rec->fftFreqs, zIn);
    content->setPsdOutZ(rec->fftFreqs, zOut);
}
} // namespace

//==============================================================================
MainComponent::ToolItem::ToolItem(const juce::String& name, ToolCategory cat) 
    : toolName(name), category(cat) {}

void MainComponent::ToolItem::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const float iconX = 6.0f;
    const float iconSize = 4.0f;
    const float textLeft = iconX + iconSize + 8.0f;

    // Petite icône (point) à gauche
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.fillEllipse(iconX, (area.getHeight() - iconSize) * 0.5f, iconSize, iconSize);

    // Texte intégré, pas de boîte
    g.setFont(juce::FontOptions(11.0f, juce::Font::plain));
    g.setColour(juce::Colours::white.withAlpha(0.88f));
    g.drawText(toolName, area.withLeft(textLeft).reduced(0, 2), juce::Justification::centredLeft, true);
}

void MainComponent::ToolItem::mouseDown(const juce::MouseEvent&)
{
    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this))
    {
        container->startDragging(toolName, this);
    }
}

//==============================================================================
MainComponent::ToolCategorySection::ToolCategorySection(const juce::String& name, ToolCategory cat)
    : categoryName(name), category(cat) {}

void MainComponent::ToolCategorySection::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    const int headerH = 28;
    headerBounds = bounds.removeFromTop(headerH);
    auto headerForDraw = headerBounds.toFloat();

    // Ligne de séparation au-dessus du titre de section
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.fillRect(0, 0, getWidth(), 1);

    // Titre de section : texte intégré, pas de boîte
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    auto textArea = headerForDraw.reduced(6, 2);
    g.drawText(categoryName, textArea.removeFromLeft(getWidth() - 28), juce::Justification::centredLeft, true);

    // Icône plier / déplier (triangle)
    g.setColour(juce::Colours::white.withAlpha(0.6f));
    g.setFont(juce::FontOptions(10.0f, juce::Font::plain));
    g.drawText(expanded_ ? "-" : "+", textArea, juce::Justification::centred);

    // Ligne de séparation sous le titre
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    g.fillRect(0, headerH - 1, getWidth(), 1);
}

void MainComponent::ToolCategorySection::resized()
{
    auto area = getLocalBounds().withTrimmedTop(28).reduced(8, 0);
    
    if (!expanded_)
    {
        // Masquer tous les tools si la section est repliée
        for (auto* tool : tools)
            tool->setVisible(false);
        return;
    }
    
    // Lignes de texte (outils) compactes
    const int itemHeight = 26;
    const int gap = 2;

    for (auto* tool : tools)
    {
        tool->setVisible(true);
        tool->setBounds(area.removeFromTop(itemHeight));
        area.removeFromTop(gap);
    }
}

void MainComponent::ToolCategorySection::mouseDown(const juce::MouseEvent& e)
{
    if (headerBounds.contains(e.getPosition()))
    {
        setExpanded(!expanded_);
        resized();
        repaint();
    }
}

void MainComponent::ToolCategorySection::setExpanded(bool expanded)
{
    if (expanded_ == expanded) return;
    expanded_ = expanded;
    resized();
    repaint();
    if (auto* parent = getParentComponent())
        parent->resized();
}

void MainComponent::ToolCategorySection::addTool(ToolItem* tool)
{
    tools.push_back(tool);
    addAndMakeVisible(tool);
}

int MainComponent::ToolCategorySection::getPreferredHeight() const
{
    const int sectionHeader = 28;
    const int itemHeight = 26;
    const int gap = 2;
    if (!expanded_) return sectionHeader;
    int n = static_cast<int>(tools.size());
    return sectionHeader + n * (itemHeight + gap);
}

//==============================================================================
MainComponent::Toolbox::Toolbox()
{
    // Ajouter les sections
    addAndMakeVisible(filtersSection);
    addAndMakeVisible(visualizersSection);
    addAndMakeVisible(analyzersSection);
    
    // Ajouter les tools à leurs catégories respectives
    filtersSection.addTool(&filterProTool);
    filtersSection.addTool(&notchTool);
    filtersSection.addTool(&bandB1Tool);
    filtersSection.addTool(&bandB2Tool);
    filtersSection.addTool(&reRefTool);
    visualizersSection.addTool(&signalProcessorTool);
    visualizersSection.addTool(&templateTool);
    visualizersSection.addTool(&testTool);
    analyzersSection.addTool(&sensorHealthCheckTool);
    analyzersSection.addTool(&statssTool);
}

void MainComponent::Toolbox::paint(juce::Graphics& g)
{
    (void)g;
    // Plus d’annotation « BOITE A OUTILS »
}

void MainComponent::Toolbox::resized()
{
    const int sectionGap = 6;
    const int pad = 6;
    auto area = getLocalBounds().reduced(pad, pad);

    // Calculer et appliquer les bounds de chaque section (évite la superposition)
    int h1 = filtersSection.getPreferredHeight();
    filtersSection.setBounds(area.getX(), area.getY(), area.getWidth(), h1);
    area.removeFromTop(h1 + sectionGap);

    int h2 = visualizersSection.getPreferredHeight();
    visualizersSection.setBounds(area.getX(), area.getY(), area.getWidth(), h2);
    area.removeFromTop(h2 + sectionGap);

    int h3 = analyzersSection.getPreferredHeight();
    analyzersSection.setBounds(area.getX(), area.getY(), area.getWidth(), h3);

    filtersSection.resized();
    visualizersSection.resized();
    analyzersSection.resized();
}

//==============================================================================
MainComponent::ProcessingStrip::AppliedTool::AppliedTool(const juce::String& name, double initialVal,
                                                       std::function<void(double)> onValChange,
                                                       std::function<void()> onRemove,
                                                       std::function<void()> onSettings) 
    : toolName(name) 
{
    isFilter = (name.containsIgnoreCase("PASS") || name.containsIgnoreCase("NOTCH") || name.containsIgnoreCase("BAND B1") || name.containsIgnoreCase("BAND B2") || name.containsIgnoreCase("FILTER") || name.containsIgnoreCase("PROCESSOR") || name.containsIgnoreCase("STATSS") || name.containsIgnoreCase("SENSOR HEALTH CHECK"));

    addAndMakeVisible(removeButton);
    removeButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    removeButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white.withAlpha(0.5f));
    removeButton.onClick = onRemove;

    addAndMakeVisible(settingsButton);
    settingsButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    settingsButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white.withAlpha(0.5f));
    settingsButton.onClick = onSettings;
    settingsButton.setVisible(onSettings != nullptr);

    if (isFilter)
    {
        addAndMakeVisible(paramSlider);
        paramSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        paramSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 40, 15);
        
        if (toolName == "LOW PASS") paramSlider.setRange(1.0, 100.0, 1.0);
        else if (toolName == "HIGH PASS") paramSlider.setRange(0.1, 20.0, 0.1);
        else if (toolName == "NOTCH") paramSlider.setRange(45.0, 55.0, 0.1);
        else if (toolName == "BAND B1" || toolName == "BAND B2") paramSlider.setRange(1.0, 100.0, 1.0);
        else paramSlider.setRange(1.0, 100.0, 1.0);

        paramSlider.setValue(initialVal > 0 ? initialVal : (toolName == "NOTCH" ? 50.0 : ((toolName == "BAND B1" || toolName == "BAND B2") ? 1.0 : 10.0)));
        paramSlider.setColour(juce::Slider::thumbColourId, juce::Colours::cyan);
        paramSlider.setColour(juce::Slider::trackColourId, juce::Colours::white.withAlpha(0.1f));
        paramSlider.onValueChange = [this, onValChange] { onValChange(paramSlider.getValue()); };
    }
}

void MainComponent::ProcessingStrip::AppliedTool::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().reduced(2).toFloat();
    g.setColour(juce::Colours::white.withAlpha(0.1f));
    g.fillRoundedRectangle(area, 4.0f);
    g.setColour(juce::Colours::white.withAlpha(0.4f));
    g.drawRoundedRectangle(area, 4.0f, 1.0f);
    
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.setColour(juce::Colours::white);
    g.drawText(toolName, area.removeFromTop(15).reduced(5, 0), juce::Justification::centredLeft, true);
}

void MainComponent::ProcessingStrip::AppliedTool::resized()
{
    auto area = getLocalBounds();
    removeButton.setBounds(area.removeFromRight(20).withSizeKeepingCentre(16, 16).translated(-2, 2));
    
    if (settingsButton.isVisible())
        settingsButton.setBounds(area.removeFromRight(20).withSizeKeepingCentre(16, 16).translated(-2, 2));

    if (isFilter)
    {
        area.removeFromTop(15);
        paramSlider.setBounds(area.reduced(5, 2));
    }
}

//==============================================================================
MainComponent::ProcessingStrip::ProcessingStrip(MainComponent& p) : parent(p) 
{
    addAndMakeVisible(fileSelector);
    fileSelector.setTextWhenNoChoicesAvailable("No files loaded");
    fileSelector.setTextWhenNothingSelected("Select active recording...");
    fileSelector.onChange = [this] {
        int idx = fileSelector.getSelectedId() - 1;
        if (idx >= 0) parent.selectRecording(idx);
    };

    addAndMakeVisible(selectorLabel);
    selectorLabel.setText("TARGET:", juce::dontSendNotification);
    selectorLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    selectorLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.5f));
}

void MainComponent::ProcessingStrip::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    
    // Fond de la bande avec un dégradé subtil
    juce::ColourGradient grad(juce::Colours::black.withAlpha(0.3f), 0, 0,
                              juce::Colours::black.withAlpha(0.1f), 0, area.getHeight(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(area, 6.0f);
    
    // Bordure d'accentuation si survolé par un drag
    if (isDraggingOver)
    {
        g.setColour(juce::Colours::cyan.withAlpha(0.4f));
        g.drawRoundedRectangle(area.reduced(1.0f), 6.0f, 2.0f);
    }
    else
    {
        g.setColour(juce::Colours::white.withAlpha(0.1f));
        g.drawRoundedRectangle(area.reduced(0.5f), 6.0f, 1.0f);
    }
    
    // Zone vide d'outils (à droite du sélecteur)
    auto toolZone = getLocalBounds().withTrimmedLeft(210);
    if (tools.isEmpty())
    {
        g.setColour(juce::Colours::white.withAlpha(0.2f));
        g.setFont(juce::FontOptions(13.0f, juce::Font::italic));
        g.drawText("DROP TOOLS HERE", toolZone, juce::Justification::centred);
    }
}

void MainComponent::ProcessingStrip::resized()
{
    auto area = getLocalBounds();
    
    // Layout du sélecteur à gauche
    auto selectorArea = area.removeFromLeft(200).reduced(10, 5);
    selectorLabel.setBounds(selectorArea.removeFromLeft(50));
    fileSelector.setBounds(selectorArea);
    
    updateLayout();
}

void MainComponent::ProcessingStrip::updateLayout()
{
    int x = 210;
    int toolW = 120;
    int gap = 8;
    
    for (auto* t : tools)
    {
        t->setBounds(x, 5, toolW, getHeight() - 10);
        x += toolW + gap;
    }
}

void MainComponent::ProcessingStrip::updateFileSelector()
{
    fileSelector.clear(juce::dontSendNotification);
    for (int i = 0; i < (int)parent.recordings.size(); ++i)
    {
        fileSelector.addItem(parent.recordings[i]->fileName, i + 1);
    }
    
    if (parent.selectedRecordingIdx >= 0)
        fileSelector.setSelectedId(parent.selectedRecordingIdx + 1, juce::dontSendNotification);
}

void MainComponent::ProcessingStrip::refreshFromCurrentRecording()
{
    tools.clear();
    
    if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size())
    {
        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i)
        {
            auto& toolInfo = rec.appliedTools[i];
            
            std::function<void()> settingsCallback = nullptr;
            if (toolInfo.name == "NOTCH")
            {
                settingsCallback = [this, i]() {
                    auto* newWindow = new NotchWindow("NOTCH", parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
                    newWindow->onParameterChanged = [this, newWindow]() {
                        parent.updateVisualizerProcessing();
                        if (auto* bandContent = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
                        {
                            const float low = bandContent->getBandFreqLow();
                            const float high = bandContent->getBandFreqHigh();
                            for (auto* topoWin : parent.testWindows)
                                if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                                    topoContent->setActiveBand(low, high);
                        }
                    };
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() { parent.notchWindows.removeObject(newWindow); });
                    };
                    parent.notchWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "BAND B1" || toolInfo.name == "BAND B2")
            {
                settingsCallback = [this, i, toolName = toolInfo.name]() {
                    auto* newWindow = new BandB1Window(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
                    if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
                    {
                        content->setBandB1ToolIndex(i);
                        if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size())
                        {
                            auto* rec = parent.recordings[parent.selectedRecordingIdx].get();
                            content->setRecording(rec);
                            if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                                content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
                            if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                                content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
                            updateBandB2ZScorePsd(rec, content);
                        }
                    }
                    newWindow->onParameterChanged = [this]() { parent.updateVisualizerProcessing(); };
                    newWindow->onBandListChanged = [this]() { refreshFromCurrentRecording(); };
                    if (toolName == "BAND B2")
                    {
                        newWindow->getBandB2ThresholdMode = [this]() { return parent.getBandB2ThresholdMode(); };
                        newWindow->onBandB2ThresholdModeChanged = [this](Recording::BandB2ThresholdMode m) {
                            parent.setBandB2ThresholdMode(m);
                            parent.updateVisualizerProcessing();
                        };
                        newWindow->getBandB2ThresholdPercent = [this](int toolIndex) -> float {
                            if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return -1.0f;
                            Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                            if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return -1.0f;
                            if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return -1.0f;
                            const float minF = 0.5f, maxF = 80.0f;
                            double totalPower = 0.0;
                            for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                                if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                                    totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                            if (totalPower <= 0.0) return -1.0f;
                            const float thresholdDb = rec->appliedTools[toolIndex].thresholdDb;
                            double thresholdPower = std::pow(10.0, (double)thresholdDb * 0.1);
                            return (float)(100.0 * thresholdPower / totalPower);
                        };
                        newWindow->onBandB2ThresholdPercentChanged = [this](int toolIndex, float percent) {
                            if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                            Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                            if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return;
                            if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return;
                            const float minF = 0.5f, maxF = 80.0f;
                            double totalPower = 0.0;
                            for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                                if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                                    totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                            if (totalPower <= 0.0) return;
                            double thresholdPower = (double)(juce::jlimit(0.0f, 100.0f, percent) / 100.0f) * totalPower;
                            float dB = (thresholdPower > 1e-30) ? (float)(10.0 * std::log10(thresholdPower)) : -70.0f;
                            rec->appliedTools[toolIndex].thresholdDb = juce::jlimit(-68.0f, 96.0f, dB);  // plafond aligné avec BandB1Window kThresholdDbMax
                            if (parent.selectedRecordingIdx >= 0) parent.updateVisualizerProcessing();
                        };
                        newWindow->onPsdBaselineChanged = [this, newWindow](double startSec, double endSec) {
                            if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                            Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                            if (!rec) return;
                            rec->psdBaselineStartSec = startSec;
                            rec->psdBaselineEndSec = endSec;
                            auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent());
                            if (content) { updateBandB2ZScorePsd(rec, content); content->repaint(); }
                        };
                    }
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() { parent.bandB1Windows.removeObject(newWindow); });
                    };
                    parent.bandB1Windows.add(newWindow);
                };
            }
            else if (toolInfo.name == "LOW PASS" || toolInfo.name == "HIGH PASS" || toolInfo.name == "FILTER PRO")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new FilterParametersWindow(name);
                    
                    // Pré-remplir les réglages de la fenêtre avec les valeurs de l'outil existant
                    if (parent.selectedRecordingIdx >= 0)
                    {
                        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                        if (i >= 0 && i < (int)rec.appliedTools.size())
                        {
                            auto& tool = rec.appliedTools[i];
                            if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                            {
                                content->settings.filterCutoff = (float)tool.value;
                                content->settings.filterGain = tool.gain;
                                content->settings.filterQ = tool.q;
                                content->settings.filterOrder = tool.order;
                                content->settings.filterSlope = tool.slope;
                                if (tool.name == "FILTER PRO")
                                    content->typeSelector.setText(tool.filterType, juce::dontSendNotification);
                                
                                content->spectrumGraph.currentType = (tool.name == "FILTER PRO") ? tool.filterType : tool.name;
                                content->spectrumGraph.previousType = content->spectrumGraph.currentType;
                                content->updateParameterVisibility();
                            }
                        }
                    }
                    if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                        content->setRecording(parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);

                    newWindow->onParameterChanged = [this, name, newWindow, i]() {
                        if (parent.selectedRecordingIdx >= 0)
                        {
                            parent.pushCanvasStateForUndo();
                            auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                            if (i >= 0 && i < (int)rec.appliedTools.size())
                            {
                                auto& tool = rec.appliedTools[i];
                                if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                                {
                                    tool.filterType = (name == "FILTER PRO") ? content->typeSelector.getText() : name;
                                    tool.order = content->settings.filterOrder;
                                    tool.q = content->settings.filterQ;
                                    tool.gain = content->settings.filterGain;
                                    tool.slope = content->settings.filterSlope;
                                    tool.value = content->settings.filterCutoff;
                                }
                            }
                        }
                        parent.updateVisualizerProcessing();
                    };

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.filterWindows.removeObject(newWindow);
                        });
                    };
                    parent.filterWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "SIGNAL PROCESSOR")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new SignalProcessorWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
                    
                    // Pré-remplir les réglages de la fenêtre avec les valeurs de l'outil existant
                    if (parent.selectedRecordingIdx >= 0)
                    {
                        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                            // Fenêtre vide pour l'instant
                    }

                    newWindow->onParameterChanged = [this, name, newWindow, i]() {
                        if (parent.selectedRecordingIdx >= 0)
                        {
                            parent.pushCanvasStateForUndo();
                            auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                            if (i >= 0 && i < (int)rec.appliedTools.size())
                            {
                                auto& tool = rec.appliedTools[i];
                                // Fenêtre vide pour l'instant
                            }
                        }
                        parent.updateVisualizerProcessing();
                    };

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.signalProcessorWindows.removeObject(newWindow);
                        });
                    };
                    parent.signalProcessorWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "SENSOR HEALTH CHECK")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new SensorHealthCheckWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);

                    newWindow->onParameterChanged = [this, name, newWindow, i]() {
                        if (parent.selectedRecordingIdx >= 0)
                        {
                            parent.pushCanvasStateForUndo();
                            auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                            if (i >= 0 && i < (int)rec.appliedTools.size())
                            {
                                auto& tool = rec.appliedTools[i];
                                // Logique spécifique au Sensor Health Check
                            }
                        }
                        parent.updateVisualizerProcessing();
                    };

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.sensorHealthCheckWindows.removeObject(newWindow);
                        });
                    };
                    parent.sensorHealthCheckWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "STATSS")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new StatssWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.statssWindows.removeObject(newWindow);
                        });
                    };
                    parent.statssWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "TEMPLATE")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new TemplateWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.templateWindows.removeObject(newWindow);
                        });
                    };
                    parent.templateWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "Exponent")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new TestWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
                    newWindow->setOnElectrodeClicked([this](int channelIndex) {
                        if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                        Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                        if (!rec) return;
                        rec->psdReferenceChannelIndex = channelIndex;
                        parent.updateVisualizerProcessing();
                    });

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.testWindows.removeObject(newWindow);
                        });
                    };
                    parent.testWindows.add(newWindow);
                };
            }

            auto* newTool = new AppliedTool(toolInfo.name, toolInfo.value,
                [this, i](double newVal) {
                    if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size()) {
                        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                        if (i >= 0 && i < (int)rec.appliedTools.size()) {
                            parent.pushCanvasStateForUndo();
                            rec.appliedTools[i].value = newVal;
                            parent.updateVisualizerProcessing();
                        }
                    }
                },
                [this, i]() {
                    if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size()) {
                        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                        if (i >= 0 && i < (int)rec.appliedTools.size()) {
                            parent.pushCanvasStateForUndo();
                            int recIdx = parent.selectedRecordingIdx;
                            int oldSize = (int)rec.appliedTools.size();
                            rec.appliedTools.erase(rec.appliedTools.begin() + i);
                            auto& m = parent.toolPositionsOnCanvas;
                            m.erase({recIdx, i});
                            for (int j = i + 1; j < oldSize; ++j) {
                                auto it = m.find({recIdx, j});
                                if (it != m.end()) {
                                    m[{recIdx, j - 1}] = it->second;
                                    m.erase(it);
                                }
                            }
                            auto itSrc = parent.toolInputSourceByRecording_.find(recIdx);
                            if (itSrc != parent.toolInputSourceByRecording_.end()) {
                                auto& oldV = itSrc->second;
                                int oldN = (int)oldV.size();
                                std::vector<int> newV;
                                newV.reserve(oldN - 1);
                                for (int k = 0; k < oldN; ++k) {
                                    if (k == i) continue;
                                    int v = oldV[k];
                                    if (v == i) v = -2;
                                    else if (v > i) v--;
                                    newV.push_back(v);
                                }
                                parent.toolInputSourceByRecording_[recIdx] = std::move(newV);
                            }
                            juce::MessageManager::callAsync([this]() {
                                refreshFromCurrentRecording();
                                parent.updateVisualizerProcessing();
                            });
                        }
                    }
                },
                settingsCallback);
            tools.add(newTool);
            addAndMakeVisible(newTool);
        }
    }
    
    updateLayout();
    repaint();
}

bool MainComponent::ProcessingStrip::isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails&) 
{ 
    return parent.selectedRecordingIdx >= 0; 
}

void MainComponent::ProcessingStrip::itemDragEnter(const juce::DragAndDropTarget::SourceDetails&) { isDraggingOver = true; repaint(); }
void MainComponent::ProcessingStrip::itemDragExit(const juce::DragAndDropTarget::SourceDetails&) { isDraggingOver = false; repaint(); }

void MainComponent::ProcessingStrip::itemDropped(const juce::DragAndDropTarget::SourceDetails& dragSourceDetails)
{
    isDraggingOver = false;
    
    if (parent.selectedRecordingIdx >= 0)
    {
        parent.pushCanvasStateForUndo();
        juce::String toolName = dragSourceDetails.description.toString();
        
        double initialVal = 50.0;
        if (toolName == "LOW PASS") initialVal = 0.0;
        else if (toolName == "HIGH PASS") initialVal = 1.0;
        else if (toolName == "NOTCH") initialVal = 50.0;
        else if (toolName == "BAND B1" || toolName == "BAND B2") initialVal = 1.0;
        else if (toolName == "FILTER PRO") initialVal = 50.0;
        else if (toolName == "RE-REF") initialVal = -1.0; // -1 = moyenne (CAR)
        else if (toolName == "SIGNAL PROCESSOR") initialVal = 1.0;
        else if (toolName == "SENSOR HEALTH CHECK") initialVal = 1.0;
        else if (toolName == "STATSS") initialVal = 1.0; // Initial value for STATSS
        else if (toolName == "Exponent") initialVal = 1.0; // Initial value for Exponent

        if (toolName == "NOTCH")
        {
            Recording::ToolInstance notchTool;
            notchTool.name = "NOTCH";
            notchTool.value = 50.0;
            notchTool.filterType = "Notch";
            notchTool.order = 1;
            notchTool.q = 30.0f;
            parent.recordings[parent.selectedRecordingIdx]->appliedTools.push_back(notchTool);
        }
        else if (toolName == "BAND B1" || toolName == "BAND B2")
        {
            parent.recordings[parent.selectedRecordingIdx]->appliedTools.push_back({ toolName, initialVal });
        }
        else
            parent.recordings[parent.selectedRecordingIdx]->appliedTools.push_back({ toolName, initialVal });
        parent.ensureToolInputSourceSize(parent.selectedRecordingIdx);
        refreshFromCurrentRecording();
        parent.updateVisualizerProcessing();

        if (toolName == "NOTCH")
        {
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;
            auto* newWindow = new NotchWindow(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            if (auto* content = dynamic_cast<NotchWindow::ContentComponent*>(newWindow->getContentComponent()))
                content->setNotchToolIndex(toolIdx);
            newWindow->onParameterChanged = [this, newWindow]() {
                parent.updateVisualizerProcessing();
                if (auto* bandContent = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
                {
                    const float low = bandContent->getBandFreqLow();
                    const float high = bandContent->getBandFreqHigh();
                    for (auto* topoWin : parent.testWindows)
                        if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                            topoContent->setActiveBand(low, high);
                }
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.notchWindows.removeObject(newWindow); });
            };
            parent.notchWindows.add(newWindow);
        }
        else if (toolName == "BAND B1" || toolName == "BAND B2")
        {
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;
            auto* newWindow = new BandB1Window(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
            {
                content->setBandB1ToolIndex(toolIdx);
                if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size())
                {
                    auto* rec = parent.recordings[parent.selectedRecordingIdx].get();
                    content->setRecording(rec);
                    if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                        content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
                    if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                        content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
                    updateBandB2ZScorePsd(rec, content);
                }
            }
            newWindow->onParameterChanged = [this]() { parent.updateVisualizerProcessing(); };
            newWindow->onBandListChanged = [this]() { refreshFromCurrentRecording(); };
            if (toolName == "BAND B2")
            {
                newWindow->getBandB2ThresholdMode = [this]() { return parent.getBandB2ThresholdMode(); };
                newWindow->onBandB2ThresholdModeChanged = [this](Recording::BandB2ThresholdMode m) {
                    parent.setBandB2ThresholdMode(m);
                    parent.updateVisualizerProcessing();
                };
                newWindow->getBandB2ThresholdPercent = [this](int toolIndex) -> float {
                    if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return -1.0f;
                    Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                    if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return -1.0f;
                    if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return -1.0f;
                    const float minF = 0.5f, maxF = 80.0f;
                    double totalPower = 0.0;
                    for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                        if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                            totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                    if (totalPower <= 0.0) return -1.0f;
                    const float thresholdDb = rec->appliedTools[toolIndex].thresholdDb;
                    double thresholdPower = std::pow(10.0, (double)thresholdDb * 0.1);
                    return (float)(100.0 * thresholdPower / totalPower);
                };
                newWindow->onBandB2ThresholdPercentChanged = [this](int toolIndex, float percent) {
                    if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                    Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                    if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return;
                    if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return;
                    const float minF = 0.5f, maxF = 80.0f;
                    double totalPower = 0.0;
                    for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                        if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                            totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                    if (totalPower <= 0.0) return;
                    double thresholdPower = (double)(juce::jlimit(0.0f, 100.0f, percent) / 100.0f) * totalPower;
                    float dB = (thresholdPower > 1e-30) ? (float)(10.0 * std::log10(thresholdPower)) : -70.0f;
                    rec->appliedTools[toolIndex].thresholdDb = juce::jlimit(-68.0f, 96.0f, dB);  // plafond aligné avec BandB1Window kThresholdDbMax
                    if (parent.selectedRecordingIdx >= 0) parent.updateVisualizerProcessing();
                };
                newWindow->onPsdBaselineChanged = [this, newWindow](double startSec, double endSec) {
                    if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                    Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                    if (!rec) return;
                    rec->psdBaselineStartSec = startSec;
                    rec->psdBaselineEndSec = endSec;
                    auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent());
                    if (content) { updateBandB2ZScorePsd(rec, content); content->repaint(); }
                };
            }
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.bandB1Windows.removeObject(newWindow); });
            };
            parent.bandB1Windows.add(newWindow);
        }
        else if (toolName == "RE-REF")
        {
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;
            auto* newWindow = new ReRefWindow(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            if (auto* content = dynamic_cast<ReRefWindow::ContentComponent*>(newWindow->getContentComponent()))
            {
                content->setRecording(parent.recordings[parent.selectedRecordingIdx].get());
                content->setToolIndex(toolIdx);
            }
            newWindow->onParameterChanged = [this]() { parent.updateVisualizerProcessing(); };
            newWindow->onTopoBandSelected = [this](float lowHz, float highHz) {
                for (auto* topoWin : parent.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setActiveBand(lowHz, highHz);
            };
            newWindow->onLinesToggled = [this](bool show) {
                for (auto* topoWin : parent.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setShowContaminationLinesAfter(show);
            };
            newWindow->onDeltaHeadToggled = [this](bool show) {
                for (auto* topoWin : parent.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setShowDeltaHead(show);
            };
            newWindow->onVisualBypassChanged = [this, toolIdx](bool enabled) {
                if (parent.selectedRecordingIdx < 0) return;
                parent.toolVisualBypassByRecAndTool_[{ parent.selectedRecordingIdx, toolIdx }] = enabled;
                parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.reRefWindows.removeObject(newWindow); });
            };
            parent.reRefWindows.add(newWindow);
        }
        else if (toolName == "LOW PASS" || toolName == "HIGH PASS" || toolName == "FILTER PRO")
        {
            auto* newWindow = new FilterParametersWindow(toolName);
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;
            if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                content->setRecording(parent.recordings[parent.selectedRecordingIdx].get());

            newWindow->onParameterChanged = [this, toolName, newWindow, toolIdx]() {
                if (parent.selectedRecordingIdx >= 0)
                {
                    parent.pushCanvasStateForUndo();
                    auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                    if (toolIdx >= 0 && toolIdx < (int)rec.appliedTools.size())
                    {
                        auto& tool = rec.appliedTools[toolIdx];
                        if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                        {
                            tool.filterType = (toolName == "FILTER PRO") ? content->typeSelector.getText() : toolName;
                            tool.order = content->settings.filterOrder;
                            tool.q = content->settings.filterQ;
                            tool.gain = content->settings.filterGain;
                            tool.slope = content->settings.filterSlope;
                            tool.value = content->settings.filterCutoff;
                        }
                    }
                }
                parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.filterWindows.removeObject(newWindow);
                });
            };
            parent.filterWindows.add(newWindow);
        }
        // Si c'est le Signal Processor, on ouvre sa fenêtre
        else if (toolName == "SIGNAL PROCESSOR")
        {
            auto* newWindow = new SignalProcessorWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;

            newWindow->onParameterChanged = [this, toolName, newWindow, toolIdx]() {
                if (parent.selectedRecordingIdx >= 0)
                {
                    parent.pushCanvasStateForUndo();
                    auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                    if (toolIdx >= 0 && toolIdx < (int)rec.appliedTools.size())
                    {
                        auto& tool = rec.appliedTools[toolIdx];
                        // Fenêtre vide pour l'instant
                    }
                }
                parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.signalProcessorWindows.removeObject(newWindow);
                });
            };
            parent.signalProcessorWindows.add(newWindow);
        }
        // Si c'est le Sensor Health Check, on ouvre sa fenêtre
        else if (toolName == "SENSOR HEALTH CHECK")
        {
            auto* newWindow = new SensorHealthCheckWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;

            newWindow->onParameterChanged = [this, toolName, newWindow, toolIdx]() {
                if (parent.selectedRecordingIdx >= 0)
                {
                    parent.pushCanvasStateForUndo();
                    auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                    if (toolIdx >= 0 && toolIdx < (int)rec.appliedTools.size())
                    {
                        auto& tool = rec.appliedTools[toolIdx];
                        // Mettre à jour les paramètres spécifiques si nécessaire
                    }
                }
                parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.sensorHealthCheckWindows.removeObject(newWindow);
                });
            };
            parent.sensorHealthCheckWindows.add(newWindow);
        }
        else if (toolName == "STATSS")
        {
            auto* newWindow = new StatssWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.statssWindows.removeObject(newWindow);
                });
            };
            parent.statssWindows.add(newWindow);
        }
        else if (toolName == "TEMPLATE")
        {
            auto* newWindow = new TemplateWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.templateWindows.removeObject(newWindow);
                });
            };
            parent.templateWindows.add(newWindow);
        }
        else if (toolName == "Exponent")
        {
            auto* newWindow = new TestWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            newWindow->setOnElectrodeClicked([this](int channelIndex) {
                if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                if (!rec) return;
                rec->psdReferenceChannelIndex = channelIndex;
                parent.updateVisualizerProcessing();
            });
            
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.testWindows.removeObject(newWindow);
                });
            };
            parent.testWindows.add(newWindow);
        }
    }
}

//==============================================================================
// HomeCanvas : environnement 2D zoomable/pannable pour l'onglet HOME
//==============================================================================
MainComponent::HomeCanvas::HomeCanvas(MainComponent& p)
    : parent(p), canvasContent(*this)
{
    addAndMakeVisible(canvasContent);
}

void MainComponent::HomeCanvas::resized()
{
    updateMinZoom();
    if (getWidth() > 0 && getHeight() > 0 && !isTimerRunning())
        startTimer(8);
    int contentW = juce::jmax(canvasWidth_, (int)std::ceil(getWidth() / minZoom_));
    int contentH = juce::jmax(canvasHeight_, (int)std::ceil(getHeight() / minZoom_));
    canvasContent.setBounds(0, 0, contentW, contentH);
    if (viewZoom_ < minZoom_)
        viewZoom_ = minZoom_;
    if (!initialViewCentered_ && getWidth() > 0 && getHeight() > 0) {
        int cw = canvasContent.getWidth();
        int ch = canvasContent.getHeight();
        viewPanX_ = (int)(cw * viewZoom_ * 0.5f - getWidth() * 0.5f);
        viewPanY_ = (int)(ch * viewZoom_ * 0.5f - getHeight() * 0.5f);
        initialViewCentered_ = true;
    }
    clampViewPan();
    updateContentTransform();
}

void MainComponent::HomeCanvas::updateMinZoom()
{
    if (getWidth() > 0 && getHeight() > 0) {
        minZoom_ = juce::jmin(getWidth() / (float)canvasWidth_, getHeight() / (float)canvasHeight_);
        minZoom_ = juce::jmax(0.01f, minZoom_);
    }
}

void MainComponent::HomeCanvas::clampViewPan()
{
    int cw = canvasContent.getWidth();
    int ch = canvasContent.getHeight();
    int viewW = getWidth();
    int viewH = juce::jmax(1, getHeight());
    float scaledW = cw * viewZoom_;
    float scaledH = ch * viewZoom_;
    int maxPanX = juce::jmax(0, (int)(scaledW - viewW));
    int maxPanY = juce::jmax(0, (int)(scaledH - viewH));
    viewPanX_ = juce::jlimit(0, maxPanX, viewPanX_);
    viewPanY_ = juce::jlimit(0, maxPanY, viewPanY_);
}

void MainComponent::HomeCanvas::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (e.mods.isShiftDown()) {
        // Maj + molette : déclenche (ne fait pas le déplacement ; c'est le glissement souris qui dirige)
        // Rien ici : le pan se fait uniquement par Maj + glisser
    } else {
        // Molette seule : zoom (sensibilité réglable dans Préférences > Moving)
        int pct = juce::jlimit(1, 25, parent.getZoomWheelSensitivityPercent());
        float zoomStep = 1.0f + (float)pct / 100.0f;
        float newZoom = viewZoom_ * (w.deltaY > 0 ? zoomStep : (w.deltaY < 0 ? 1.0f / zoomStep : 1.0f));
        newZoom = juce::jlimit(minZoom_, maxZoom_, newZoom);
        setViewZoom(newZoom);
    }
}

void MainComponent::HomeCanvas::setViewPan(int panX, int panY)
{
    viewPanX_ = panX;
    viewPanY_ = panY;
    clampViewPan();
    updateContentTransform();
}

void MainComponent::HomeCanvas::addViewPan(int deltaX, int deltaY)
{
    viewPanX_ += deltaX;
    viewPanY_ += deltaY;
    clampViewPan();
    updateContentTransform();
}

void MainComponent::HomeCanvas::setViewZoom(float zoom)
{
    viewZoom_ = juce::jlimit(minZoom_, maxZoom_, zoom);
    zoomTarget_ = viewZoom_;
    clampViewPan();
    updateContentTransform();
}

void MainComponent::HomeCanvas::animateZoomTo(float targetZoom)
{
    zoomTarget_ = juce::jlimit(minZoom_, maxZoom_, targetZoom);
    if (std::abs(viewZoom_ - zoomTarget_) < 0.0001f)
        return;
    startTimer(8);  // ~120 fps pour animation fluide du point
}

void MainComponent::HomeCanvas::fitViewToDefault()
{
    animateFitViewToDefault();
}

void MainComponent::HomeCanvas::animateFitViewToDefault()
{
    cancelPanAndFitAnimation();
    zoomTarget_ = 1.0f;
    int cw = canvasContent.getWidth();
    int ch = canvasContent.getHeight();
    fitTargetPanX_ = (int)(cw * 1.0f * 0.5f - getWidth() * 0.5f);
    fitTargetPanY_ = (int)(ch * 1.0f * 0.5f - getHeight() * 0.5f);
    fitTargetPanX_ = juce::jmax(0, fitTargetPanX_);
    fitTargetPanY_ = juce::jmax(0, fitTargetPanY_);
    int maxPanX = juce::jmax(0, (int)(cw * 1.0f) - getWidth());
    int maxPanY = juce::jmax(0, (int)(ch * 1.0f) - getHeight());
    fitTargetPanX_ = juce::jmin(fitTargetPanX_, maxPanX);
    fitTargetPanY_ = juce::jmin(fitTargetPanY_, maxPanY);
    fitAnimationActive_ = true;
    startTimer(8);
}

void MainComponent::HomeCanvas::cancelPanAndFitAnimation()
{
    panInertiaActive_ = false;
    panInertiaVelX_ = 0.0f;
    panInertiaVelY_ = 0.0f;
    fitAnimationActive_ = false;
}

void MainComponent::HomeCanvas::startPanInertia(float vx, float vy)
{
    panInertiaVelX_ = vx;
    panInertiaVelY_ = vy;
    panInertiaActive_ = (std::abs(vx) >= 0.3f || std::abs(vy) >= 0.3f);
    if (panInertiaActive_)
        startTimer(8);
}

void MainComponent::HomeCanvas::timerCallback()
{
    const float zoomEase = 0.18f;  // accélération/décélération zoom
    const float panEase = 0.16f;   // transition fluide du pan (Fit)
    const float panFriction = 0.92f;  // décélération fluide du pan
    const float panStopThreshold = 0.25f;

    bool needTimer = false;

    // Animation Fit : zoom + pan vers vue par défaut
    if (fitAnimationActive_) {
        float diffZoom = zoomTarget_ - viewZoom_;
        if (std::abs(diffZoom) >= 0.001f)
            viewZoom_ += diffZoom * zoomEase;
        else
            viewZoom_ = zoomTarget_;
        int diffPanX = fitTargetPanX_ - viewPanX_;
        int diffPanY = fitTargetPanY_ - viewPanY_;
        const int panDoneThreshold = 2;
        if (std::abs(diffPanX) <= panDoneThreshold && std::abs(diffPanY) <= panDoneThreshold) {
            viewPanX_ = fitTargetPanX_;
            viewPanY_ = fitTargetPanY_;
            fitAnimationActive_ = false;
        } else {
            int stepX = (int)((float)diffPanX * panEase);
            int stepY = (int)((float)diffPanY * panEase);
            if (stepX == 0 && diffPanX != 0) stepX = diffPanX > 0 ? 1 : -1;
            if (stepY == 0 && diffPanY != 0) stepY = diffPanY > 0 ? 1 : -1;
            viewPanX_ += stepX;
            viewPanY_ += stepY;
        }
        needTimer = fitAnimationActive_;
    }

    // Zoom animé (ease-out) si pas en mode Fit
    if (!fitAnimationActive_) {
        float diff = zoomTarget_ - viewZoom_;
        if (std::abs(diff) >= 0.001f) {
            viewZoom_ += diff * zoomEase;
            needTimer = true;
        } else {
            viewZoom_ = zoomTarget_;
        }
    }

    // Inertie du pan (glissement avec décélération)
    if (panInertiaActive_ && !fitAnimationActive_) {
        int dx = (int)std::round(panInertiaVelX_);
        int dy = (int)std::round(panInertiaVelY_);
        if (dx != 0 || dy != 0) {
            int prevPanX = viewPanX_, prevPanY = viewPanY_;
            addViewPan(dx, dy);
            // Annuler la composante de vitesse qui a heurté la bordure (évite rebond)
            if (viewPanX_ == prevPanX) panInertiaVelX_ = 0.0f;
            if (viewPanY_ == prevPanY) panInertiaVelY_ = 0.0f;
        }
        panInertiaVelX_ *= panFriction;
        panInertiaVelY_ *= panFriction;
        if (std::abs(panInertiaVelX_) < panStopThreshold && std::abs(panInertiaVelY_) < panStopThreshold) {
            panInertiaVelX_ = 0.0f;
            panInertiaVelY_ = 0.0f;
            panInertiaActive_ = false;
        } else {
            needTimer = true;
        }
    }

    clampViewPan();
    updateContentTransform();
    parent.repaint();
    if (!needTimer) {
        canvasContent.repaint();
        needTimer = true;
    }
    if (!needTimer)
        stopTimer();
}

void MainComponent::HomeCanvas::updateContentTransform()
{
    canvasContent.setTransform(
        juce::AffineTransform::translation((float)-viewPanX_, (float)-viewPanY_)
            .scaled(viewZoom_));
    repaint();
}

//------------------------------------------------------------------------------
MainComponent::HomeCanvas::CanvasContent::CanvasContent(HomeCanvas& c) : canvas(c) {}

void MainComponent::HomeCanvas::CanvasContent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient(juce::Colour(0xff1a1a1a), bounds.getCentre(),
                                  juce::Colour(0xff0a0a0a), {0.0f, 0.0f}, true);
    g.setGradientFill(gradient);
    g.fillAll();
    juce::Image bg = juce::ImageCache::getFromMemory(BinaryData::back_png, BinaryData::back_pngSize);
    if (bg.isValid()) {
        float w = bounds.getWidth() * 0.35f / 3.0f;  // taille réduite de 300 %
        float h = (float)bg.getHeight() * (w / (float)bg.getWidth());
        g.setOpacity(0.1f);
        g.drawImageWithin(bg, (int)((bounds.getWidth() - w) / 2.0f), (int)((bounds.getHeight() - h) / 2.0f),
                          (int)w, (int)h, juce::RectanglePlacement::centred);
    }
    float inset = 60.0f;
    auto wall = bounds.reduced(inset);
    g.setColour(juce::Colours::white.withAlpha(0.02f));
    g.drawLine(0, 0, wall.getX(), wall.getY(), 0.5f);
    g.drawLine(bounds.getWidth(), 0, wall.getRight(), wall.getY(), 0.5f);
    g.drawLine(0, bounds.getHeight(), wall.getX(), wall.getBottom(), 0.5f);
    g.drawLine(bounds.getWidth(), bounds.getHeight(), wall.getRight(), wall.getBottom(), 0.5f);
    g.drawRect(wall, 0.5f);

    g.setColour(juce::Colours::white.withAlpha(0.03f));
    const int gridStep = 24;
    for (int x = 0; x < getWidth(); x += gridStep)
        g.drawVerticalLine(x, 0, getHeight());
    for (int y = 0; y < getHeight(); y += gridStep)
        g.drawHorizontalLine(y, 0, getWidth());

    MainComponent& mc = canvas.parent;
    if (mc.selectedRecordingIdx >= 0 && mc.selectedRecordingIdx < (int)mc.recordings.size()) {
        auto& rec = *mc.recordings[mc.selectedRecordingIdx];
        const int cardW = 168;
        const int cardH = 90;
        int recIdx = mc.selectedRecordingIdx;
        const int liftPx = 4;
        const int gap = 16;
        const int portRadius = 2;
        const int portOffset = 6;
        const juce::Colour crateBg (0xff1a1b1e);
        const juce::Colour crateBorder (0xff2d3d36);
        auto crateColourForCategory = [](const juce::String& cat) -> juce::Colour {
            if (cat == "SOURCE") return juce::Colour(0xff3eb489);  // vert
            if (cat == "FILTER") return juce::Colour(0xff4a7ab8);   // bleu
            if (cat == "PROC")   return juce::Colour(0xffe6a23c);   // orange
            if (cat == "CHECK")  return juce::Colour(0xff9b59b6);   // violet
            if (cat == "TOOL")   return juce::Colour(0xff3498db);   // cyan
            return juce::Colour(0xff6c7a89);  // gris par défaut
        };

        // ---- Positions des cases (pour dessiner les lignes derrière les cartes) ----
        const int defaultSignalX = canvas.canvasWidth_  / 2 - cardW / 2;
        const int defaultSignalY = canvas.canvasHeight_ / 2 - cardH / 2;
        juce::Point<int> signalPos;
        {
            auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1});
            signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY);
        }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }

        // Catégorie d'un outil (pour couleur de fil = couleur de la première crate)
        auto getCategoryForToolIndex = [&rec](int toolIdx) -> juce::String {
            if (toolIdx < 0 || toolIdx >= (int)rec.appliedTools.size()) return "TOOL";
            const auto& tool = rec.appliedTools[toolIdx];
            if (tool.name == "SIGNAL PROCESSOR") return "PROC";
            if (tool.name == "SENSOR HEALTH CHECK") return "CHECK";
            if (tool.name == "STATSS" || tool.name == "Exponent") return "TOOL";
            return "FILTER";
        };
        // ---- Lignes de liaison : néon très brillant et bien plus fin ----
        const float coreStroke = 1.35f;
        const struct { float width; float alpha; } neonLayers[] = {
            { 5.0f, 0.08f }, { 4.0f, 0.14f }, { 3.0f, 0.22f }, { 2.2f, 0.42f }, { 1.7f, 0.68f }, { coreStroke, 0.94f }
        };
        // Trajet étendu dans les cartes (sortie / entrée) pour que le point semble sortir et entrer
        const float extendIntoCard = 32.0f;
        // Phase 0→1 fluide (smoothstep) + pause en fin de fil
        const float tSec = juce::Time::getMillisecondCounter() * 0.001f;
        const float travelDur = 4.2f;
        const float pauseAtEnd = 1.0f;
        const float cycleDur = travelDur + pauseAtEnd;
        const float inCycle = std::fmod(tSec, cycleDur);
        float flowPhase;
        if (inCycle < travelDur) {
            float linear = inCycle / travelDur;
            flowPhase = linear * linear * (3.0f - 2.0f * linear);
        } else {
            flowPhase = 1.0f;
        }
        auto drawConnection = [&](juce::Point<int> fromPort, juce::Point<int> toPort, juce::Colour lineColour) {
            float ax = (float)fromPort.x - extendIntoCard;
            float ay = (float)fromPort.y;
            float bx = (float)toPort.x + extendIntoCard;
            float by = (float)toPort.y;
            juce::Path p;
            p.startNewSubPath(ax, ay);
            float midX = (ax + bx) * 0.5f;
            p.quadraticTo(midX, ay, midX, (ay + by) * 0.5f);
            p.quadraticTo(midX, by, bx, by);
            for (const auto& layer : neonLayers) {
                g.setColour(lineColour.withAlpha(layer.alpha));
                g.strokePath(p, juce::PathStrokeType(layer.width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            // Point qui circule (de l’intérieur de la carte source vers l’intérieur de la carte cible)
            const float len = p.getLength();
            if (len > 0.1f) {
                float d = len * flowPhase;
                juce::Point<float> pt = p.getPointAlongPath(d);
                g.setColour(lineColour.withAlpha(0.38f));
                g.fillEllipse(pt.x - 4, pt.y - 4, 8.0f, 8.0f);
                g.setColour(juce::Colours::white.withAlpha(0.92f));
                g.fillEllipse(pt.x - 2.0f, pt.y - 2.0f, 4.0f, 4.0f);
            }
        };
        int signalOutY = signalPos.y + cardH / 2;
        juce::Point<int> signalOut(signalPos.x + cardW, signalOutY);
        for (int j = 0; j < (int)toolPositions.size(); ++j) {
            int src = mc.getToolInputSource(recIdx, j);
            if (src < -1) continue;
            juce::Point<int> fromPort = (src == -1) ? signalOut : juce::Point<int>(toolPositions[src].x + cardW, toolPositions[src].y + cardH / 2);
            juce::Point<int> toPort(toolPositions[j].x, toolPositions[j].y + cardH / 2);
            juce::Colour sourceColour = (src == -1) ? crateColourForCategory("SOURCE") : crateColourForCategory(getCategoryForToolIndex(src));
            drawConnection(fromPort, toPort, sourceColour);
        }

        const juce::Colour disconnectedGrey(0xff505058);
        auto drawCrate = [&](juce::Point<int> pos, const juce::String& category, const juce::String& title,
                             const std::vector<std::pair<juce::String, juce::String>>& params, bool isDragging, bool isSource, juce::Colour accent, bool hasInput, bool inPipeline,
                             bool isSourceCrate, int toolIndexForViz) {
            if (!inPipeline) {
                g.saveState();
                g.setOpacity(0.52f);
            }
            juce::Colour bgCol = inPipeline ? crateBg : crateBg.interpolatedWith(juce::Colour(0xff2a2b2e), 0.4f);
            juce::Colour edgeCol = inPipeline ? accent : disconnectedGrey;
            float dy = isDragging ? (float)-liftPx : 0.0f;
            auto card = juce::Rectangle<float>((float)pos.x, (float)pos.y + dy, (float)cardW, (float)cardH);
            if (isDragging) {
                auto shadow = card.expanded(2, 2).translated(2, 2);
                g.setColour(juce::Colours::black.withAlpha(0.25f));
                g.fillRoundedRectangle(shadow, 10.0f);
            }
            g.setColour(bgCol);
            g.fillRoundedRectangle(card, 8.0f);
            g.setColour(edgeCol);
            g.fillRoundedRectangle(juce::Rectangle<float>(card.getX(), card.getY(), 3.0f, card.getHeight()), 8.0f);
            g.fillRect(card.getX(), card.getY(), card.getWidth(), 3.0f);
            g.setColour(crateBorder.withAlpha(inPipeline ? 0.6f : 0.35f));
            g.drawRoundedRectangle(card, 8.0f, 0.8f);
            float y = card.getY() + 6.0f;
            g.setFont(juce::FontOptions(9.0f, juce::Font::plain));
            g.setColour(inPipeline ? juce::Colour(0xff909098) : juce::Colour(0xff686870));
            g.drawText(category, card.getX() + 10, y - 2, 80, 14, juce::Justification::left, true);
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.setColour(inPipeline ? juce::Colours::white : juce::Colour(0xffa0a0a8));
            g.drawText(title, card.getX() + 10, y + 8, (int)card.getWidth() - 50, 18, juce::Justification::left, true);
            g.setColour(inPipeline ? accent : disconnectedGrey);
            g.fillEllipse(card.getRight() - 36, y + 10, 5.0f, 5.0f);
            g.setColour(edgeCol);
            g.fillRoundedRectangle(juce::Rectangle<float>(card.getRight() - 28, y + 6, 22, 14), 4.0f);
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            g.setColour(juce::Colours::white);
            g.drawText("OK", card.getRight() - 28, y + 5, 22, 16, juce::Justification::centred, true);
            y += 32.0f;
            g.setFont(juce::FontOptions(9.0f, juce::Font::plain));
            int maxParamLines = 2;
            for (size_t pi = 0; pi < params.size() && (int)pi < maxParamLines; ++pi) {
                const auto& kv = params[pi];
                g.setColour(inPipeline ? juce::Colour(0xff909098) : juce::Colour(0xff686870));
                g.drawText(kv.first + " ", card.getX() + 10, y - 1, 28, 14, juce::Justification::right, true);
                g.setColour((inPipeline ? juce::Colours::white : juce::Colour(0xffa0a0a8)).withAlpha(0.95f));
                g.drawText(kv.second, card.getX() + 40, y - 1, (int)card.getWidth() - 50, 14, juce::Justification::left, true);
                y += 16.0f;
            }
            float sigRectH = 14.0f;
            juce::Rectangle<float> sigRect(card.getX() + 8, y + 1, card.getWidth() - 16, sigRectH);
            g.setColour(bgCol.darker(0.2f));
            g.fillRoundedRectangle(sigRect, 4.0f);
            g.setColour(crateBorder.withAlpha(0.4f));
            g.drawRoundedRectangle(sigRect, 4.0f, 0.5f);
            juce::Colour waveCol = inPipeline ? edgeCol : disconnectedGrey;
            const float tScroll = (float)(juce::Time::getMillisecondCounter() * 0.001);
            const float scrollSpeed = 24.0f;
            auto drawWaveformInRect = [&](const std::vector<float>& samples) {
                int n = (int)samples.size();
                if (n < 2) return;
                int startIdx = (int)(tScroll * scrollSpeed) % juce::jmax(1, n);
                float maxAbs = 0.0001f;
                int step = juce::jmax(1, n / (int)sigRect.getWidth());
                for (int i = 0; i < n; i += step) maxAbs = juce::jmax(maxAbs, std::abs(samples[i]));
                float scale = (maxAbs > 0) ? (sigRect.getHeight() * 0.4f / maxAbs) : 1.0f;
                float cy = sigRect.getCentreY();
                g.setColour(waveCol);
                juce::Path p;
                bool first = true;
                for (float x = sigRect.getX(); x <= sigRect.getRight(); x += 1.0f) {
                    float u = (x - sigRect.getX()) / sigRect.getWidth();
                    int idx = (startIdx + (int)(u * (float)n)) % n;
                    if (idx < 0) idx += n;
                    idx = juce::jlimit(0, n - 1, idx);
                    float v = samples[idx] * scale;
                    if (first) { p.startNewSubPath(x, cy - v); first = false; }
                    else p.lineTo(x, cy - v);
                }
                g.strokePath(p, juce::PathStrokeType(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            };
            if (isSourceCrate) {
                const std::vector<float>* rawSamples = nullptr;
                if (!rec.originalChannels.empty())
                    rawSamples = &rec.originalChannels[0].samples;
                else if (!rec.channels.empty())
                    rawSamples = &rec.channels[0].samples;
                if (rawSamples && !rawSamples->empty()) {
                    drawWaveformInRect(*rawSamples);
                    g.setFont(juce::FontOptions(7.0f, juce::Font::plain));
                    g.setColour((inPipeline ? juce::Colour(0xff606068) : juce::Colour(0xff505058)).withAlpha(0.9f));
                    g.drawText("Raw signal", sigRect.getX() + 2, sigRect.getBottom() - 9, 44, 8, juce::Justification::left, true);
                }
            } else {
                const std::vector<float>* stageSamples = nullptr;
                const auto* stages = mc.getPipelineStages(recIdx);
                if (stages) {
                    std::vector<int> order = mc.getEffectiveToolOrder(recIdx);
                    int pos = -1;
                    for (size_t k = 0; k < order.size(); ++k)
                        if (order[k] == toolIndexForViz) { pos = (int)k; break; }
                    if (pos >= 0 && pos < (int)stages->size() && !(*stages)[pos].empty())
                        stageSamples = &(*stages)[pos][0].samples;
                }
                if (stageSamples && !stageSamples->empty())
                    drawWaveformInRect(*stageSamples);
            }
            float bottomY = card.getBottom() - 8.0f;
            g.setFont(juce::FontOptions(7.0f, juce::Font::plain));
            g.setColour(inPipeline ? juce::Colour(0xff707078) : juce::Colour(0xff585860));
            if (hasInput)
                g.drawText("IN", card.getX() + 6, bottomY - 5, 14, 10, juce::Justification::left, true);
            g.drawText("OUT", card.getRight() - 22, bottomY - 5, 18, 10, juce::Justification::right, true);
            if (!inPipeline)
                g.restoreState();
        };

        // Crate "Signal" (source)
        {
            juce::String fileLabel = rec.fileName.isEmpty() ? "—" : (rec.fileName.length() > 14 ? rec.fileName.substring(0, 11) + "…" : rec.fileName);
            juce::String chLabel = rec.channels.empty() ? "0" : juce::String(rec.channels.size());
            juce::String srLabel = juce::String((int)rec.sampleRate) + " Hz";
            std::vector<std::pair<juce::String, juce::String>> params = { {"FILE", fileLabel}, {"CH", chLabel}, {"SR", srLabel} };
            drawCrate(signalPos, "SOURCE", rec.fileName.isEmpty() ? "Import EEG" : "Import EEG", params, draggedToolIndex == -1, true, crateColourForCategory("SOURCE"), false, true, true, -1);
        }

        // Crates des outils
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            const auto& tool = rec.appliedTools[i];
            juce::String cat = "FILTER";
            if (tool.name == "SIGNAL PROCESSOR") cat = "PROC";
            else if (tool.name == "SENSOR HEALTH CHECK") cat = "CHECK";
            else if (tool.name == "STATSS" || tool.name == "Exponent") cat = "TOOL";
            std::vector<std::pair<juce::String, juce::String>> params;
            if (tool.name == "LOW PASS" || tool.name == "HIGH PASS" || tool.name == "NOTCH" || tool.name.contains("FILTER"))
                params = { {"Type", tool.name == "FILTER PRO" ? tool.filterType : tool.name}, {"Cutoff", juce::String((int)tool.value) + " Hz"} };
            else if (tool.name == "RE-REF")
                params = { {"Ref", (tool.value >= 0.0) ? ("CH " + juce::String((int)std::llround(tool.value))) : juce::String("AVG")} };
            else
                params = { {"Value", juce::String(tool.value, 2)} };
            bool connected = (mc.getToolInputSource(recIdx, i) >= -1);
            bool active = (tool.name != "NOTCH" && tool.name != "BAND B1" && tool.name != "BAND B2" && tool.name != "RE-REF") || (tool.order != 0);
            bool inPipeline = connected && active;
            drawCrate(toolPositions[i], cat, tool.name, params, (draggedToolIndex >= 0 && i == draggedToolIndex), false, crateColourForCategory(cat), true, inPipeline, false, i);
        }

        // ---- Ports In (cercle fond sombre + bordure couleur ; remplissage gauche→droite une fois si connecté) et Out (cercle plein) ----
        const float tSecPort = (float)(juce::Time::getMillisecondCounterHiRes() * 0.001);
        const float fillDuration = 0.5f;
        auto drawInPort = [&](int x, int y, bool connected, juce::Colour borderAndFillColour, int toolIndex) {
            float cx = (float)x, cy = (float)y;
            g.setColour(crateBg);
            g.fillEllipse(cx - (float)portRadius, cy - (float)portRadius, (float)(portRadius * 2), (float)(portRadius * 2));
            if (connected) {
                double connTime = mc.getInConnectionTime(recIdx, toolIndex);
                float progress = 1.0f;
                if (connTime >= 0.0) {
                    float elapsed = tSecPort - (float)connTime;
                    progress = (elapsed < 0.0f) ? 0.0f : ((elapsed >= fillDuration) ? 1.0f : (elapsed / fillDuration));
                }
                if (progress > 0.001f) {
                    g.setColour(borderAndFillColour);
                    if (progress >= 0.999f)
                        g.fillEllipse(cx - (float)portRadius, cy - (float)portRadius, (float)(portRadius * 2), (float)(portRadius * 2));
                    else {
                        juce::Path fillPath;
                        float fromRad = juce::MathConstants<float>::pi;
                        float toRad = juce::MathConstants<float>::pi - (float)juce::MathConstants<float>::twoPi * progress;
                        fillPath.addPieSegment(cx - (float)portRadius, cy - (float)portRadius, (float)(portRadius * 2), (float)(portRadius * 2), fromRad, toRad, 0.0f);
                        g.fillPath(fillPath);
                    }
                }
                g.setColour(borderAndFillColour);
            } else {
                g.setColour(juce::Colour(0xff606070));
            }
            g.drawEllipse(cx - (float)portRadius, cy - (float)portRadius, (float)(portRadius * 2), (float)(portRadius * 2), 0.6f);
        };
        auto drawOutPort = [&](int x, int y) {
            g.setColour(juce::Colour(0xff4a7ab8));
            g.fillEllipse((float)(x - portRadius), (float)(y - portRadius), (float)(portRadius * 2), (float)(portRadius * 2));
            g.setColour(juce::Colours::white.withAlpha(0.5f));
            g.drawEllipse((float)(x - portRadius), (float)(y - portRadius), (float)(portRadius * 2), (float)(portRadius * 2), 0.5f);
        };
        drawOutPort(signalPos.x + cardW, signalPos.y + cardH / 2);
        for (int j = 0; j < (int)toolPositions.size(); ++j) {
            int src = mc.getToolInputSource(recIdx, j);
            bool inConnected = (src >= -1);
            juce::Colour inColour = (src == -1) ? crateColourForCategory("SOURCE") : crateColourForCategory(getCategoryForToolIndex(src));
            drawInPort(toolPositions[j].x, toolPositions[j].y + cardH / 2, inConnected, inColour, j);
            drawOutPort(toolPositions[j].x + cardW, toolPositions[j].y + cardH / 2);
        }
        // Mode "tracer un lien" : surligner la sortie sélectionnée (en attente d'une entrée)
        if (mc.secondaryToolBar.selectedToolIndex == 4 && pendingLinkOutputNode_ >= -1) {
            int px, py;
            if (pendingLinkOutputNode_ == -1) {
                px = signalPos.x + cardW;
                py = signalPos.y + cardH / 2;
            } else {
                int i = pendingLinkOutputNode_;
                if (i < (int)toolPositions.size()) {
                    px = toolPositions[i].x + cardW;
                    py = toolPositions[i].y + cardH / 2;
                } else { px = 0; py = 0; }
            }
            const int hlRad = portRadius + 3;
            g.setColour(juce::Colour(0xff90caf9));
            g.fillEllipse((float)(px - hlRad), (float)(py - hlRad), (float)(hlRad * 2), (float)(hlRad * 2));
            g.setColour(juce::Colours::white.withAlpha(0.8f));
            g.drawEllipse((float)(px - hlRad), (float)(py - hlRad), (float)(hlRad * 2), (float)(hlRad * 2), 1.0f);
        }
    }
}

void MainComponent::HomeCanvas::CanvasContent::resized() {}

void MainComponent::HomeCanvas::CanvasContent::mouseDown(const juce::MouseEvent& e)
{
    MainComponent& mc = canvas.parent;
    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size())
        return;
    auto& rec = *mc.recordings[mc.selectedRecordingIdx];
    const int cardW = 168;
    const int cardH = 90;
    const int gap = 16;
    const int portOffset = 8;
    int recIdx = mc.selectedRecordingIdx;
    const int defaultSignalX = canvas.canvasWidth_  / 2 - cardW / 2;
    const int defaultSignalY = canvas.canvasHeight_ / 2 - cardH / 2;

    // Double-clic sur une carte : Signal -> onglet Visualizer ; outil -> fenêtre de paramètres
    if (e.getNumberOfClicks() >= 2 && !e.mods.isRightButtonDown()) {
        juce::Point<int> signalPos;
        { auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1}); signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY); }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }
        juce::Point<int> p = e.getPosition();
        if (juce::Rectangle<int>(signalPos.x, signalPos.y, cardW, cardH).contains(p)) {
            mc.browserTabs.setSelectedIndex(1);
            repaint();
            return;
        }
        for (int i = 0; i < (int)toolPositions.size(); ++i) {
            if (juce::Rectangle<int>(toolPositions[i].x, toolPositions[i].y, cardW, cardH).contains(p)) {
                mc.openToolWindowForIndex(recIdx, i);
                repaint();
                return;
            }
        }
    }

    // Clic droit sur une carte : menu contextuel avec Delete (outils uniquement)
    if (e.mods.isRightButtonDown()) {
        juce::Point<int> signalPos;
        { auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1}); signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY); }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }
        int hitIndex = -2;
        if (juce::Rectangle<int>(signalPos.x, signalPos.y, cardW, cardH).contains(e.getPosition()))
            hitIndex = -1;
        if (hitIndex == -2) {
            for (int i = 0; i < (int)toolPositions.size(); ++i) {
                if (juce::Rectangle<int>(toolPositions[i].x, toolPositions[i].y, cardW, cardH).contains(e.getPosition())) {
                    hitIndex = i;
                    break;
                }
            }
        }
        if (hitIndex >= 0) {
            juce::PopupMenu m;
            m.addItem(1, "Delete", true, false);
            MainComponent* main = &canvas.parent;
            m.showMenuAsync(juce::PopupMenu::Options(), [this, main, recIdx, hitIndex](int result) {
                if (result != 1) return;
                if (main->selectedRecordingIdx < 0 || main->selectedRecordingIdx >= (int)main->recordings.size()) return;
                if (main->selectedRecordingIdx != recIdx) return;
                auto& rec = *main->recordings[recIdx];
                if (hitIndex < 0 || hitIndex >= (int)rec.appliedTools.size()) return;
                main->pushCanvasStateForUndo();
                int oldSize = (int)rec.appliedTools.size();
                rec.appliedTools.erase(rec.appliedTools.begin() + hitIndex);
                auto& posMap = main->toolPositionsOnCanvas;
                posMap.erase({recIdx, hitIndex});
                for (int j = hitIndex + 1; j < oldSize; ++j) {
                    auto it = posMap.find({recIdx, j});
                    if (it != posMap.end()) {
                        posMap[{recIdx, j - 1}] = it->second;
                        posMap.erase(it);
                    }
                }
                auto itSrc = main->toolInputSourceByRecording_.find(recIdx);
                if (itSrc != main->toolInputSourceByRecording_.end()) {
                    auto& oldV = itSrc->second;
                    int oldN = (int)oldV.size();
                    std::vector<int> newV;
                    newV.reserve(oldN - 1);
                    for (int k = 0; k < oldN; ++k) {
                        if (k == hitIndex) continue;
                        int v = oldV[k];
                        if (v == hitIndex) v = -2;
                        else if (v > hitIndex) v--;
                        newV.push_back(v);
                    }
                    main->toolInputSourceByRecording_[recIdx] = std::move(newV);
                }
                juce::MessageManager::callAsync([this, main]() {
                    main->processingStrip.refreshFromCurrentRecording();
                    main->updateVisualizerProcessing();
                    repaint();
                });
            });
        }
        return;
    }

    // Mode "couper un lien" (4e bouton) : clic sur une ligne la déconnecte
    if (mc.secondaryToolBar.selectedToolIndex == 3) {
        juce::Point<int> signalPos;
        { auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1}); signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY); }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }
        const int hitThreshold = 14;
        juce::Point<int> pt = e.getPosition();
        auto pointNearCurve = [&pt, hitThreshold, portOffset](juce::Point<int> fromPort, juce::Point<int> toPort) -> bool {
            float ax = (float)(fromPort.x + portOffset); float ay = (float)fromPort.y;
            float bx = (float)(toPort.x - portOffset); float by = (float)toPort.y;
            float midX = (ax + bx) * 0.5f; float midY = (ay + by) * 0.5f;
            for (int s = 0; s <= 24; ++s) {
                float t = (float)s / 24.0f;
                float u = 1.0f - t;
                float x1 = u*u*ax + 2*u*t*midX + t*t*midX; float y1 = u*u*ay + 2*u*t*ay + t*t*midY;
                if ((pt.x - (int)x1) * (pt.x - (int)x1) + (pt.y - (int)y1) * (pt.y - (int)y1) <= hitThreshold * hitThreshold) return true;
                float x2 = u*u*midX + 2*u*t*midX + t*t*bx; float y2 = u*u*midY + 2*u*t*by + t*t*by;
                if ((pt.x - (int)x2) * (pt.x - (int)x2) + (pt.y - (int)y2) * (pt.y - (int)y2) <= hitThreshold * hitThreshold) return true;
            }
            return false;
        };
        juce::Point<int> signalOut(signalPos.x + cardW, signalPos.y + cardH / 2);
        for (int j = 0; j < (int)toolPositions.size(); ++j) {
            int src = mc.getToolInputSource(recIdx, j);
            if (src < -1) continue;
            juce::Point<int> fromPort = (src == -1) ? signalOut : juce::Point<int>(toolPositions[src].x + cardW, toolPositions[src].y + cardH / 2);
            juce::Point<int> toPort(toolPositions[j].x, toolPositions[j].y + cardH / 2);
            if (pointNearCurve(fromPort, toPort)) {
                mc.pushCanvasStateForUndo();
                mc.setToolInputSource(recIdx, j, -2);
                repaint(); mc.updateVisualizerProcessing(); return;
            }
        }
        return;
    }

    // Mode "tracer un lien" (5e bouton) : clic sortie puis entrée pour rétablir un lien (sortie→entrée uniquement, paires adjacentes)
    if (mc.secondaryToolBar.selectedToolIndex == 4) {
        juce::Point<int> signalPos;
        { auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1}); signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY); }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }
        const int portHitRadius = 8;
        auto pt = e.getPosition();
        auto hitPort = [&pt, portHitRadius](int cx, int cy) {
            int dx = pt.x - cx, dy = pt.y - cy;
            return dx * dx + dy * dy <= portHitRadius * portHitRadius;
        };

        if (pendingLinkOutputNode_ >= -1) {
            // Second clic : doit être sur une entrée (sortie→entrée uniquement)
            for (int j = 0; j < (int)toolPositions.size(); ++j) {
                int inX = toolPositions[j].x, inY = toolPositions[j].y + cardH / 2;
                if (!hitPort(inX, inY)) continue;
                int source = (pendingLinkOutputNode_ == -1) ? -1 : pendingLinkOutputNode_;
                mc.pushCanvasStateForUndo();
                mc.setToolInputSource(recIdx, j, source);
                mc.updateVisualizerProcessing();
                pendingLinkOutputNode_ = -2;
                repaint();
                return;
            }
            // Clic sur une sortie : changer la source
            if (hitPort(signalPos.x + cardW, signalPos.y + cardH / 2)) {
                pendingLinkOutputNode_ = -1;
                repaint();
                return;
            }
            for (int i = 0; i < (int)toolPositions.size(); ++i) {
                if (hitPort(toolPositions[i].x + cardW, toolPositions[i].y + cardH / 2)) {
                    pendingLinkOutputNode_ = i;
                    repaint();
                    return;
                }
            }
            // Clic ailleurs : annuler
            pendingLinkOutputNode_ = -2;
            repaint();
            return;
        }

        // Premier clic : doit être sur une sortie (interdire entrée comme source)
        if (hitPort(signalPos.x + cardW, signalPos.y + cardH / 2)) {
            pendingLinkOutputNode_ = -1;
            repaint();
            return;
        }
        for (int i = 0; i < (int)toolPositions.size(); ++i) {
            if (hitPort(toolPositions[i].x + cardW, toolPositions[i].y + cardH / 2)) {
                pendingLinkOutputNode_ = i;
                repaint();
                return;
            }
        }
        return;
    }

    // Mode "déplacer" = premier bouton (index 0) ; sinon les cases sont figées
    const bool canMoveCards = (mc.secondaryToolBar.selectedToolIndex == 0);

    if (canMoveCards) {
        juce::Point<int> pos;
        auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1});
        pos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY);
        if (juce::Rectangle<int>(pos.x, pos.y, cardW, cardH).contains(e.getPosition())) {
            mc.pushCanvasStateForUndo();
            draggedToolIndex = -1;
            dragStartPos = pos;
            dragStartMousePos = e.getPosition();
            lastPanPos = e.getPosition();
            skipFirstDragFrame_ = true;
            return;
        }
    }

    if (canMoveCards) {
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            juce::Point<int> pos;
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            if (it != mc.toolPositionsOnCanvas.end())
                pos = it->second;
            else
                pos = {80 + (i + 1) * (cardW + gap), 80};
            if (juce::Rectangle<int>(pos.x, pos.y, cardW, cardH).contains(e.getPosition())) {
                mc.pushCanvasStateForUndo();
                draggedToolIndex = i;
                dragStartPos = pos;
                dragStartMousePos = e.getPosition();
                lastPanPos = e.getPosition();
                skipFirstDragFrame_ = true;
                return;
            }
        }
    }
    if (e.mods.isShiftDown()) {
        canvas.cancelPanAndFitAnimation();
        isPanning = true;
        isPanningWithToolButton_ = false;
        lastPanPos = e.getPosition();
        panVelX_ = 0.0f;
        panVelY_ = 0.0f;
    } else if (mc.secondaryToolBar.selectedToolIndex == 1) {
        // Second button (pan) selected: drag to move in 2D plane (left-right, up-down)
        canvas.cancelPanAndFitAnimation();
        isPanning = true;
        isPanningWithToolButton_ = true;
        lastPanPos = e.getPosition();
        panVelX_ = 0.0f;
        panVelY_ = 0.0f;
    }
}

void MainComponent::HomeCanvas::CanvasContent::mouseDrag(const juce::MouseEvent& e)
{
    MainComponent& mc = canvas.parent;
    const bool canMoveCards = (mc.secondaryToolBar.selectedToolIndex == 0);

    if ((draggedToolIndex >= 0 || draggedToolIndex == -1) && canMoveCards) {
        int recIdx = mc.selectedRecordingIdx;
        if (recIdx >= 0 && recIdx < (int)mc.recordings.size()) {
            // Ignorer la première frame de drag (souvent mauvaise coord.) pour éviter téléportation
            if (skipFirstDragFrame_) {
                skipFirstDragFrame_ = false;
                dragStartMousePos = e.getPosition();
                const int defSx = canvas.canvasWidth_  / 2 - 84;
                const int defSy = canvas.canvasHeight_ / 2 - 45;
                dragStartPos = mc.toolPositionsOnCanvas.count({recIdx, draggedToolIndex})
                    ? mc.toolPositionsOnCanvas[{recIdx, draggedToolIndex}]
                    : (draggedToolIndex == -1 ? juce::Point<int>(defSx, defSy) : juce::Point<int>(80 + (draggedToolIndex + 1) * (168 + 16), 80));
            } else {
                juce::Point<int> delta = e.getPosition() - dragStartMousePos;
                juce::Point<int> newPos = dragStartPos + delta;
                newPos.x = juce::jlimit(0, getWidth() - 168, newPos.x);
                newPos.y = juce::jlimit(0, getHeight() - 90, newPos.y);
                mc.toolPositionsOnCanvas[{recIdx, draggedToolIndex}] = newPos;
                dragStartPos = newPos;
                dragStartMousePos = e.getPosition();
            }
            repaint();
        }
    } else if (isPanning) {
        juce::Point<int> delta = e.getPosition() - lastPanPos;
        int level = isPanningWithToolButton_
            ? juce::jlimit(1, 16, canvas.parent.getPanButtonSensitivityFactor())
            : juce::jlimit(1, 16, canvas.parent.getPanSensitivityFactor());
        int factor = 17 - level;  // 1 = faible -> factor 16 ; 16 = forte -> factor 1
        float appliedX = (float)(-delta.x) / (float)factor;
        float appliedY = (float)(-delta.y) / (float)factor;
        canvas.addViewPan((int)appliedX, (int)appliedY);
        // Lissage de la vélocité pour inertie fluide au relâchement
        const float smooth = 0.35f;
        panVelX_ = panVelX_ * (1.0f - smooth) + appliedX * smooth;
        panVelY_ = panVelY_ * (1.0f - smooth) + appliedY * smooth;
        lastPanPos = e.getPosition();
    }
}

void MainComponent::HomeCanvas::CanvasContent::mouseUp(const juce::MouseEvent&)
{
    if (isPanning && (std::abs(panVelX_) >= 0.3f || std::abs(panVelY_) >= 0.3f))
        canvas.startPanInertia(panVelX_, panVelY_);
    panVelX_ = 0.0f;
    panVelY_ = 0.0f;
    isPanning = false;
    isPanningWithToolButton_ = false;
    draggedToolIndex = -2;
    skipFirstDragFrame_ = false;
}

void MainComponent::HomeCanvas::CanvasContent::mouseMove(const juce::MouseEvent& e)
{
    MainComponent& mc = canvas.parent;
    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size()) {
        setMouseCursor(juce::MouseCursor::NormalCursor);
        return;
    }
    const bool canMoveCards = (mc.secondaryToolBar.selectedToolIndex == 0);
    const bool panToolSelected = (mc.secondaryToolBar.selectedToolIndex == 1);
    auto& rec = *mc.recordings[mc.selectedRecordingIdx];
    const int cardW = 168;
    const int cardH = 90;
    const int gap = 16;
    int recIdx = mc.selectedRecordingIdx;
    juce::Point<int> p = e.getPosition();

    const int defaultSignalX = canvas.canvasWidth_  / 2 - cardW / 2;
    const int defaultSignalY = canvas.canvasHeight_ / 2 - cardH / 2;
    if (canMoveCards) {
        {
            juce::Point<int> pos;
            auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1});
            pos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY);
            if (juce::Rectangle<int>(pos.x, pos.y, cardW, cardH).contains(p)) {
                setMouseCursor(juce::MouseCursor::DraggingHandCursor);
                return;
            }
        }

        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            juce::Point<int> pos;
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            if (it != mc.toolPositionsOnCanvas.end())
                pos = it->second;
            else
                pos = {80 + (i + 1) * (cardW + gap), 80};
            if (juce::Rectangle<int>(pos.x, pos.y, cardW, cardH).contains(p)) {
                setMouseCursor(juce::MouseCursor::DraggingHandCursor);
                return;
            }
        }
    }
    // Curseur "main" pour pan quand le second bouton (pan 2D) est sélectionné
    if (panToolSelected) {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        return;
    }
    setMouseCursor(juce::MouseCursor::NormalCursor);
}

void MainComponent::HomeCanvas::CanvasContent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (canvas.getParentComponent() != nullptr)
        canvas.mouseWheelMove(e.getEventRelativeTo(&canvas), w);
}

bool MainComponent::HomeCanvas::CanvasContent::isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails&)
{
    return canvas.parent.selectedRecordingIdx >= 0;
}

void MainComponent::HomeCanvas::CanvasContent::itemDragEnter(const juce::DragAndDropTarget::SourceDetails&)
{
    repaint();
}

void MainComponent::HomeCanvas::CanvasContent::itemDragExit(const juce::DragAndDropTarget::SourceDetails&)
{
    repaint();
}

void MainComponent::HomeCanvas::CanvasContent::itemDropped(const juce::DragAndDropTarget::SourceDetails& dragSourceDetails)
{
    MainComponent& mc = canvas.parent;
    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size())
        return;
    mc.pushCanvasStateForUndo();
    juce::String toolName = dragSourceDetails.description.toString();
    juce::Point<int> dropPos = dragSourceDetails.localPosition;

    double initialVal = 50.0;
    if (toolName == "LOW PASS") initialVal = 0.0;
    else if (toolName == "HIGH PASS") initialVal = 1.0;
    else if (toolName == "NOTCH") initialVal = 50.0;
    else if (toolName == "BAND B1" || toolName == "BAND B2") initialVal = 1.0;
    else if (toolName == "FILTER PRO") initialVal = 50.0;
    else if (toolName == "RE-REF") initialVal = -1.0; // -1 = moyenne (CAR)
    else if (toolName == "SIGNAL PROCESSOR") initialVal = 1.0;
    else if (toolName == "SENSOR HEALTH CHECK") initialVal = 1.0;
    else if (toolName == "STATSS") initialVal = 1.0;
    else if (toolName == "Exponent") initialVal = 1.0;

    if (toolName == "NOTCH") {
        Recording::ToolInstance notchTool;
        notchTool.name = "NOTCH";
        notchTool.value = 50.0;
        notchTool.filterType = "Notch";
        notchTool.order = 1;
        notchTool.q = 30.0f;
        mc.recordings[mc.selectedRecordingIdx]->appliedTools.push_back(notchTool);
    } else if (toolName == "BAND B1" || toolName == "BAND B2") {
        mc.recordings[mc.selectedRecordingIdx]->appliedTools.push_back({toolName, initialVal});
    } else
        mc.recordings[mc.selectedRecordingIdx]->appliedTools.push_back({toolName, initialVal});
    int recIdx = mc.selectedRecordingIdx;
    mc.ensureToolInputSourceSize(recIdx);
    int toolIdx = (int)mc.recordings[recIdx]->appliedTools.size() - 1;
    mc.toolPositionsOnCanvas[{recIdx, toolIdx}] = dropPos;

    mc.processingStrip.refreshFromCurrentRecording();
    mc.updateVisualizerProcessing();

    auto openToolWindows = [this, &mc, recIdx, toolIdx](const juce::String& name) {
        if (name == "NOTCH") {
            auto* newWindow = new NotchWindow(name, mc.recordings[recIdx].get());
            if (auto* content = dynamic_cast<NotchWindow::ContentComponent*>(newWindow->getContentComponent())) {
                content->setNotchToolIndex(toolIdx);
                content->setRecording(mc.recordings[recIdx].get());
            }
            newWindow->onParameterChanged = [this, newWindow]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
                if (auto* bandContent = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
                {
                    const float low = bandContent->getBandFreqLow();
                    const float high = bandContent->getBandFreqHigh();
                    for (auto* topoWin : canvas.parent.testWindows)
                        if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                            topoContent->setActiveBand(low, high);
                }
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.notchWindows.removeObject(newWindow); });
            };
            mc.notchWindows.add(newWindow);
        } else if (name == "BAND B1" || name == "BAND B2") {
            auto* newWindow = new BandB1Window(name, mc.recordings[recIdx].get());
            if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent())) {
                content->setBandB1ToolIndex(toolIdx);
                auto* rec = mc.recordings[recIdx].get();
                content->setRecording(rec);
                if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                    content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
                if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                    content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
                updateBandB2ZScorePsd(rec, content);
            }
            newWindow->onParameterChanged = [this]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
            };
            newWindow->onBandListChanged = [&mc]() { mc.processingStrip.refreshFromCurrentRecording(); };
            if (name == "BAND B2")
            {
                newWindow->getBandB2ThresholdMode = [&mc]() { return mc.getBandB2ThresholdMode(); };
                newWindow->onBandB2ThresholdModeChanged = [&mc](Recording::BandB2ThresholdMode m) {
                    mc.setBandB2ThresholdMode(m);
                    if (mc.selectedRecordingIdx >= 0) mc.updateVisualizerProcessing();
                };
                newWindow->getBandB2ThresholdPercent = [&mc](int toolIndex) -> float {
                    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size()) return -1.0f;
                    Recording* rec = mc.recordings[mc.selectedRecordingIdx].get();
                    if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return -1.0f;
                    if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return -1.0f;
                    const float minF = 0.5f, maxF = 80.0f;
                    double totalPower = 0.0;
                    for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                        if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                            totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                    if (totalPower <= 0.0) return -1.0f;
                    const float thresholdDb = rec->appliedTools[toolIndex].thresholdDb;
                    double thresholdPower = std::pow(10.0, (double)thresholdDb * 0.1);
                    return (float)(100.0 * thresholdPower / totalPower);
                };
                newWindow->onBandB2ThresholdPercentChanged = [&mc](int toolIndex, float percent) {
                    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size()) return;
                    Recording* rec = mc.recordings[mc.selectedRecordingIdx].get();
                    if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return;
                    if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return;
                    const float minF = 0.5f, maxF = 80.0f;
                    double totalPower = 0.0;
                    for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                        if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                            totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                    if (totalPower <= 0.0) return;
                    double thresholdPower = (double)(juce::jlimit(0.0f, 100.0f, percent) / 100.0f) * totalPower;
                    float dB = (thresholdPower > 1e-30) ? (float)(10.0 * std::log10(thresholdPower)) : -70.0f;
                    rec->appliedTools[toolIndex].thresholdDb = juce::jlimit(-68.0f, 96.0f, dB);  // plafond aligné avec BandB1Window kThresholdDbMax
                    if (mc.selectedRecordingIdx >= 0) mc.updateVisualizerProcessing();
                };
                newWindow->onPsdBaselineChanged = [&mc, newWindow](double startSec, double endSec) {
                    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size()) return;
                    Recording* rec = mc.recordings[mc.selectedRecordingIdx].get();
                    if (!rec) return;
                    rec->psdBaselineStartSec = startSec;
                    rec->psdBaselineEndSec = endSec;
                    auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent());
                    if (content) { updateBandB2ZScorePsd(rec, content); content->repaint(); }
                };
            }
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.bandB1Windows.removeObject(newWindow); });
            };
            mc.bandB1Windows.add(newWindow);
        } else if (name == "LOW PASS" || name == "HIGH PASS" || name == "FILTER PRO") {
            auto* newWindow = new FilterParametersWindow(name);
            if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                content->setRecording(mc.recordings[recIdx].get());
            newWindow->onParameterChanged = [this, name, newWindow, toolIdx]() {
                if (canvas.parent.selectedRecordingIdx >= 0) {
                    canvas.parent.pushCanvasStateForUndo();
                    auto& rec = *canvas.parent.recordings[canvas.parent.selectedRecordingIdx];
                    if (toolIdx >= 0 && toolIdx < (int)rec.appliedTools.size()) {
                        auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent());
                        if (content) {
                            auto& tool = rec.appliedTools[toolIdx];
                            tool.filterType = (name == "FILTER PRO") ? content->typeSelector.getText() : name;
                            tool.order = content->settings.filterOrder;
                            tool.q = content->settings.filterQ;
                            tool.gain = content->settings.filterGain;
                            tool.slope = content->settings.filterSlope;
                            tool.value = content->settings.filterCutoff;
                        }
                    }
                    canvas.parent.updateVisualizerProcessing();
                }
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.filterWindows.removeObject(newWindow); });
            };
            mc.filterWindows.add(newWindow);
        } else if (name == "RE-REF") {
            auto* newWindow = new ReRefWindow(name, mc.recordings[recIdx].get());
            if (auto* content = dynamic_cast<ReRefWindow::ContentComponent*>(newWindow->getContentComponent()))
            {
                content->setRecording(mc.recordings[recIdx].get());
                content->setToolIndex(toolIdx);
            }
            newWindow->onParameterChanged = [this]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
            };
            newWindow->onTopoBandSelected = [&mc](float lowHz, float highHz) {
                for (auto* topoWin : mc.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setActiveBand(lowHz, highHz);
            };
            newWindow->onLinesToggled = [&mc](bool show) {
                for (auto* topoWin : mc.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setShowContaminationLinesAfter(show);
            };
            newWindow->onDeltaHeadToggled = [&mc](bool show) {
                for (auto* topoWin : mc.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setShowDeltaHead(show);
            };
            newWindow->onVisualBypassChanged = [&mc, recIdx, toolIdx](bool enabled) {
                mc.toolVisualBypassByRecAndTool_[{ recIdx, toolIdx }] = enabled;
                if (mc.selectedRecordingIdx >= 0) mc.updateVisualizerProcessing();
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.reRefWindows.removeObject(newWindow); });
            };
            mc.reRefWindows.add(newWindow);
        } else if (name == "SIGNAL PROCESSOR") {
            auto* newWindow = new SignalProcessorWindow(name, mc.recordings[recIdx].get());
            newWindow->onParameterChanged = [this]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.signalProcessorWindows.removeObject(newWindow); });
            };
            mc.signalProcessorWindows.add(newWindow);
        } else if (name == "SENSOR HEALTH CHECK") {
            auto* newWindow = new SensorHealthCheckWindow(name, mc.recordings[recIdx].get());
            newWindow->onParameterChanged = [this]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.sensorHealthCheckWindows.removeObject(newWindow); });
            };
            mc.sensorHealthCheckWindows.add(newWindow);
        } else if (name == "STATSS") {
            auto* newWindow = new StatssWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.statssWindows.removeObject(newWindow); });
            };
            mc.statssWindows.add(newWindow);
        } else if (name == "TEMPLATE") {
            auto* newWindow = new TemplateWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.templateWindows.removeObject(newWindow); });
            };
            mc.templateWindows.add(newWindow);
        } else if (name == "Exponent") {
            auto* newWindow = new TestWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.testWindows.removeObject(newWindow); });
            };
            mc.testWindows.add(newWindow);
        }
    };
    openToolWindows(toolName);
    repaint();
}

//==============================================================================
MainComponent::SideBar::SideBar(MainComponent& p) : parent(p), recordingList(p)
{
    addAndMakeVisible(sidebarTabs);
    sidebarTabs.addTab("FILES", juce::Colours::transparentBlack, &recordingList, false);
    sidebarTabs.addTab("TOOLS", juce::Colours::transparentBlack, &toolbox, false);
    sidebarTabs.setTabBarDepth(60);  // Barre FILES/TOOLS x2
    sidebarTabs.setLookAndFeel(&parent.modernLookAndFeel);
}

void MainComponent::SideBar::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(juce::Colours::black.withAlpha(0.4f));
    g.fillRect(bounds);
    g.setColour(juce::Colours::white.withAlpha(0.05f));
    g.drawVerticalLine((int)bounds.getRight() - 1, 0, bounds.getBottom());
}

void MainComponent::SideBar::resized()
{
    sidebarTabs.setBounds(getLocalBounds());
    parent.sideBarWidth = getWidth();
    parent.resized();
}

void MainComponent::SideBar::mouseDown(const juce::MouseEvent&) {}
void MainComponent::SideBar::mouseDrag(const juce::MouseEvent&) {}

void MainComponent::SideBar::RecordingList::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    int y = 10;
    for (int i = 0; i < (int)parent.recordings.size(); ++i) {
        auto& rec = parent.recordings[i];
        bool isSelected = (i == parent.selectedRecordingIdx);
        
        juce::Rectangle<int> itemArea(5, y, (int)bounds.getWidth() - 10, 40);
        if (isSelected) {
            g.setColour(juce::Colours::white.withAlpha(0.1f));
            g.fillRoundedRectangle(itemArea.toFloat(), 4.0f);
        }

        g.setColour(isSelected ? juce::Colours::white : juce::Colours::white.withAlpha(0.4f));
        g.setFont(juce::FontOptions(12.0f, isSelected ? juce::Font::bold : juce::Font::plain));
        g.drawText(rec->fileName, itemArea.reduced(8, 0), juce::Justification::centredLeft, true);
        
        y += 45;
    }
}

void MainComponent::SideBar::RecordingList::mouseDown(const juce::MouseEvent& e)
{
    int y = 10;
    for (int i = 0; i < (int)parent.recordings.size(); ++i) {
        juce::Rectangle<int> itemArea(5, y, getWidth() - 10, 40);
        if (itemArea.contains(e.getPosition())) {
            if (e.mods.isRightButtonDown()) {
                juce::PopupMenu m;
                m.addItem(1, "Unload Recording");
                m.showMenuAsync(juce::PopupMenu::Options(), [this, i](int result) {
                    if (result == 1) parent.deleteRecording(i);
                });
            } else {
                parent.selectRecording(i);
            }
            break;
        }
        y += 45;
    }
}

//==============================================================================
MainComponent::EEGVisualizer::EEGVisualizer()
{
    scrollBar.setColour (juce::ScrollBar::backgroundColourId, juce::Colours::transparentBlack);
    scrollBar.setColour (juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha (0.15f));
    addAndMakeVisible (scrollBar);
    scrollBar.addListener (this);

    vScrollBar.setColour (juce::ScrollBar::backgroundColourId, juce::Colours::transparentBlack);
    vScrollBar.setColour (juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha (0.15f));
    addAndMakeVisible (vScrollBar);
    vScrollBar.addListener (this);

    clearData();
}

void MainComponent::EEGVisualizer::clearData()
{
    channels.clear();
    rawChannels.clear();
    markers.clear();
    totalDuration = 0.0;
    visibleStartTime = 0.0;
    vScrollOffset = 0;
    totalSamples = 0;
    scrollBar.setRangeLimits (0.0, 0.0);
    vScrollBar.setRangeLimits (0.0, 0.0);
    repaint();
}

void MainComponent::EEGVisualizer::loadFromRecording(const Recording& rec)
{
    clearData();
    rawChannels = rec.channels;
    channels = rec.channels; // Initial copy
    markers = rec.markers;
    totalDuration = rec.totalDuration;
    totalSamples = rec.totalSamples;
    sampleRate = rec.sampleRate;
    
    // Fermer l'éditeur si ouvert
    if (channelNameEditor != nullptr)
    {
        channelNameEditor.reset();
        editingChannelIndex = -1;
    }
    
    updateProcessing(rec.appliedTools);
    
    scrollBar.setRangeLimits(0.0, totalDuration);
    scrollBar.setCurrentRange(juce::Range<double>(0.0, juce::jmin(10.0, totalDuration)));
    
    int numGaps = groupingSize > 0 ? (int)(channels.size() - 1) / groupingSize : 0;
    vScrollBar.setRangeLimits(0.0, (double)channels.size() + (double)numGaps * 1.5);
    vScrollBar.setCurrentRange(juce::Range<double>(0.0, juce::jmin(vScrollBar.getRangeLimit().getEnd(), 8.0)));
    repaint();
}

void MainComponent::EEGVisualizer::updateChannelsOnly(const std::vector<Recording::Channel>& newChannels)
{
    if (newChannels.size() != channels.size()) return;
    for (size_t i = 0; i < channels.size(); ++i)
        channels[i].samples = newChannels[i].samples;
    repaint();
}

void MainComponent::EEGVisualizer::updateProcessing(const std::vector<Recording::ToolInstance>& /*tools*/)
{
    // Le traitement est maintenant géré en arrière-plan via runBackgroundProcessing dans MainComponent
}

void MainComponent::EEGVisualizer::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto vizArea = bounds.removeFromBottom(bounds.getHeight() - 0);
    vizArea.removeFromBottom(20); vizArea.removeFromRight(20);
    
    juce::ColourGradient gradient (juce::Colour (0xff1a1a1a), vizArea.getCentre(), juce::Colour (0xff0a0a0a), { 0.0f, 0.0f }, true);
    g.setGradientFill (gradient); g.fillRect (vizArea);
    
    // --- Grilles d'arrière-plan ---
    if (gridStyle > 0)
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        auto r = vizArea.reduced(5);
        
        if (gridStyle == 1) { // Dotted
            for (float x = r.getX(); x < r.getRight(); x += 30)
                for (float y = r.getY(); y < r.getBottom(); y += 30)
                    g.fillEllipse (x-1, y-1, 2, 2);
        }
        else if (gridStyle == 2) { // Fine Mesh
            for (float x = r.getX(); x < r.getRight(); x += 20) g.drawVerticalLine ((int)x, r.getY(), r.getBottom());
            for (float y = r.getY(); y < r.getBottom(); y += 20) g.drawHorizontalLine ((int)y, r.getX(), r.getRight());
        }
        else if (gridStyle == 3) { // Technical
            g.setColour (juce::Colours::white.withAlpha (0.03f));
            for (float x = r.getX(); x < r.getRight(); x += 10) g.drawVerticalLine ((int)x, r.getY(), r.getBottom());
            g.setColour (juce::Colours::white.withAlpha (0.1f));
            for (float x = r.getX(); x < r.getRight(); x += 100) g.drawVerticalLine ((int)x, r.getY(), r.getBottom());
        }
        else if (gridStyle == 4) { // Blueprint
            g.setColour (juce::Colours::cyan.withAlpha (0.05f));
            for (float x = r.getX(); x < r.getRight(); x += 40) g.drawVerticalLine ((int)x, r.getY(), r.getBottom());
            for (float y = r.getY(); y < r.getBottom(); y += 40) g.drawHorizontalLine ((int)y, r.getX(), r.getRight());
        }
        else if (gridStyle == 5) { // Crosshairs
            for (float x = r.getX(); x < r.getRight(); x += 50)
                for (float y = r.getY(); y < r.getBottom(); y += 50) {
                    g.drawHorizontalLine ((int)y, x-3, x+3); g.drawVerticalLine ((int)x, y-3, y+3);
                }
        }
        else if (gridStyle == 6) { // Scanlines
            for (float y = r.getY(); y < r.getBottom(); y += 4) g.drawHorizontalLine ((int)y, r.getX(), r.getRight());
        }
        else if (gridStyle == 7) { // Isometric
            for (float i = -r.getHeight(); i < r.getWidth(); i += 40) {
                g.drawLine (r.getX() + i, r.getY(), r.getX() + i + r.getHeight(), r.getBottom(), 0.5f);
                g.drawLine (r.getX() + i + r.getHeight(), r.getY(), r.getX() + i, r.getBottom(), 0.5f);
            }
        }
        else if (gridStyle == 8) { // Vertical Strips
            for (float x = r.getX(); x < r.getRight(); x += 60) {
                g.setColour (juce::Colours::white.withAlpha (0.02f));
                g.fillRect (x, r.getY(), 30.0f, r.getHeight());
            }
        }
        else if (gridStyle == 9) { // Large Blocks
            for (float x = r.getX(); x < r.getRight(); x += 100)
                for (float y = r.getY(); y < r.getBottom(); y += 100)
                    g.drawRect (x, y, 100.0f, 100.0f, 0.2f);
        }
        else if (gridStyle == 10) { // Radar Circles (subtle)
            auto center = r.getCentre();
            for (float rad = 50; rad < 800; rad += 100)
                g.drawEllipse (center.x - rad, center.y - rad, rad*2, rad*2, 0.5f);
        }
    }
    
    juce::Image bg = juce::ImageCache::getFromMemory (BinaryData::back_png, BinaryData::back_pngSize);
    if (bg.isValid()) {
        float w = vizArea.getWidth() * 0.35f; float h = (float)bg.getHeight() * (w / (float)bg.getWidth());
        g.setOpacity (0.1f); g.drawImageWithin (bg, (int)((vizArea.getWidth()-w)/2.0f), (int)((vizArea.getHeight()-h)/2.0f), (int)w, (int)h, juce::RectanglePlacement::centred);
    }
    
    float inset = 60.0f; auto wall = vizArea.reduced (inset);
    g.setColour (juce::Colours::white.withAlpha (0.02f));
    g.drawLine (0, 0, wall.getX(), wall.getY(), 0.5f); g.drawLine (vizArea.getWidth(), 0, wall.getRight(), wall.getY(), 0.5f);
    g.drawLine (0, vizArea.getHeight(), wall.getX(), wall.getBottom(), 0.5f); g.drawLine (vizArea.getWidth(), vizArea.getHeight(), wall.getRight(), wall.getBottom(), 0.5f);
    g.drawRect (wall, 0.5f);
    
    if (channels.empty()) {
        g.setColour (juce::Colours::white.withAlpha (0.2f)); g.setFont (juce::FontOptions (16.0f));
        g.drawText ("LOAD DATA TO START VISUALIZATION", vizArea, juce::Justification::centred);
        return;
    }

    // --- Barre temporelle en haut ---
    auto timelineArea = vizArea.removeFromTop (25);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRect (timelineArea);
    g.setColour (juce::Colours::white.withAlpha (0.1f));
    g.drawHorizontalLine ((int)timelineArea.getBottom(), vizArea.getX(), vizArea.getRight());

    float signalStartX = vizArea.getX() + 70.0f;
    float pixelsPerSecond = timeScale;
    double endTime = visibleStartTime + (vizArea.getWidth() - 70.0f) / pixelsPerSecond;

    g.setFont (juce::FontOptions ("Consolas", 10.0f, juce::Font::plain));
    for (double t = std::floor(visibleStartTime); t <= endTime; t += 1.0) {
        if (t < 0) continue;
        float x = signalStartX + (float)(t - visibleStartTime) * pixelsPerSecond;
        if (x >= signalStartX && x <= vizArea.getRight()) {
            g.setColour (juce::Colours::white.withAlpha (0.3f));
            g.drawVerticalLine ((int)x, timelineArea.getY() + 15, timelineArea.getBottom());
            g.setColour (juce::Colours::white.withAlpha (0.5f));
            g.drawText (juce::String (t, 1) + "s", (int)x + 2, (int)timelineArea.getY() + 2, 40, 15, juce::Justification::topLeft);
        }
    }
    // --------------------------------

    float defaultChanHeight = 80.0f;
    float chanHeight = defaultChanHeight * verticalZoom;
    float gapHeight = chanHeight * 1.5f; // Espace très conséquent (150% d'un canal)
    int numVisibleChans = (int)(vizArea.getHeight() / chanHeight) + 1;
    int startIdx = (int)(visibleStartTime * sampleRate);
    int numSamplesToDraw = (int)(vizArea.getWidth() / (timeScale / (float)sampleRate));

    for (int i = vScrollOffset; i < (int)channels.size(); ++i) {
        float yOffset = (float)(i - vScrollOffset) * chanHeight;
        
        // Ajouter les espaces de groupement
        if (groupingSize > 0) {
            int numGapsBeforeVisible = vScrollOffset / groupingSize;
            int numGapsBeforeCurrent = i / groupingSize;
            yOffset += (float)(numGapsBeforeCurrent - numGapsBeforeVisible) * gapHeight;
        }

        juce::Rectangle<float> chanArea (vizArea.getX(), vizArea.getY() + yOffset, vizArea.getWidth(), chanHeight);
        if (chanArea.getY() >= vizArea.getBottom()) break;
        if (chanArea.getBottom() <= vizArea.getY()) continue;

        float centerY = chanArea.getCentreY();
        g.setColour (juce::Colours::white.withAlpha (0.03f)); g.drawHorizontalLine ((int)chanArea.getBottom(), vizArea.getX(), vizArea.getRight());
        
        // Zone du nom du canal
        auto nameArea = juce::Rectangle<int>(vizArea.getX() + 8, (int)chanArea.getY(), 60, (int)chanHeight);
        
        // Ne pas dessiner le nom si on est en train de l'éditer
        if (editingChannelIndex != i)
        {
        g.setColour (juce::Colours::white.withAlpha (0.5f)); g.setFont (juce::FontOptions ("Consolas", 11.0f, juce::Font::plain));
            g.drawText (channels[i].name, nameArea, juce::Justification::centredLeft);
        }
        
        // Calculate visible sample range
        int endIdx = juce::jmin(startIdx + (int)(vizArea.getWidth() / (timeScale / (float)sampleRate)), (int)channels[i].samples.size());
        int numVisibleSamples = endIdx - startIdx;

        if (numVisibleSamples <= 0) continue;

        // Adaptive Downsampling Strategy:
        // If there are more samples than pixels, draw min/max within each pixel range.
        // Otherwise, draw all samples.
        int numPixelsToDraw = (int)(vizArea.getWidth() - 70.0f); // Number of horizontal pixels available for signal
        float pixelsPerSample = timeScale / (float)sampleRate;

        juce::Path p;
        bool firstPoint = true;

        // Calculate mean for baseline correction.
        float sumVisibleSamples = 0.0f;
        if (numVisibleSamples > 0) {
            for (int idx = startIdx; idx < endIdx; ++idx)
            {
                sumVisibleSamples += channels[i].samples[idx];
            }
        }
        float meanVisibleSamples = (numVisibleSamples > 0) ? (sumVisibleSamples / (float)numVisibleSamples) : 0.0f;
        
        // Recalculate maxAbs for the visible range *after* baseline correction for dynamic gain.
        float maxAbsVisibleRangeCorrected = 0.00001f;
        if (numVisibleSamples > 0) {
            for (int idx = startIdx; idx < endIdx; ++idx)
            {
                maxAbsVisibleRangeCorrected = juce::jmax(maxAbsVisibleRangeCorrected, std::abs(channels[i].samples[idx] - meanVisibleSamples));
            }
        }

        // Dynamic gain adjustment: Target a certain display height for the peak-to-peak range
        // This is the desired visual height the signal should occupy at amplitudeMultiplier = 1.0
        float desiredVisualHeightAtDefaultZoom = chanHeight * 0.7f; // e.g., 70% of channel height
        float currentPeakToPeakRange = maxAbsVisibleRangeCorrected * 2.0f;

        // Ensure currentPeakToPeakRange is never zero to prevent division by zero and provide a base sensitivity
        if (currentPeakToPeakRange < 0.0001f) currentPeakToPeakRange = 0.0001f; 

        // Calculate a base gain based on the desired visual height at default zoom
        float baseGain = desiredVisualHeightAtDefaultZoom / currentPeakToPeakRange;

        // Apply the user's amplitude multiplier
        float finalGain = baseGain * amplitudeMultiplier;

        // Introduce a minimum visual height in pixels for signals to ensure they are always visible
        // even if the actual signal range is extremely small. This prevents "flat line" issues.
        float minPixelSignalHeight = 5.0f; // Minimum 5 pixels for the peak-to-peak to be rendered
        float minGainForVisibility = minPixelSignalHeight / currentPeakToPeakRange;
        
        // Ensure finalGain is at least this minimum to prevent flat lines
        finalGain = juce::jmax(finalGain, minGainForVisibility);

        // Clamp the final gain to prevent signals from excessively overlapping other channels.
        // This limit acts as a hard ceiling for visual clutter, but still allows user control up to this point.
        float maxAllowedOverallVisualHeight = chanHeight * 0.95f; // e.g., 95% of channel height
        float maxAllowedGainForOverlap = maxAllowedOverallVisualHeight / currentPeakToPeakRange;
        
        float gain = finalGain;

        if (pixelsPerSample < 1.0f) // If less than 1 pixel per sample, use min/max downsampling
        {
            // Iterate through each horizontal pixel
            for (int p_idx = 0; p_idx < numPixelsToDraw; ++p_idx)
            {
                int currentSampleStart = startIdx + (int)(p_idx / pixelsPerSample);
                int currentSampleEnd = startIdx + (int)(((p_idx + 1) / pixelsPerSample));
                currentSampleEnd = juce::jmin(currentSampleEnd, endIdx); // Clamp to end of visible samples

                if (currentSampleStart >= currentSampleEnd) continue; // Skip if no samples for this pixel

                float minVal = channels[i].samples[currentSampleStart];
                float maxVal = channels[i].samples[currentSampleStart];

                // Find min/max values within this pixel's sample range
                for (int s = currentSampleStart + 1; s < currentSampleEnd; ++s)
                {
                    minVal = juce::jmin(minVal, channels[i].samples[s]);
                    maxVal = juce::jmax(maxVal, channels[i].samples[s]);
                }

                // Apply baseline correction before applying gain
                minVal -= meanVisibleSamples;
                maxVal -= meanVisibleSamples;

                float x = vizArea.getX() + 70.0f + (float)p_idx; // X-coordinate for this pixel

                // Add min/max points for this pixel
                if (firstPoint)
                {
                    p.startNewSubPath(x, centerY - (minVal * gain));
                    p.lineTo(x, centerY - (maxVal * gain));
                    firstPoint = false;
                }
                else
                {
                    // Draw a vertical line from min to max within this pixel
                    p.lineTo(x, centerY - (minVal * gain));
                    p.lineTo(x, centerY - (maxVal * gain));
                }
            }
        }
        else // pixelsPerSample >= 1.0f, draw all individual samples
        {
            for (int s = 0; s < numVisibleSamples; ++s)
            {
                int idx = startIdx + s;
                // Apply baseline correction before applying gain
                float sampleValue = channels[i].samples[idx] - meanVisibleSamples;

                float x = vizArea.getX() + 70.0f + (float)s * pixelsPerSample;
                float y = centerY - (sampleValue * gain); // Use the overall gain and corrected sample value

                if (firstPoint) { p.startNewSubPath(x, y); firstPoint = false; }
                else p.lineTo(x, y);
            }
        }
        
        // Fonction "Light" : Augmente l'opacité et l'épaisseur si activé
        float alpha = useAntiAliasing ? 1.0f : 0.7f;
        float thickness = useAntiAliasing ? 1.5f : 0.8f;
        g.setColour (signalColour.withAlpha (alpha));
        g.strokePath (p, juce::PathStrokeType (thickness));
    }

    for (const auto& marker : markers) {
        if (marker.time >= visibleStartTime && marker.time <= visibleStartTime + (vizArea.getWidth() / timeScale)) {
            float x = vizArea.getX() + 70.0f + (float)(marker.time - visibleStartTime) * timeScale;
            g.setColour (juce::Colours::yellow.withAlpha (0.4f)); g.drawVerticalLine ((int)x, vizArea.getY(), vizArea.getBottom());
            g.setColour (juce::Colours::yellow.withAlpha (0.8f)); g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
            g.drawText (marker.text, (int)x + 3, vizArea.getY() + 5, 100, 15, juce::Justification::topLeft);
        }
    }

    if (showStats && !channels.empty())
    {
        auto statsArea = vizArea.removeFromRight(200).removeFromTop(120).reduced(10);
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(statsArea, 6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.1f));
        g.drawRoundedRectangle(statsArea, 6.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.8f));
        g.setFont(juce::FontOptions("Consolas", 12.0f, juce::Font::bold));
        float lineHeight = 18.0f; float curY = statsArea.getY() + 10;
        g.drawText("DATASET STATISTICS", statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centred);
        curY += lineHeight + 5; g.setFont(juce::FontOptions("Consolas", 11.0f, juce::Font::plain));
        g.drawText("Channels: " + juce::String(channels.size()), statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centredLeft);
        curY += lineHeight; g.drawText("Samples: " + juce::String(totalSamples), statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centredLeft);
        curY += lineHeight; g.drawText("Duration: " + juce::String(totalDuration, 1) + "s", statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centredLeft);
        curY += lineHeight; g.drawText("S. Rate: " + juce::String(sampleRate, 0) + "Hz", statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centredLeft);
    }
}

void MainComponent::EEGVisualizer::resized() { scrollBar.setBounds (getLocalBounds().removeFromBottom (20).reduced (20, 0)); vScrollBar.setBounds (getLocalBounds().removeFromRight (20)); }
void MainComponent::EEGVisualizer::scrollBarMoved (juce::ScrollBar* bar, double newStart) 
{ 
    if (bar == &scrollBar) visibleStartTime = newStart; 
    else if (bar == &vScrollBar) {
        // Ajuster vScrollOffset pour prendre en compte les espaces
        vScrollOffset = (int)newStart; 
    }
    repaint(); 
}
void MainComponent::EEGVisualizer::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d) {
    if (e.mods.isCommandDown() || e.mods.isCtrlDown()) {
        timeScale = juce::jlimit(50.0f, 5000.0f, timeScale * (1.0f + d.deltaY * 0.1f));
        if (onParamUpdate) onParamUpdate("TIME ZOOM: " + juce::String((int)timeScale) + " PX/S");
    } else if (e.mods.isShiftDown()) {
        verticalZoom = juce::jlimit(0.5f, 5.0f, verticalZoom * (1.0f + d.deltaY * 0.1f));
        if (onParamUpdate) onParamUpdate("HEIGHT ZOOM: " + juce::String(verticalZoom, 2) + "X");
    } else if (e.mods.isAltDown()) {
        amplitudeMultiplier = juce::jlimit(0.1f, 20.0f, amplitudeMultiplier * (1.0f + d.deltaY * 0.1f));
        if (onParamUpdate) onParamUpdate("AMPLITUDE: " + juce::String(amplitudeMultiplier, 2) + "X");
    } else { if (std::abs(d.deltaX) > std::abs(d.deltaY)) scrollBar.setCurrentRangeStart(scrollBar.getCurrentRangeStart() - d.deltaX * 2.0); else vScrollBar.setCurrentRangeStart(vScrollBar.getCurrentRangeStart() - d.deltaY * 2.0); }
    repaint();
}

//==============================================================================
MainComponent::MainComponent()
{
    // Initialize debug log file
    juce::File logFile = juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("signal_studio_debug.log");
    if (logFile.existsAsFile()) logFile.deleteFile(); // Clear previous log
    debugLogStream = new juce::FileOutputStream(logFile);
    if (debugLogStream != nullptr && debugLogStream->openedOk())
    {
        DBG_TO_FILE("Application started. Log file created.");
    }
    else
    {
        // Fallback if log file cannot be opened
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Debug Log Error", "Could not open debug log file.");
    }

    setLookAndFeel (&modernLookAndFeel);
    
    visualizer.onStatusUpdate = [this](const juce::String& msg) { updateStatus(msg); };
    visualizer.onParamUpdate = [this](const juce::String& msg) { updateStatus(msg); };
    
    tab2.visualizerPtr = &visualizer;

    inContentMenuBar.setModel (this);
    addAndMakeVisible (logoTitleBlock);
    addAndMakeVisible (inContentMenuBar);
    addAndMakeVisible (windowControlStrip);
    addAndMakeVisible (secondaryToolBar);

    addAndMakeVisible(sideBar);
    sideLayoutConstraints.setMinimumWidth(0);
    sideLayoutConstraints.setMaximumWidth(600);
    
    addAndMakeVisible(resizableEdge);
    
    addAndMakeVisible (browserTabs);
    browserTabs.addTab ("HOME", &homeCanvas);
    browserTabs.addTab ("VISUALIZER", &visualizer);
    browserTabs.addTab ("ANALYSIS", &tab2);
    browserTabs.onTabChanged = [this] (int) { resized(); };

    addAndMakeVisible (statusBar);
    statusBar.setText ("Ready - Load dataset to begin", juce::dontSendNotification);
    statusBar.setColour (juce::Label::backgroundColourId, juce::Colours::black.withAlpha (0.3f));
    statusBar.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.4f));
    statusBar.setFont (juce::FontOptions (13.0f));
    statusBar.setJustificationType (juce::Justification::centredLeft);
    
    addAndMakeVisible (antiAliasToggle);
    antiAliasToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::white.withAlpha (0.5f));
    antiAliasToggle.onClick = [this] { visualizer.useAntiAliasing = antiAliasToggle.getToggleState(); visualizer.repaint(); };
    
    addAndMakeVisible (statsToggle);
    statsToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::white.withAlpha (0.5f));
    statsToggle.onClick = [this] { visualizer.showStats = statsToggle.getToggleState(); visualizer.repaint(); };
    
    // Load default CSV file if it exists
    juce::File defaultFile("C:\\Users\\thesu\\Desktop\\default.csv");
    if (defaultFile.existsAsFile()) {
        juce::MessageManager::callAsync([this, defaultFile]() {
            loadCsvFileDirect(defaultFile);
        });
    }

    addAndMakeVisible (unloadButton);
    unloadButton.onClick = [this] { visualizer.clearData(); updateStatus("FILE UNLOADED"); resized(); };

    addAndMakeVisible (signalColorCombo);
    signalColorCombo.addItem ("Cyan (Default)", 1); signalColorCombo.addItem ("Electric Blue", 2);
    signalColorCombo.addItem ("Emerald Green", 3); signalColorCombo.addItem ("Neon Orange", 4);
    signalColorCombo.addItem ("Hot Pink", 5); signalColorCombo.addItem ("Bright Yellow", 6);
    signalColorCombo.addItem ("Pure White", 7); signalColorCombo.addItem ("Deep Red", 8);
    signalColorCombo.addItem ("Violet", 9); signalColorCombo.addItem ("Lime", 10);
    signalColorCombo.onChange = [this] {
        switch (signalColorCombo.getSelectedId()) {
            case 1: visualizer.signalColour = juce::Colour (0xff4da3ff); break;
            case 2: visualizer.signalColour = juce::Colours::dodgerblue; break;
            case 3: visualizer.signalColour = juce::Colour (0xff50c878); break;
            case 4: visualizer.signalColour = juce::Colours::orange; break;
            case 5: visualizer.signalColour = juce::Colours::deeppink; break;
            case 6: visualizer.signalColour = juce::Colours::yellow; break;
            case 7: visualizer.signalColour = juce::Colours::white; break;
            case 8: visualizer.signalColour = juce::Colours::red; break;
            case 9: visualizer.signalColour = juce::Colours::violet; break;
            case 10: visualizer.signalColour = juce::Colour (0xff32cd32); break;
        }
        visualizer.repaint();
    };
    signalColorCombo.setSelectedId (1);

    addAndMakeVisible(sideBarToggleButton);
    sideBarToggleButton.setButtonText(sideBarOpen ? "<" : ">");
    sideBarToggleButton.onClick = [this] {
        sideBarOpen = !sideBarOpen;
        sideBarToggleButton.setButtonText(sideBarOpen ? "<" : ">");
        if (sideBarOpen) sideBarWidth = lastSideBarWidth > 0 ? lastSideBarWidth : 200;
        else {
            lastSideBarWidth = sideBarWidth;
            sideBarWidth = 0;
        }
        resized();
    };
    sideBarToggleButton.setAlpha(0.7f);
    sideBarToggleButton.setColour(juce::TextButton::buttonColourId, juce::Colours::black.withAlpha(0.2f));
    sideBarToggleButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    
    addAndMakeVisible(processingStrip);

    setSize (1400, 900);
}

MainComponent::~MainComponent()
{
    setLookAndFeel (nullptr);
    threadPool.removeAllJobs(true, 2000);

    // Close and delete debug log stream
    if (debugLogStream != nullptr)
    {
        DBG_TO_FILE("Application shutting down. Closing log file.");
        delete debugLogStream;
        debugLogStream = nullptr;
    }
}
void MainComponent::paint (juce::Graphics& g) 
{ 
    juce::ColourGradient grad(juce::Colour(0xff0a0a0f), 0, 0,
                              juce::Colour(0xff12121a), 0, (float)getHeight(), false);
    g.setGradientFill(grad);
    g.fillAll(); 
}
void MainComponent::TabContent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient (juce::Colour (0xff1a1a1a), bounds.getCentre(), juce::Colour (0xff0a0a0a), { 0.0f, 0.0f }, true);
    g.setGradientFill (gradient); g.fillAll();
    juce::Image bg = juce::ImageCache::getFromMemory (BinaryData::back_png, BinaryData::back_pngSize);
    if (bg.isValid()) {
        float w = bounds.getWidth() * 0.35f; float h = (float)bg.getHeight() * (w / (float)bg.getWidth());
        g.setOpacity (0.1f); g.drawImageWithin (bg, (int)((bounds.getWidth()-w)/2.0f), (int)((bounds.getHeight()-h)/2.0f), (int)w, (int)h, juce::RectanglePlacement::centred);
    }
    float inset = 60.0f; auto wall = bounds.reduced (inset);
    g.setColour (juce::Colours::white.withAlpha (0.02f));
    g.drawLine (0, 0, wall.getX(), wall.getY(), 0.5f); g.drawLine (bounds.getWidth(), 0, wall.getRight(), wall.getY(), 0.5f);
    g.drawLine (0, bounds.getHeight(), wall.getX(), wall.getBottom(), 0.5f); g.drawLine (bounds.getWidth(), bounds.getHeight(), wall.getRight(), wall.getBottom(), 0.5f);
    g.drawRect (wall, 0.5f);

    // Dessin des signaux en arrière-plan (décoration)
    if (visualizerPtr != nullptr && !visualizerPtr->channels.empty())
    {
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        int numChans = juce::jmin (4, (int)visualizerPtr->channels.size());
        float sectionH = bounds.getHeight() / (float)numChans;

        for (int i = 0; i < numChans; ++i)
        {
            auto& chan = visualizerPtr->channels[i];
            if (chan.samples.empty()) continue;

            juce::Path p;
            float centerY = sectionH * (i + 0.5f);
            int numSamples = juce::jmin (1200, (int)chan.samples.size());
            float xStep = bounds.getWidth() / (float)numSamples;

            float maxAbs = 0.0001f;
            for (int s = 0; s < numSamples; ++s) maxAbs = juce::jmax(maxAbs, std::abs(chan.samples[s]));
            float gain = (sectionH * 0.35f) / maxAbs;

            for (int s = 0; s < numSamples; ++s)
            {
                float x = s * xStep;
                float y = centerY - (chan.samples[s] * gain);
                if (s == 0) p.startNewSubPath (x, y);
                else p.lineTo (x, y);
            }
            g.strokePath (p, juce::PathStrokeType (1.2f));
        }
    }
}

void MainComponent::TabContent::mouseDown(const juce::MouseEvent& e)
{
    if (visualizerPtr) visualizerPtr->mouseDown(e);
}

void MainComponent::TabContent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (visualizerPtr) visualizerPtr->mouseDoubleClick(e);
}

int MainComponent::EEGVisualizer::getChannelIndexAtPosition(int x, int y)
{
    if (channels.empty()) 
    {
        DBG_TO_FILE("getChannelIndexAtPosition: channels empty");
        return -1;
    }
    
    // Calculer vizArea exactement comme dans paint()
    auto bounds = getLocalBounds().toFloat();
    auto vizArea = bounds;
    vizArea.removeFromBottom(20); 
    vizArea.removeFromRight(20);
    
    // Retirer la timeline (25 pixels en haut)
    auto timelineArea = vizArea.removeFromTop(25);
    
    DBG_TO_FILE("getChannelIndexAtPosition: x=" << x << ", y=" << y);
    DBG_TO_FILE("getChannelIndexAtPosition: vizArea=" << vizArea.toString());
    DBG_TO_FILE("getChannelIndexAtPosition: timelineArea=" << timelineArea.toString());
    
    // Vérifier que le clic est dans la zone de visualisation (pas dans la timeline)
    if (y < static_cast<int>(vizArea.getY()) || y >= static_cast<int>(vizArea.getBottom()))
    {
        DBG_TO_FILE("getChannelIndexAtPosition: y not in vizArea (y=" << y << ", vizArea.y=" << vizArea.getY() << ", bottom=" << vizArea.getBottom() << ")");
        return -1;
    }
    
    // Calculer l'index du canal en tenant compte du scroll vertical
    float defaultChanHeight = 80.0f;
    float chanHeight = defaultChanHeight * verticalZoom;
    float gapHeight = chanHeight * 1.5f;
    
    // Ajuster y par rapport à vizArea (après avoir retiré la timeline)
    float relativeY = static_cast<float>(y - vizArea.getY());
    DBG_TO_FILE("getChannelIndexAtPosition: relativeY=" << relativeY << ", vScrollOffset=" << vScrollOffset);
    
    // Trouver quel canal est à cette position Y
    for (int i = vScrollOffset; i < static_cast<int>(channels.size()); ++i)
    {
        float yOffset = (float)(i - vScrollOffset) * chanHeight;
        
        // Ajouter les espaces de groupement
        if (groupingSize > 0)
        {
            int numGapsBeforeVisible = vScrollOffset / groupingSize;
            int numGapsBeforeCurrent = i / groupingSize;
            yOffset += (float)(numGapsBeforeCurrent - numGapsBeforeVisible) * gapHeight;
        }
        
        float chanTop = yOffset;
        float chanBottom = chanTop + chanHeight;
        
        DBG_TO_FILE("Channel " << i << ": top=" << chanTop << ", bottom=" << chanBottom << ", name=" << channels[i].name);
        
        // Vérifier que le clic est dans la zone du nom (entre vizArea.getX() et vizArea.getX() + 70)
        if (relativeY >= chanTop && relativeY < chanBottom && x >= static_cast<int>(vizArea.getX()) && x < static_cast<int>(vizArea.getX()) + 70)
        {
            DBG_TO_FILE("Found channel " << i << " at position");
            return i;
        }
    }
    
    DBG_TO_FILE("getChannelIndexAtPosition: no channel found");
    return -1;
}

juce::Rectangle<int> MainComponent::EEGVisualizer::getChannelNameBounds(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= static_cast<int>(channels.size()))
        return juce::Rectangle<int>();
    
    auto vizArea = getLocalBounds().reduced(60, 25);
    float defaultChanHeight = 80.0f;
    float chanHeight = defaultChanHeight * verticalZoom;
    float gapHeight = chanHeight * 1.5f;
    
    float yOffset = (float)(channelIndex - vScrollOffset) * chanHeight;
    
    // Ajouter les espaces de groupement
    if (groupingSize > 0)
    {
        int numGapsBeforeVisible = vScrollOffset / groupingSize;
        int numGapsBeforeCurrent = channelIndex / groupingSize;
        yOffset += (float)(numGapsBeforeCurrent - numGapsBeforeVisible) * gapHeight;
    }
    
    return juce::Rectangle<int>(vizArea.getX() + 8, vizArea.getY() + static_cast<int>(yOffset), 60, static_cast<int>(chanHeight));
}

void MainComponent::EEGVisualizer::startRenamingChannel(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= static_cast<int>(channels.size()) || !currentRecording)
        return;
    
    // Fermer l'éditeur précédent s'il existe
    if (channelNameEditor != nullptr)
    {
        channelNameEditor.reset();
    }
    
    editingChannelIndex = channelIndex;
    
    // Créer l'éditeur de texte
    channelNameEditor = std::make_unique<juce::TextEditor>();
    channelNameEditor->setText(channels[channelIndex].name);
    channelNameEditor->setMultiLine(false);
    channelNameEditor->setReturnKeyStartsNewLine(false);
    channelNameEditor->setSelectAllWhenFocused(true);
    channelNameEditor->setFont(juce::Font("Consolas", 11.0f, juce::Font::plain));
    channelNameEditor->setColour(juce::TextEditor::textColourId, juce::Colours::white);
    channelNameEditor->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff2a2a2e));
    channelNameEditor->setColour(juce::TextEditor::outlineColourId, juce::Colours::cyan);
    channelNameEditor->setColour(juce::TextEditor::focusedOutlineColourId, juce::Colours::cyan.brighter());
    
    auto bounds = getChannelNameBounds(channelIndex);
    channelNameEditor->setBounds(bounds);
    addAndMakeVisible(channelNameEditor.get());
    channelNameEditor->grabKeyboardFocus();
    
    // Callback pour valider le nouveau nom
    channelNameEditor->onReturnKey = [this]() {
        if (editingChannelIndex >= 0 && editingChannelIndex < static_cast<int>(channels.size()) && currentRecording)
        {
            juce::String newName = channelNameEditor->getText().trim();
            if (newName.isNotEmpty())
            {
                // Mettre à jour le nom dans la copie locale
                channels[editingChannelIndex].name = newName;
                
                // Mettre à jour le nom dans le Recording original
                if (editingChannelIndex < static_cast<int>(currentRecording->channels.size()))
                {
                    currentRecording->channels[editingChannelIndex].name = newName;
                }
            }
        }
        
        channelNameEditor.reset();
        editingChannelIndex = -1;
        repaint();
    };
    
    // Callback pour annuler (Escape)
    channelNameEditor->onEscapeKey = [this]() {
        channelNameEditor.reset();
        editingChannelIndex = -1;
        repaint();
    };
    
    // Callback pour perdre le focus
    channelNameEditor->onFocusLost = [this]() {
        if (editingChannelIndex >= 0 && editingChannelIndex < static_cast<int>(channels.size()) && currentRecording)
        {
            juce::String newName = channelNameEditor->getText().trim();
            if (newName.isNotEmpty())
            {
                channels[editingChannelIndex].name = newName;
                if (editingChannelIndex < static_cast<int>(currentRecording->channels.size()))
                {
                    currentRecording->channels[editingChannelIndex].name = newName;
                }
            }
        }
        
        channelNameEditor.reset();
        editingChannelIndex = -1;
        repaint();
    };
}

void MainComponent::EEGVisualizer::mouseDown(const juce::MouseEvent& e)
{
    // Si on clique ailleurs que sur l'éditeur, fermer l'édition en cours
    if (editingChannelIndex >= 0 && channelNameEditor != nullptr)
    {
        if (!channelNameEditor->getBounds().contains(e.getPosition()))
        {
            // Valider le nom
            if (editingChannelIndex >= 0 && editingChannelIndex < static_cast<int>(channels.size()) && currentRecording)
            {
                juce::String newName = channelNameEditor->getText().trim();
                if (newName.isNotEmpty())
                {
                    channels[editingChannelIndex].name = newName;
                    if (editingChannelIndex < static_cast<int>(currentRecording->channels.size()))
                    {
                        currentRecording->channels[editingChannelIndex].name = newName;
                    }
                }
            }
            
            channelNameEditor.reset();
            editingChannelIndex = -1;
            repaint();
        }
    }
}

void MainComponent::EEGVisualizer::mouseDoubleClick(const juce::MouseEvent& e)
{
    // Debug: afficher la position du clic
    DBG_TO_FILE("Double-click at: " << e.x << ", " << e.y);
    
    int channelIndex = getChannelIndexAtPosition(e.x, e.y);
    DBG_TO_FILE("Channel index found: " << channelIndex);
    
    if (channelIndex >= 0)
    {
        DBG_TO_FILE("Starting rename for channel: " << channelIndex << " (" << channels[channelIndex].name << ")");
        startRenamingChannel(channelIndex);
    }
    else
    {
        DBG_TO_FILE("No channel found at position");
    }
}

//==============================================================================
int MainComponent::DraggableMenuBar::getItemIndexAt (int x, int y) const
{
    juce::MenuBarModel* model = getModel();
    if (model == nullptr) return -1;
    juce::StringArray names = model->getMenuBarNames();
    juce::Font font (12.0f);
    if (auto* modern = dynamic_cast<ModernLookAndFeel*> (&getLookAndFeel()))
        font = modern->getMenuBarFont();
    const int padding = 14;
    int ix = padding;
    for (int i = 0; i < names.size(); ++i)
    {
        int w = padding + font.getStringWidth (names[i]) + padding;
        if (x >= ix && x < ix + w && y >= 0 && y < getHeight())
            return i;
        ix += w;
    }
    return -1;
}

void MainComponent::DraggableMenuBar::mouseDown (const juce::MouseEvent& e)
{
    int idx = getItemIndexAt (e.x, e.y);
    if (idx >= 0)
    {
        dragWindowMode = false;
        showMenu (idx);
        return;
    }
    dragWindowMode = true;
    dragStarted = false;
}

void MainComponent::DraggableMenuBar::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragWindowMode) return;
    auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
    if (rw == nullptr || ! rw->isOnDesktop()) return;
    if (! dragStarted)
    {
        dragStarted = true;
        // e contient la position du mouseDown d'origine
        windowDragger.startDraggingComponent (rw, e);
    }
    windowDragger.dragComponent (rw, e, nullptr);
}

void MainComponent::DraggableMenuBar::mouseUp (const juce::MouseEvent&)
{
    dragWindowMode = false;
    dragStarted = false;
}

//==============================================================================
void MainComponent::LogoTitleBlock::paint (juce::Graphics& g)
{
    juce::String title = "Signal Studio";
    if (auto* w = findParentComponentOfClass<juce::DocumentWindow>())
        title = w->getName();

    juce::Font font (12.0f);
    if (auto* modern = dynamic_cast<ModernLookAndFeel*> (&getLookAndFeel()))
        font = modern->getMenuBarFont();

    g.setColour (findColour (juce::DocumentWindow::textColourId, true).withAlpha (0.95f));
    const int leftMargin = 10;
    int x = leftMargin;

    juce::Image logo = juce::ImageCache::getFromMemory (BinaryData::pet_png, BinaryData::pet_pngSize);
    if (logo.isValid() && getHeight() > 4)
    {
        int logoSize = juce::jmax (10, (int) ((getHeight() - 4) * 0.7f * 0.67f));
        int logoY = (getHeight() - logoSize) / 2;
        g.drawImageWithin (logo, x, logoY, logoSize, logoSize, juce::RectanglePlacement::centred);
        x += logoSize + 10;
    }

    const int titleWidth = preferredWidth - x - 8;
    g.setFont (font);
    g.drawText (title, x, 0, titleWidth, getHeight(), juce::Justification::centredLeft, true);
}

void MainComponent::LogoTitleBlock::mouseDown (const juce::MouseEvent& e)
{
    dragStarted = false;
}

void MainComponent::LogoTitleBlock::mouseDrag (const juce::MouseEvent& e)
{
    auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
    if (rw == nullptr || ! rw->isOnDesktop()) return;
    if (! dragStarted)
    {
        dragStarted = true;
        windowDragger.startDraggingComponent (rw, e);
    }
    windowDragger.dragComponent (rw, e, nullptr);
}

void MainComponent::LogoTitleBlock::mouseUp (const juce::MouseEvent&)
{
    dragStarted = false;
}

//==============================================================================
int MainComponent::WindowControlStrip::getButtonIndexAt (int x, int y) const
{
    if (y < 0 || y >= getHeight()) return -1;
    int ix = 0;
    for (int i = 0; i < numButtons; ++i)
    {
        if (x >= ix && x < ix + buttonSize) return i;
        ix += buttonSize;
    }
    return -1;
}

void MainComponent::WindowControlStrip::paint (juce::Graphics& g)
{
    const juce::Colour bgBase (0xff0f0f11);
    const juce::Colour bgHover (0xff2a2a2e);
    const juce::Colour iconColour (juce::Colours::white.withAlpha (0.9f));
    const juce::Colour closeHover (juce::Colour (0xffdd5544));

    for (int i = 0; i < numButtons; ++i)
    {
        auto r = juce::Rectangle<int> (i * buttonSize, 0, buttonSize, getHeight()).reduced (1);
        bool isHover = (hoverButton == i);
        g.setColour (isHover ? (i == 2 ? closeHover : bgHover) : bgBase);
        g.fillRoundedRectangle (r.toFloat(), 4.0f);

        auto iconArea = r.reduced (12).toFloat();
        g.setColour (i == 2 && isHover ? juce::Colours::white : iconColour);

        if (i == 0) // Minimise : trait horizontal
        {
            float cy = iconArea.getCentreY();
            g.drawLine (iconArea.getX(), cy, iconArea.getRight(), cy, 1.5f);
        }
        else if (i == 1) // Plein écran : carré
        {
            auto sq = iconArea.reduced (2);
            g.drawRoundedRectangle (sq, 2.0f, 1.2f);
        }
        else if (i == 2) // Fermer : croix
        {
            float t = 2.0f;
            g.drawLine (iconArea.getX(), iconArea.getY(), iconArea.getRight(), iconArea.getBottom(), t);
            g.drawLine (iconArea.getRight(), iconArea.getY(), iconArea.getX(), iconArea.getBottom(), t);
        }
    }
}

void MainComponent::WindowControlStrip::mouseMove (const juce::MouseEvent& e)
{
    int idx = getButtonIndexAt (e.x, e.y);
    if (idx != hoverButton) { hoverButton = idx; repaint(); }
}

void MainComponent::WindowControlStrip::mouseExit (const juce::MouseEvent&)
{
    if (hoverButton != -1) { hoverButton = -1; repaint(); }
}

void MainComponent::WindowControlStrip::mouseDown (const juce::MouseEvent& e)
{
    int idx = getButtonIndexAt (e.x, e.y);
    auto* dw = findParentComponentOfClass<juce::DocumentWindow>();
    if (dw == nullptr || idx < 0) return;
    if (idx == 0) dw->minimiseButtonPressed();
    else if (idx == 1) dw->maximiseButtonPressed();
    else if (idx == 2) dw->closeButtonPressed();
}

//==============================================================================
//==============================================================================
MainComponent::SecondaryToolBar::SecondaryToolBar()
{
    setInterceptsMouseClicks (true, true);
    setMouseCursor (juce::MouseCursor::NormalCursor);
    redoButton.isRedo = true;
    undoButton.setInterceptsMouseClicks (true, true);
    redoButton.setInterceptsMouseClicks (true, true);
    addAndMakeVisible (undoButton);
    addAndMakeVisible (redoButton);
}

void MainComponent::SecondaryToolBar::UndoRedoButton::mouseDown (const juce::MouseEvent&)
{
    auto* main = dynamic_cast<MainComponent*>(getParentComponent() != nullptr ? getParentComponent()->getParentComponent() : nullptr);
    if (main == nullptr) return;
    if (isRedo) {
        if (main->canRedoCanvas()) main->redoCanvas();
    } else {
        if (main->canUndoCanvas()) main->undoCanvas();
    }
}

void MainComponent::SecondaryToolBar::resized()
{
    const int left = toolButtonPadding;
    const int top = (getHeight() - toolButtonSize) / 2;
    const int zoomAreaLeft = left + numToolButtons * (toolButtonSize + toolButtonPadding) + separatorMargin + 1 + separatorMargin;
    const int zInX = zoomAreaLeft + zoomButtonWidth + zoomGap + zoomLabelWidth + zoomGap;
    const int fitLeft = zInX + zoomButtonWidth + zoomGap;
    const int sep2X = fitLeft + zoomButtonWidth + zoomGap + separatorMargin;
    const int undoLeft = sep2X + 1 + separatorMargin;
    const int redoLeft = undoLeft + zoomButtonWidth + zoomGap;
    undoButton.setBounds (undoLeft, top, zoomButtonWidth, toolButtonSize);
    redoButton.setBounds (redoLeft, top, zoomButtonWidth, toolButtonSize);
}

int MainComponent::SecondaryToolBar::getToolButtonIndexAt (int x, int y) const
{
    const int left = toolButtonPadding;
    for (int i = 0; i < numToolButtons; ++i)
    {
        int bx = left + i * (toolButtonSize + toolButtonPadding);
        if (x >= bx && x < bx + toolButtonSize && y >= (getHeight() - toolButtonSize) / 2 && y < (getHeight() + toolButtonSize) / 2)
            return i;
    }
    return -1;
}

int MainComponent::SecondaryToolBar::getZoomControlAt (int x, int y) const
{
    const int left = toolButtonPadding;
    const int top = (getHeight() - toolButtonSize) / 2;
    const int zoomAreaLeft = left + numToolButtons * (toolButtonSize + toolButtonPadding) + separatorMargin + 1 + separatorMargin;
    if (x < zoomAreaLeft || y < top || y >= top + toolButtonSize) return -1;
    if (x < zoomAreaLeft + zoomButtonWidth) return 0;
    if (x < zoomAreaLeft + zoomButtonWidth + zoomGap + zoomLabelWidth + zoomGap) return -1;
    if (x < zoomAreaLeft + zoomButtonWidth + zoomGap + zoomLabelWidth + zoomGap + zoomButtonWidth) return 1;
    return -1;
}

int MainComponent::SecondaryToolBar::getFitOrUndoRedoAt (int x, int y) const
{
    const int left = toolButtonPadding;
    const int top = (getHeight() - toolButtonSize) / 2;
    const int zoomAreaLeft = left + numToolButtons * (toolButtonSize + toolButtonPadding) + separatorMargin + 1 + separatorMargin;
    const int zInX = zoomAreaLeft + zoomButtonWidth + zoomGap + zoomLabelWidth + zoomGap;
    const int fitLeft = zInX + zoomButtonWidth + zoomGap;
    const int sep2X = fitLeft + zoomButtonWidth + zoomGap + separatorMargin;
    const int undoLeft = sep2X + 1 + separatorMargin;
    const int redoLeft = undoLeft + zoomButtonWidth + zoomGap;
    juce::Rectangle<int> fitRect (fitLeft, top, zoomButtonWidth, toolButtonSize);
    juce::Rectangle<int> undoRect (undoLeft, top, zoomButtonWidth, toolButtonSize);
    juce::Rectangle<int> redoRect (redoLeft, top, zoomButtonWidth, toolButtonSize);
    juce::Point<int> p (x, y);
    if (fitRect.contains (p)) return 0;
    if (undoRect.contains (p)) return 1;
    if (redoRect.contains (p)) return 2;
    return -1;
}

void MainComponent::SecondaryToolBar::drawToolIcon (juce::Graphics& g, int index, juce::Rectangle<float> area, bool selected) const
{
    const float stroke = 1.6f;
    const float pad = area.getWidth() * 0.22f;
    auto inner = area.reduced (pad);
    g.setColour (selected ? juce::Colours::white : juce::Colours::white.withAlpha (0.45f));

    if (index == 0) // Flèche diagonale vers haut-gauche (sélection / pointeur)
    {
        juce::Path p;
        p.addArrow (juce::Line<float> (inner.getRight(), inner.getBottom(), inner.getX(), inner.getY()), stroke, 5.0f, 5.0f);
        g.fillPath (p);
    }
    else if (index == 1) // Quatre flèches (pan / déplacer)
    {
        float cx = inner.getCentreX();
        float cy = inner.getCentreY();
        float len = inner.getWidth() * 0.32f;
        g.drawLine (cx, cy - len, cx, cy - 2.0f, stroke);
        g.drawLine (cx, cy + 2.0f, cx, cy + len, stroke);
        g.drawLine (cx - len, cy, cx - 2.0f, cy, stroke);
        g.drawLine (cx + 2.0f, cy, cx + len, cy, stroke);
        // Petites pointes
        g.drawLine (cx - 2, cy - len, cx, cy - len + 4, stroke);
        g.drawLine (cx + 2, cy - len, cx, cy - len + 4, stroke);
        g.drawLine (cx - 2, cy + len, cx, cy + len - 4, stroke);
        g.drawLine (cx + 2, cy + len, cx, cy + len - 4, stroke);
        g.drawLine (cx - len, cy - 2, cx - len + 4, cy, stroke);
        g.drawLine (cx - len, cy + 2, cx - len + 4, cy, stroke);
        g.drawLine (cx + len - 4, cy, cx + len, cy - 2, stroke);
        g.drawLine (cx + len - 4, cy, cx + len, cy + 2, stroke);
    }
    else if (index == 2) // Zigzag / signal
    {
        float w = inner.getWidth();
        float h = inner.getHeight();
        juce::Path p;
        p.startNewSubPath (inner.getX(), inner.getY() + h * 0.2f);
        p.lineTo (inner.getX() + w * 0.35f, inner.getY() + h * 0.2f);
        p.lineTo (inner.getX() + w * 0.25f, inner.getCentreY());
        p.lineTo (inner.getX() + w * 0.6f, inner.getCentreY());
        p.lineTo (inner.getX() + w * 0.5f, inner.getY() + h * 0.8f);
        p.lineTo (inner.getRight(), inner.getY() + h * 0.8f);
        g.strokePath (p, juce::PathStrokeType (stroke));
    }
    else if (index == 3) // Lien coupé : ligne avec trou au centre (mode "couper un lien")
    {
        float w = inner.getWidth();
        float cy = inner.getCentreY();
        float gap = w * 0.2f;
        float seg = (w - gap) * 0.5f;
        g.drawLine (inner.getX(), cy, inner.getX() + seg, cy, stroke);
        g.drawLine (inner.getX() + seg + gap, cy, inner.getRight(), cy, stroke);
    }
    else if (index == 4) // Chaînon / lien : deux cercles reliés (mode "tracer un lien")
    {
        float w = inner.getWidth();
        float h = inner.getHeight();
        float r = juce::jmin(w, h) * 0.18f;
        float cx1 = inner.getX() + w * 0.28f;
        float cx2 = inner.getRight() - w * 0.28f;
        float cy = inner.getCentreY();
        g.drawEllipse (cx1 - r, cy - r, r * 2.0f, r * 2.0f, stroke);
        g.drawEllipse (cx2 - r, cy - r, r * 2.0f, r * 2.0f, stroke);
        g.drawLine (cx1 + r, cy, cx2 - r, cy, stroke);
    }
}

void MainComponent::SecondaryToolBar::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff16161a));
    g.fillRect (bounds);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (bounds.removeFromBottom (1.0f));

    const int left = toolButtonPadding;
    const int top = (getHeight() - toolButtonSize) / 2;
    const juce::Colour selectedBg (0xff2a2d36);
    const juce::Colour unselectedBg (juce::Colours::transparentBlack);

    for (int i = 0; i < numToolButtons; ++i)
    {
        int x = left + i * (toolButtonSize + toolButtonPadding);
        auto r = juce::Rectangle<float> ((float) x, (float) top, (float) toolButtonSize, (float) toolButtonSize);
        bool selected = (i == selectedToolIndex);
        bool hover = (i == hoverToolIndex && !selected);

        if (selected)
        {
            g.setColour (selectedBg);
            g.fillRoundedRectangle (r, 5.0f);
        }
        else if (hover)
        {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 5.0f);
        }

        drawToolIcon (g, i, r, selected);
    }

    // Séparateur vertical discret après les boutons
    const int sepX = left + numToolButtons * (toolButtonSize + toolButtonPadding) + separatorMargin;
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine ((float)sepX, (float)top - 2.0f, (float)sepX, (float)(top + toolButtonSize + 2), 0.8f);

    // Zone zoom : [-] [100%] [+]
    const int zoomAreaLeft = sepX + 1 + separatorMargin;
    const int zOutX = zoomAreaLeft;
    const int zLabelX = zoomAreaLeft + zoomButtonWidth + zoomGap;
    const int zInX = zLabelX + zoomLabelWidth + zoomGap;
    auto* main = dynamic_cast<MainComponent*>(getParentComponent());
    float zoomPct = main ? main->homeCanvas.getViewZoom() * 100.0f : 100.0f;

    auto drawZoomButton = [&](int bx, bool isPlus, bool isHover) {
        auto r = juce::Rectangle<float>((float)bx, (float)top, (float)zoomButtonWidth, (float)toolButtonSize);
        if (isHover) {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 4.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (isHover ? 0.9f : 0.5f));
        float cx = r.getCentreX(), cy = r.getCentreY();
        g.drawLine (cx - 4.0f, cy, cx + 4.0f, cy, 1.2f);
        if (isPlus) g.drawLine (cx, cy - 4.0f, cx, cy + 4.0f, 1.2f);
    };
    drawZoomButton (zOutX, false, hoverZoomControl == 0);
    drawZoomButton (zInX, true, hoverZoomControl == 1);

    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (juce::String (static_cast<int>(zoomPct + 0.5f)) + "%",
                zLabelX, top, zoomLabelWidth, toolButtonSize, juce::Justification::centred, true);

    // Bouton Fit (carré extérieur + carré intérieur centré)
    const int fitLeft = zInX + zoomButtonWidth + zoomGap;
    {
        auto r = juce::Rectangle<float>((float)fitLeft, (float)top, (float)zoomButtonWidth, (float)toolButtonSize);
        if (hoverFitUndoRedo == 0) {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 4.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (hoverFitUndoRedo == 0 ? 0.9f : 0.5f));
        float pad = r.getWidth() * 0.2f;
        auto outer = r.reduced (pad);
        g.drawRoundedRectangle (outer, 2.0f, 1.2f);
        float innerPad = outer.getWidth() * 0.35f;
        auto inner = outer.reduced (innerPad);
        g.drawRoundedRectangle (inner, 1.5f, 1.0f);
    }

    // Séparateur vertical avant Undo/Redo
    const int sep2X = fitLeft + zoomButtonWidth + zoomGap + separatorMargin;
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine ((float)sep2X, (float)top - 2.0f, (float)sep2X, (float)(top + toolButtonSize + 2), 0.8f);

    // Undo (flèche courbée vers la gauche)
    const int undoLeft = sep2X + 1 + separatorMargin;
    {
        auto r = juce::Rectangle<float>((float)undoLeft, (float)top, (float)zoomButtonWidth, (float)toolButtonSize);
        bool isHover = (hoverFitUndoRedo == 1);
        bool canUndo = main && main->canUndoCanvas();
        if (isHover && canUndo) {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 4.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (canUndo ? (isHover ? 0.95f : 0.8f) : 0.2f));
        juce::Path undoPath;
        float cx = r.getCentreX(), cy = r.getCentreY();
        float rad = juce::jmin(r.getWidth(), r.getHeight()) * 0.28f;
        undoPath.addCentredArc (cx - 1, cy, rad, rad, 0, -0.6f * juce::MathConstants<float>::pi, 0.6f * juce::MathConstants<float>::pi, true);
        g.strokePath (undoPath, juce::PathStrokeType (1.4f));
        float ax = cx - rad - 2, ay = cy - rad * 0.6f;
        g.drawLine (ax, ay, ax - 4, ay - 3, 1.2f);
        g.drawLine (ax, ay, ax + 2, ay + 4, 1.2f);
    }

    // Redo (flèche courbée vers la droite)
    const int redoLeft = undoLeft + zoomButtonWidth + zoomGap;
    {
        auto r = juce::Rectangle<float>((float)redoLeft, (float)top, (float)zoomButtonWidth, (float)toolButtonSize);
        bool isHover = (hoverFitUndoRedo == 2);
        bool canRedo = main && main->canRedoCanvas();
        if (isHover && canRedo) {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 4.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (canRedo ? (isHover ? 0.95f : 0.8f) : 0.2f));
        juce::Path redoPath;
        float cx = r.getCentreX(), cy = r.getCentreY();
        float rad = juce::jmin(r.getWidth(), r.getHeight()) * 0.28f;
        redoPath.addCentredArc (cx + 1, cy, rad, rad, 0, 0.4f * juce::MathConstants<float>::pi, 1.6f * juce::MathConstants<float>::pi, true);
        g.strokePath (redoPath, juce::PathStrokeType (1.4f));
        float bx = cx + rad + 2, by = cy - rad * 0.6f;
        g.drawLine (bx, by, bx + 4, by - 3, 1.2f);
        g.drawLine (bx, by, bx - 2, by + 4, 1.2f);
    }
}

void MainComponent::SecondaryToolBar::mouseMove (const juce::MouseEvent& e)
{
    int idx = getToolButtonIndexAt (e.x, e.y);
    int zoomIdx = getZoomControlAt (e.x, e.y);
    int fitUndoRedoIdx = getFitOrUndoRedoAt (e.x, e.y);
    if (idx != hoverToolIndex || zoomIdx != hoverZoomControl || fitUndoRedoIdx != hoverFitUndoRedo) {
        hoverToolIndex = idx;
        hoverZoomControl = zoomIdx;
        hoverFitUndoRedo = fitUndoRedoIdx;
        repaint();
    }
}

void MainComponent::SecondaryToolBar::mouseExit (const juce::MouseEvent&)
{
    if (hoverToolIndex != -1 || hoverZoomControl != -1 || hoverFitUndoRedo != -1) {
        hoverToolIndex = -1;
        hoverZoomControl = -1;
        hoverFitUndoRedo = -1;
        repaint();
    }
}

void MainComponent::SecondaryToolBar::mouseDown (const juce::MouseEvent& e)
{
    juce::Point<int> pos = e.getEventRelativeTo (this).getPosition();
    int fitUndoRedoIdx = getFitOrUndoRedoAt (pos.x, pos.y);
    if (fitUndoRedoIdx >= 0)
    {
        if (auto* main = dynamic_cast<MainComponent*>(getParentComponent())) {
            if (fitUndoRedoIdx == 0)
                main->homeCanvas.fitViewToDefault();
            else if (fitUndoRedoIdx == 1 && main->canUndoCanvas())
                main->undoCanvas();
            else if (fitUndoRedoIdx == 2 && main->canRedoCanvas())
                main->redoCanvas();
        }
        repaint();
        return;
    }
    int zoomIdx = getZoomControlAt (pos.x, pos.y);
    if (zoomIdx >= 0)
    {
        if (auto* main = dynamic_cast<MainComponent*>(getParentComponent())) {
            float z = main->homeCanvas.getViewZoom();
            float factor = main->getZoomButtonFactor();
            if (zoomIdx == 0) main->homeCanvas.animateZoomTo (z / factor);
            else main->homeCanvas.animateZoomTo (z * factor);
        }
        repaint();
        return;
    }
    int idx = getToolButtonIndexAt (pos.x, pos.y);
    if (idx >= 0 && idx != selectedToolIndex)
    {
        selectedToolIndex = idx;
        repaint();
        if (auto* main = dynamic_cast<MainComponent*>(getParentComponent())) {
            main->homeCanvas.canvasContent.pendingLinkOutputNode_ = -2;
            main->homeCanvas.repaint();
        }
    }
}

//==============================================================================
// BrowserStyleTabBar : onglets type navigateur (fermeture, glisser-déposer)
//==============================================================================
void MainComponent::BrowserStyleTabBar::addTab (const juce::String& name, juce::Component* content)
{
    if (content == nullptr) return;
    tabs_.push_back ({ name, content });
    addChildComponent (content);
    tabRects_.clear();
    closeRects_.clear();
    updateContentVisibility();
    repaint();
}

void MainComponent::BrowserStyleTabBar::removeTab (int index)
{
    if (index < 0 || index >= getNumTabs() || getNumTabs() <= 1) return;
    tabs_.erase (tabs_.begin() + index);
    if (selectedIndex_ >= getNumTabs()) selectedIndex_ = getNumTabs() - 1;
    if (selectedIndex_ < 0) selectedIndex_ = 0;
    tabRects_.clear();
    closeRects_.clear();
    updateContentVisibility();
    if (onTabChanged) onTabChanged (selectedIndex_);
    repaint();
}

void MainComponent::BrowserStyleTabBar::setSelectedIndex (int i)
{
    if (i == selectedIndex_ || i < 0 || i >= getNumTabs()) return;
    selectedIndex_ = i;
    updateContentVisibility();
    if (onTabChanged) onTabChanged (selectedIndex_);
    repaint();
}

void MainComponent::BrowserStyleTabBar::updateContentVisibility()
{
    auto contentArea = getLocalBounds().withTrimmedTop (tabBarHeight_);
    for (int i = 0; i < getNumTabs(); ++i)
    {
        if (tabs_[i].content != nullptr)
        {
            tabs_[i].content->setVisible (i == selectedIndex_);
            if (i == selectedIndex_)
                tabs_[i].content->setBounds (contentArea);
        }
    }
}

void MainComponent::BrowserStyleTabBar::paint (juce::Graphics& g)
{
    auto bar = getLocalBounds().removeFromTop (tabBarHeight_);
    const juce::Colour bgBar (0xff0f0f11);
    const juce::Colour tabBg (0xff1a1a1e);
    const juce::Colour tabSelected (0xff2a2a30);
    const juce::Colour textColour (juce::Colours::white.withAlpha (0.9f));
    const juce::Colour textDim (juce::Colours::white.withAlpha (0.55f));

    g.fillAll (bgBar);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (0, tabBarHeight_ - 1, getWidth(), 1);

    const int pad = 2;
    int x = pad;
    const int tabTop = 1;
    const int tabH = tabBarHeight_ - 2;
    juce::Font font (10.5f);

    tabRects_.clear();
    closeRects_.clear();
    tabRects_.reserve (getNumTabs());
    closeRects_.reserve (getNumTabs());

    for (int i = 0; i < getNumTabs(); ++i)
    {
        int labelW = font.getStringWidth (tabs_[i].name) + 12;
        int tabW = juce::jmax (minTabWidth_, labelW + closeButtonSize_ + 8);
        if (x + tabW > getWidth() - pad) break;

        auto tabR = juce::Rectangle<int> (x, tabTop, tabW, tabH);
        tabRects_.push_back (tabR);
        auto closeR = tabR.withLeft (tabR.getRight() - closeButtonSize_).reduced (2);
        closeRects_.push_back (closeR);
        auto labelR = tabR.withRight (tabR.getRight() - closeButtonSize_).reduced (6, 0);

        bool selected = (i == selectedIndex_);
        g.setColour (selected ? tabSelected : tabBg);
        g.fillRoundedRectangle (tabR.toFloat(), 3.0f);
        if (!selected)
        {
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.drawRoundedRectangle (tabR.toFloat(), 3.0f, 1.0f);
        }

        g.setFont (font);
        g.setColour (selected ? textColour : textDim);
        g.drawText (tabs_[i].name, labelR.toFloat(), juce::Justification::centredLeft, true);

        // Croix de fermeture style Explorateur Windows (deux traits en X)
        auto cr = closeR.toFloat();
        float cx = cr.getCentreX();
        float cy = cr.getCentreY();
        float r = juce::jmin (cr.getWidth(), cr.getHeight()) * 0.35f;
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawLine (cx - r, cy - r, cx + r, cy + r, 1.2f);
        g.drawLine (cx + r, cy - r, cx - r, cy + r, 1.2f);

        x += tabW + 1;
    }
}

void MainComponent::BrowserStyleTabBar::resized()
{
    tabRects_.clear();
    closeRects_.clear();
    if (getNumTabs() == 0) return;

    const int pad = 2;
    int x = pad;
    const int tabTop = 1;
    const int tabH = tabBarHeight_ - 2;
    juce::Font font (10.5f);

    for (int i = 0; i < getNumTabs(); ++i)
    {
        int labelW = font.getStringWidth (tabs_[i].name) + 12;
        int tabW = juce::jmax (minTabWidth_, labelW + closeButtonSize_ + 8);
        auto tabR = juce::Rectangle<int> (x, tabTop, tabW, tabH);
        tabRects_.push_back (tabR);
        closeRects_.push_back (tabR.removeFromRight (closeButtonSize_).reduced (2));
        x += tabW + 1;
    }

    updateContentVisibility();
}

void MainComponent::BrowserStyleTabBar::mouseDown (const juce::MouseEvent& e)
{
    if (e.y >= tabBarHeight_) return;
    juce::Point<int> p (e.getPosition());

    for (size_t i = 0; i < closeRects_.size(); ++i)
    {
        if (closeRects_[i].contains (p))
        {
            removeTab (static_cast<int>(i));
            return;
        }
    }
    for (size_t i = 0; i < tabRects_.size(); ++i)
    {
        if (tabRects_[i].contains (p))
        {
            setSelectedIndex (static_cast<int>(i));
            dragSourceIndex_ = static_cast<int>(i);
            return;
        }
    }
}

void MainComponent::BrowserStyleTabBar::mouseDrag (const juce::MouseEvent& e)
{
    if (dragSourceIndex_ < 0 || e.y < 0 || e.y >= tabBarHeight_) return;
    juce::Point<int> p (e.getPosition());

    int newIndex = -1;
    for (size_t i = 0; i < tabRects_.size(); ++i)
    {
        if (tabRects_[i].contains (p))
        {
            newIndex = static_cast<int>(i);
            break;
        }
    }
    if (newIndex >= 0 && newIndex != dragSourceIndex_)
    {
        Tab t = tabs_[static_cast<size_t>(dragSourceIndex_)];
        tabs_.erase (tabs_.begin() + dragSourceIndex_);
        if (newIndex > dragSourceIndex_) --newIndex;
        tabs_.insert (tabs_.begin() + newIndex, t);
        if (selectedIndex_ == dragSourceIndex_)
            selectedIndex_ = newIndex;
        else if (selectedIndex_ == newIndex)
            selectedIndex_ = dragSourceIndex_;
        else if (selectedIndex_ > dragSourceIndex_ && selectedIndex_ <= newIndex)
            --selectedIndex_;
        else if (selectedIndex_ >= newIndex && selectedIndex_ < dragSourceIndex_)
            ++selectedIndex_;
        dragSourceIndex_ = newIndex;
        tabRects_.clear();
        closeRects_.clear();
        resized();
        repaint();
    }
}

void MainComponent::BrowserStyleTabBar::mouseUp (const juce::MouseEvent&)
{
    dragSourceIndex_ = -1;
}

//==============================================================================
void MainComponent::resized() 
{ 
    auto area = getLocalBounds();
    const int menuBarHeight = 36;
    auto topBar = area.removeFromTop (menuBarHeight);
    const int stripW = MainComponent::WindowControlStrip::numButtons * MainComponent::WindowControlStrip::buttonSize;
    windowControlStrip.setBounds (topBar.removeFromRight (stripW));
    logoTitleBlock.setBounds (topBar.removeFromLeft (MainComponent::LogoTitleBlock::preferredWidth));
    inContentMenuBar.setBounds (topBar);

    auto secondBar = area.removeFromTop (MainComponent::SecondaryToolBar::preferredHeight);
    secondaryToolBar.setBounds (secondBar);
    secondaryToolBar.toFront (false);

    auto bottomArea = area.removeFromBottom (30);
    
    // Barre latérale
    sideBar.setBounds(area.removeFromLeft(sideBarWidth));
    resizableEdge.setBounds(sideBar.getRight() - 4, area.getY(), 8, area.getHeight());
    resizableEdge.setVisible(sideBarOpen);

    // Languette (toggle button)
    int toggleW = 20;
    int toggleH = 40;
    sideBarToggleButton.setBounds(sideBar.getRight(), area.getY() + area.getHeight() / 2 - toggleH / 2, toggleW, toggleH);

    // Zone centrale : Visualiseur + Bande de traitement
    auto mainArea = area;
    const int stripHeight = 50;
    if (pipelineStripEnabled_) {
        processingStrip.setVisible(true);
        processingStrip.setBounds(mainArea.removeFromBottom(stripHeight).reduced(10, 5));
    } else {
        processingStrip.setVisible(false);
    }

    bool isVisualizerTab = (browserTabs.getSelectedIndex() == 1);
    bool hasData = !visualizer.channels.empty();
    antiAliasToggle.setVisible (isVisualizerTab && hasData);
    signalColorCombo.setVisible (isVisualizerTab && hasData);
    unloadButton.setVisible (isVisualizerTab && hasData);
    statsToggle.setVisible (isVisualizerTab && hasData);
    
    if (isVisualizerTab && hasData) {
        statusBar.setBounds (bottomArea.removeFromLeft (bottomArea.getWidth() - 450));
        unloadButton.setBounds (bottomArea.removeFromLeft (80).reduced(2));
        statsToggle.setBounds (bottomArea.removeFromLeft (70).reduced(2));
        signalColorCombo.setBounds (bottomArea.removeFromLeft (150).reduced(2));
        antiAliasToggle.setBounds (bottomArea);
    } else {
        statusBar.setBounds (bottomArea);
    }
    
    mainArea.removeFromBottom (1);
    browserTabs.setBounds (mainArea);
}

juce::StringArray MainComponent::getMenuBarNames() { return { "File", "View", "Visualizer" }; }

juce::PopupMenu MainComponent::getMenuForIndex (int i, const juce::String&) 
{ 
    juce::PopupMenu m; 
    if (i == 0) { 
        m.addItem (1, "Load CSV Dataset..."); 
        m.addItem (9, "Load XDF Dataset (.xdf)...");
        m.addItem (2, "Load EEGLAB Dataset (.set)..."); 
        m.addItem (3, "Load BrainVision Dataset (.vhdr)...");
        m.addItem (4, "Load EDF/BDF Dataset (.edf/.bdf)...");
        m.addItem (8, "Load HDF5 Dataset (.h5)...");
        m.addSeparator();
        m.addItem (6, "Export Processed Data (CSV)...", selectedRecordingIdx != -1);
        m.addItem (7, "Export HDF5...", selectedRecordingIdx != -1);
        m.addItem (17, "Export HDF5 Processed Signal...", selectedRecordingIdx != -1);
        m.addSeparator();
        m.addItem (21, "Save Preset...", selectedRecordingIdx != -1);
        m.addItem (22, "Load Preset...", selectedRecordingIdx != -1);
        m.addSeparator();
        m.addItem (5, "Unload Current File", selectedRecordingIdx != -1);
        m.addSeparator();
        m.addItem (101, "Preferences...");
        m.addSeparator();
        m.addItem (100, "Exit");
    } 
    else if (i == 1) {
        juce::PopupMenu gridMenu;
        gridMenu.addItem (10, "None", true, visualizer.gridStyle == 0);
        gridMenu.addSeparator();
        gridMenu.addItem (11, "Classic Dotted", true, visualizer.gridStyle == 1);
        gridMenu.addItem (12, "Fine Mesh", true, visualizer.gridStyle == 2);
        gridMenu.addItem (13, "Technical Graph", true, visualizer.gridStyle == 3);
        gridMenu.addItem (14, "Blueprint", true, visualizer.gridStyle == 4);
        gridMenu.addItem (15, "Crosshairs", true, visualizer.gridStyle == 5);
        gridMenu.addItem (16, "Retro Scanlines", true, visualizer.gridStyle == 6);
        gridMenu.addItem (17, "Isometric Mesh", true, visualizer.gridStyle == 7);
        gridMenu.addItem (18, "Vertical Strips", true, visualizer.gridStyle == 8);
        gridMenu.addItem (19, "Large Blocks", true, visualizer.gridStyle == 9);
        gridMenu.addItem (20, "Radar Concentric", true, visualizer.gridStyle == 10);
        
        m.addSubMenu ("Grid Type", gridMenu);

        juce::PopupMenu groupingMenu;
        groupingMenu.addItem (300, "None", true, visualizer.groupingSize == 0);
        groupingMenu.addSeparator();
        groupingMenu.addItem (301, "Every 2 channels", true, visualizer.groupingSize == 2);
        groupingMenu.addItem (302, "Every 4 channels", true, visualizer.groupingSize == 4);
        groupingMenu.addItem (303, "Every 6 channels", true, visualizer.groupingSize == 6);
        groupingMenu.addItem (304, "Every 8 channels", true, visualizer.groupingSize == 8);
        groupingMenu.addItem (305, "Every 10 channels", true, visualizer.groupingSize == 10);
        
        m.addSubMenu ("Grouping", groupingMenu);
    }
    else if (i == 2) {
        for (int idx = 0; idx < (int)recordings.size(); ++idx) {
            m.addItem (200 + idx, recordings[idx]->fileName, true, idx == selectedRecordingIdx);
        }
        if (recordings.empty()) m.addItem (0, "No Recordings Loaded", false);
    }
    return m; 
}

void MainComponent::menuItemSelected (int i, int) 
{ 
    if (i == 1) loadCsvFile(); 
    else if (i == 9) loadXdfFile();
    else if (i == 2) loadEeglabFile();
    else if (i == 3) loadBrainVisionFile();
    else if (i == 4) loadEdfBdfFile();
    else if (i == 8) loadHdf5File();
    else if (i == 6) exportProcessedFile();
    else if (i == 7) exportHdf5File(false);
    else if (i == 17) exportHdf5File(true);
    else if (i == 21) savePresetFile();
    else if (i == 22) loadPresetFile();
    else if (i == 5) deleteRecording(selectedRecordingIdx);
    else if (i >= 10 && i <= 20) {
        visualizer.gridStyle = i - 10;
        visualizer.repaint();
    }
    else if (i >= 300 && i <= 305) {
        if (i == 300) visualizer.groupingSize = 0;
        else visualizer.groupingSize = (i - 300) * 2;
        
        // Mettre à jour les limites du scrollbar vertical car le nombre de "slots" effectifs change
        if (!visualizer.channels.empty()) {
            int numGaps = visualizer.groupingSize > 0 ? (int)(visualizer.channels.size() - 1) / visualizer.groupingSize : 0;
            visualizer.vScrollBar.setRangeLimits(0.0, (double)visualizer.channels.size() + (double)numGaps * 1.5);
        }
        visualizer.repaint();
    }
    else if (i >= 200 && i < 200 + (int)recordings.size()) {
        selectRecording(i - 200);
    }
    else if (i == 101) {
        auto* w = new PreferencesWindow(
            getPanSensitivityFactor(),
            getPanButtonSensitivityFactor(),
            getZoomWheelSensitivityPercent(),
            getZoomButtonFactorPercent(),
            getPipelineStripEnabled(),
            [this](int value) { setPanSensitivityFactor(value); },
            [this](int value) { setPanButtonSensitivityFactor(value); },
            [this](int value) { setZoomWheelSensitivityPercent(value); },
            [this](int value) { setZoomButtonFactorPercent(value); },
            [this](bool showBar) { setPipelineStripEnabled(showBar); resized(); });
        w->onClose = [this, w]() {
            juce::MessageManager::callAsync([this, w]() { preferenceWindows.removeObject(w); });
        };
        preferenceWindows.add(w);
    }
    else if (i == 100) juce::JUCEApplication::getInstance()->systemRequestedQuit();
}

void MainComponent::setPanSensitivityFactor(int level)
{
    panSensitivityFactor_ = juce::jlimit(1, 16, level);  // 1 = faible, 16 = forte
}

void MainComponent::setPanButtonSensitivityFactor(int level)
{
    panButtonSensitivityFactor_ = juce::jlimit(1, 16, level);  // 1 = faible, 16 = forte (bouton pan barre secondaire)
}

void MainComponent::setZoomWheelSensitivityPercent(int percent)
{
    zoomWheelSensitivityPercent_ = juce::jlimit(1, 25, percent);
}

void MainComponent::setZoomButtonFactorPercent(int percent)
{
    zoomButtonFactorPercent_ = juce::jlimit(10, 50, percent);
}

void MainComponent::setPipelineStripEnabled(bool enabled)
{
    pipelineStripEnabled_ = enabled;
}

void MainComponent::setBandB2ThresholdMode(Recording::BandB2ThresholdMode mode)
{
    if (bandB2ThresholdMode_ != mode)
    {
        bandB2ThresholdMode_ = mode;
        if (selectedRecordingIdx >= 0 && selectedRecordingIdx < (int)recordings.size())
            runBackgroundProcessing();
    }
}

bool MainComponent::canvasStateEquals(const CanvasState& a, const CanvasState& b)
{
    if (a.selectedRecordingIdx != b.selectedRecordingIdx) return false;
    if (a.positions != b.positions) return false;
    if (a.inputSources != b.inputSources) return false;
    if (a.appliedToolsByRecording.size() != b.appliedToolsByRecording.size()) return false;
    for (const auto& p : a.appliedToolsByRecording) {
        auto it = b.appliedToolsByRecording.find(p.first);
        if (it == b.appliedToolsByRecording.end()) return false;
        const auto& va = p.second;
        const auto& vb = it->second;
        if (va.size() != vb.size()) return false;
        for (size_t i = 0; i < va.size(); ++i) {
            if (va[i].name != vb[i].name || va[i].value != vb[i].value ||
                va[i].filterType != vb[i].filterType || va[i].order != vb[i].order ||
                va[i].q != vb[i].q || va[i].gain != vb[i].gain || va[i].slope != vb[i].slope)
                return false;
        }
    }
    return true;
}

void MainComponent::pushCanvasStateForUndo()
{
    CanvasState s;
    s.positions = toolPositionsOnCanvas;
    s.inputSources = toolInputSourceByRecording_;
    s.selectedRecordingIdx = selectedRecordingIdx;
    for (size_t i = 0; i < recordings.size(); ++i)
        s.appliedToolsByRecording[(int)i] = recordings[i]->appliedTools;
    // Éviter de pousser un état identique au sommet de la pile (doublons = un seul undo effectif)
    if (!undoCanvasStack_.empty() && canvasStateEquals(s, undoCanvasStack_.back()))
        return;
    if (undoCanvasStack_.size() >= kMaxUndoSteps)
        undoCanvasStack_.erase(undoCanvasStack_.begin());
    undoCanvasStack_.push_back(std::move(s));
    redoCanvasStack_.clear();
}

void MainComponent::undoCanvas()
{
    if (undoCanvasStack_.empty()) return;
    CanvasState current;
    current.positions = toolPositionsOnCanvas;
    current.inputSources = toolInputSourceByRecording_;
    current.selectedRecordingIdx = selectedRecordingIdx;
    for (size_t i = 0; i < recordings.size(); ++i)
        current.appliedToolsByRecording[(int)i] = recordings[i]->appliedTools;
    redoCanvasStack_.push_back(std::move(current));
    CanvasState& prev = undoCanvasStack_.back();
    toolPositionsOnCanvas = prev.positions;
    toolInputSourceByRecording_ = prev.inputSources;
    selectedRecordingIdx = prev.selectedRecordingIdx;
    for (const auto& p : prev.appliedToolsByRecording) {
        int recIdx = p.first;
        if (recIdx < 0 || recIdx >= (int)recordings.size()) continue;
        recordings[recIdx]->appliedTools = p.second;
        size_t count = p.second.size();
        auto it = toolPositionsOnCanvas.begin();
        while (it != toolPositionsOnCanvas.end()) {
            if (it->first.first == recIdx && it->first.second >= (int)count)
                it = toolPositionsOnCanvas.erase(it);
            else
                ++it;
        }
        if (toolInputSourceByRecording_.count(recIdx) && toolInputSourceByRecording_[recIdx].size() != count)
            toolInputSourceByRecording_[recIdx].resize(count);
    }
    undoCanvasStack_.pop_back();
    processingStrip.refreshFromCurrentRecording();
    homeCanvas.repaint();
    secondaryToolBar.repaint();
    updateVisualizerProcessing();
}

void MainComponent::redoCanvas()
{
    if (redoCanvasStack_.empty()) return;
    CanvasState current;
    current.positions = toolPositionsOnCanvas;
    current.inputSources = toolInputSourceByRecording_;
    current.selectedRecordingIdx = selectedRecordingIdx;
    for (size_t i = 0; i < recordings.size(); ++i)
        current.appliedToolsByRecording[(int)i] = recordings[i]->appliedTools;
    undoCanvasStack_.push_back(std::move(current));
    CanvasState& next = redoCanvasStack_.back();
    toolPositionsOnCanvas = next.positions;
    toolInputSourceByRecording_ = next.inputSources;
    selectedRecordingIdx = next.selectedRecordingIdx;
    for (const auto& p : next.appliedToolsByRecording) {
        int recIdx = p.first;
        if (recIdx < 0 || recIdx >= (int)recordings.size()) continue;
        recordings[recIdx]->appliedTools = p.second;
        size_t count = p.second.size();
        if (toolInputSourceByRecording_.count(recIdx) && toolInputSourceByRecording_[recIdx].size() != count)
            toolInputSourceByRecording_[recIdx].resize(count);
    }
    redoCanvasStack_.pop_back();
    processingStrip.refreshFromCurrentRecording();
    homeCanvas.repaint();
    secondaryToolBar.repaint();
    updateVisualizerProcessing();
}

bool MainComponent::canUndoCanvas() const
{
    return !undoCanvasStack_.empty();
}

bool MainComponent::canRedoCanvas() const
{
    return !redoCanvasStack_.empty();
}

int MainComponent::getToolInputSource(int recIdx, int toolIdx) const
{
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return -2;
    const int n = (int)recordings[recIdx]->appliedTools.size();
    if (toolIdx < 0 || toolIdx >= n) return -2;
    auto it = toolInputSourceByRecording_.find(recIdx);
    if (it == toolInputSourceByRecording_.end() || (int)it->second.size() != n)
        return (toolIdx == 0) ? -1 : (toolIdx - 1);  // défaut : chaîne linéaire
    return it->second[toolIdx];
}

void MainComponent::setToolInputSource(int recIdx, int toolIdx, int source)
{
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return;
    auto& rec = *recordings[recIdx];
    int n = (int)rec.appliedTools.size();
    if (toolIdx < 0 || toolIdx >= n) return;
    auto& vec = toolInputSourceByRecording_[recIdx];
    if ((int)vec.size() != n) {
        vec.resize(n);
        for (int j = 0; j < n; ++j) vec[j] = (j == 0) ? -1 : (j - 1);
    }
    vec[toolIdx] = source;
    auto key = std::make_pair(recIdx, toolIdx);
    if (source >= -1)
        connectionTimeByRecAndTool_[key] = juce::Time::getMillisecondCounterHiRes() * 0.001;
    else
        connectionTimeByRecAndTool_.erase(key);
    // Pipeline linéaire : une sortie ne peut alimenter qu'une seule entrée.
    if (source == -1) {
        for (int k = 0; k < n; ++k)
            if (k != toolIdx && vec[k] == -1) vec[k] = -2;
    } else if (source >= 0) {
        for (int k = 0; k < n; ++k)
            if (k != toolIdx && vec[k] == source) vec[k] = -2;
    }
}

double MainComponent::getInConnectionTime(int recIdx, int toolIdx) const
{
    auto it = connectionTimeByRecAndTool_.find({recIdx, toolIdx});
    return (it != connectionTimeByRecAndTool_.end()) ? it->second : -1.0;
}

const std::vector<std::vector<Recording::Channel>>* MainComponent::getPipelineStages(int recIdx) const
{
    auto it = pipelineStagesByRec_.find(recIdx);
    return (it != pipelineStagesByRec_.end()) ? &it->second : nullptr;
}

std::vector<int> MainComponent::getEffectiveToolOrder(int recIdx) const
{
    std::vector<int> order;
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return order;
    const int n = (int)recordings[recIdx]->appliedTools.size();
    if (n == 0) return order;
    int j = -1;
    for (int k = 0; k < n; ++k)
        if (getToolInputSource(recIdx, k) == -1) { j = k; break; }
    if (j < 0) return order;
    order.push_back(j);
    while (true) {
        int next = -1;
        for (int k = 0; k < n; ++k)
            if (getToolInputSource(recIdx, k) == j) { next = k; break; }
        if (next < 0) break;
        order.push_back(next);
        j = next;
    }
    return order;
}

int MainComponent::getEffectiveToolCount(int recIdx) const
{
    return (int)getEffectiveToolOrder(recIdx).size();
}

void MainComponent::ensureToolInputSourceSize(int recIdx)
{
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return;
    int n = (int)recordings[recIdx]->appliedTools.size();
    auto& vec = toolInputSourceByRecording_[recIdx];
    int oldSize = (int)vec.size();
    if (oldSize >= n) return;
    vec.resize(n);
    for (int j = oldSize; j < n; ++j)
        vec[j] = (j == 0) ? -1 : (j - 1);
}

void MainComponent::openToolWindowForIndex(int recIdx, int toolIdx)
{
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return;
    auto& rec = *recordings[recIdx];
    if (toolIdx < 0 || toolIdx >= (int)rec.appliedTools.size()) return;
    const juce::String name = rec.appliedTools[toolIdx].name;
    Recording::ToolInstance& tool = rec.appliedTools[toolIdx];

    if (name == "NOTCH") {
        auto* newWindow = new NotchWindow(name, recordings[recIdx].get());
        if (auto* content = dynamic_cast<NotchWindow::ContentComponent*>(newWindow->getContentComponent())) {
            content->setNotchToolIndex(toolIdx);
            content->setRecording(recordings[recIdx].get());
        }
        newWindow->onParameterChanged = [this, newWindow]() {
            if (selectedRecordingIdx >= 0) updateVisualizerProcessing();
            // BAND-MB active band -> topo follows (BandPower)
            if (auto* bandContent = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
            {
                const float low = bandContent->getBandFreqLow();
                const float high = bandContent->getBandFreqHigh();
                for (auto* topoWin : testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setActiveBand(low, high);
            }
        };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { notchWindows.removeObject(newWindow); });
        };
        notchWindows.add(newWindow);
    } else if (name == "BAND B1" || name == "BAND B2") {
        auto* newWindow = new BandB1Window(name, recordings[recIdx].get());
        if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent())) {
            content->setBandB1ToolIndex(toolIdx);
            auto* rec = recordings[recIdx].get();
            content->setRecording(rec);
            if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
            if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
            updateBandB2ZScorePsd(rec, content);
        }
        newWindow->onParameterChanged = [this]() { if (selectedRecordingIdx >= 0) updateVisualizerProcessing(); };
        newWindow->onBandListChanged = [this]() { processingStrip.refreshFromCurrentRecording(); };
        if (name == "BAND B2")
        {
            newWindow->getBandB2ThresholdMode = [this]() { return getBandB2ThresholdMode(); };
            newWindow->onBandB2ThresholdModeChanged = [this](Recording::BandB2ThresholdMode m) {
                setBandB2ThresholdMode(m);
                if (selectedRecordingIdx >= 0) updateVisualizerProcessing();
            };
            newWindow->getBandB2ThresholdPercent = [this](int toolIndex) -> float {
                if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return -1.0f;
                Recording* rec = recordings[selectedRecordingIdx].get();
                if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return -1.0f;
                if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return -1.0f;
                const float minF = 0.5f, maxF = 80.0f;
                double totalPower = 0.0;
                for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                    if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                        totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                if (totalPower <= 0.0) return -1.0f;
                const float thresholdDb = rec->appliedTools[toolIndex].thresholdDb;
                double thresholdPower = std::pow(10.0, (double)thresholdDb * 0.1);
                return (float)(100.0 * thresholdPower / totalPower);
            };
            newWindow->onBandB2ThresholdPercentChanged = [this](int toolIndex, float percent) {
                if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
                Recording* rec = recordings[selectedRecordingIdx].get();
                if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return;
                if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return;
                const float minF = 0.5f, maxF = 80.0f;
                double totalPower = 0.0;
                for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                    if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                        totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                if (totalPower <= 0.0) return;
                double thresholdPower = (double)(juce::jlimit(0.0f, 100.0f, percent) / 100.0f) * totalPower;
                float dB = (thresholdPower > 1e-30) ? (float)(10.0 * std::log10(thresholdPower)) : -70.0f;
                rec->appliedTools[toolIndex].thresholdDb = juce::jlimit(-68.0f, 96.0f, dB);  // plafond aligné avec BandB1Window kThresholdDbMax
                if (selectedRecordingIdx >= 0) updateVisualizerProcessing();
            };
            newWindow->onPsdBaselineChanged = [this, newWindow](double startSec, double endSec) {
                if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
                Recording* rec = recordings[selectedRecordingIdx].get();
                if (!rec) return;
                rec->psdBaselineStartSec = startSec;
                rec->psdBaselineEndSec = endSec;
                auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent());
                if (content) { updateBandB2ZScorePsd(rec, content); content->repaint(); }
            };
        }
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { bandB1Windows.removeObject(newWindow); });
        };
        bandB1Windows.add(newWindow);
    } else if (name == "LOW PASS" || name == "HIGH PASS" || name == "FILTER PRO") {
        auto* newWindow = new FilterParametersWindow(name);
        if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent())) {
            content->setRecording(recordings[recIdx].get());
            content->settings.filterCutoff = (float)tool.value;
            content->settings.filterOrder = tool.order;
            content->settings.filterQ = tool.q;
            content->settings.filterGain = tool.gain;
            content->settings.filterSlope = tool.slope;
            if (name == "FILTER PRO")
                content->typeSelector.setText(tool.filterType, juce::dontSendNotification);
            content->rightPanel.orderSlider.setValue(tool.order, juce::dontSendNotification);
            content->rightPanel.qSlider.setValue(tool.q, juce::dontSendNotification);
            content->rightPanel.slopeSlider.setValue(tool.slope, juce::dontSendNotification);
        }
        newWindow->onParameterChanged = [this, name, newWindow, toolIdx]() {
            if (selectedRecordingIdx >= 0 && toolIdx < (int)recordings[selectedRecordingIdx]->appliedTools.size()) {
                pushCanvasStateForUndo();
                auto& r = *recordings[selectedRecordingIdx];
                auto& t = r.appliedTools[toolIdx];
                if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent())) {
                    t.filterType = (name == "FILTER PRO") ? content->typeSelector.getText() : name;
                    t.order = content->settings.filterOrder;
                    t.q = content->settings.filterQ;
                    t.gain = content->settings.filterGain;
                    t.slope = content->settings.filterSlope;
                    t.value = content->settings.filterCutoff;
                }
                updateVisualizerProcessing();
            }
        };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { filterWindows.removeObject(newWindow); });
        };
        filterWindows.add(newWindow);
    } else if (name == "RE-REF") {
        auto* newWindow = new ReRefWindow(name, recordings[recIdx].get());
        if (auto* content = dynamic_cast<ReRefWindow::ContentComponent*>(newWindow->getContentComponent()))
        {
            content->setRecording(recordings[recIdx].get());
            content->setToolIndex(toolIdx);
        }
        newWindow->onParameterChanged = [this]() { if (selectedRecordingIdx >= 0) updateVisualizerProcessing(); };
        newWindow->onTopoBandSelected = [this](float lowHz, float highHz) {
            for (auto* topoWin : testWindows)
                if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                    topoContent->setActiveBand(lowHz, highHz);
        };
        newWindow->onLinesToggled = [this](bool show) {
            for (auto* topoWin : testWindows)
                if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                    topoContent->setShowContaminationLinesAfter(show);
        };
        newWindow->onDeltaHeadToggled = [this](bool show) {
            for (auto* topoWin : testWindows)
                if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                    topoContent->setShowDeltaHead(show);
        };
        newWindow->onVisualBypassChanged = [this, recIdx, toolIdx](bool enabled) {
            toolVisualBypassByRecAndTool_[{ recIdx, toolIdx }] = enabled;
            if (recIdx >= 0 && recIdx < (int)recordings.size())
                recordings[recIdx]->reRefBypass = enabled;
            if (selectedRecordingIdx >= 0) updateVisualizerProcessing();
        };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { reRefWindows.removeObject(newWindow); });
        };
        reRefWindows.add(newWindow);
    } else if (name == "SIGNAL PROCESSOR") {
        auto* newWindow = new SignalProcessorWindow(name, recordings[recIdx].get());
        newWindow->onParameterChanged = [this]() { if (selectedRecordingIdx >= 0) updateVisualizerProcessing(); };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { signalProcessorWindows.removeObject(newWindow); });
        };
        signalProcessorWindows.add(newWindow);
    } else if (name == "SENSOR HEALTH CHECK") {
        auto* newWindow = new SensorHealthCheckWindow(name, recordings[recIdx].get());
        newWindow->onParameterChanged = [this]() { if (selectedRecordingIdx >= 0) updateVisualizerProcessing(); };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { sensorHealthCheckWindows.removeObject(newWindow); });
        };
        sensorHealthCheckWindows.add(newWindow);
    } else if (name == "STATSS") {
        auto* newWindow = new StatssWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { statssWindows.removeObject(newWindow); });
        };
        statssWindows.add(newWindow);
    } else if (name == "TEMPLATE") {
        auto* newWindow = new TemplateWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { templateWindows.removeObject(newWindow); });
        };
        templateWindows.add(newWindow);
    } else if (name == "Exponent") {
        auto* newWindow = new TestWindow(name, recordings[recIdx].get());
        // Click electrode -> set PSD reference channel
        newWindow->setOnElectrodeClicked([this](int channelIndex) {
            if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
            Recording* rec = recordings[selectedRecordingIdx].get();
            if (!rec) return;
            rec->psdReferenceChannelIndex = channelIndex;

            auto computeSpec = [](const std::vector<Recording::Channel>& chs, double sr, int fftSize, int refIdx) -> std::vector<float> {
                if (chs.empty()) return {};
                if (refIdx >= 0 && refIdx < (int)chs.size())
                    return SignalProcessor::calculateFFT(chs[(size_t)refIdx].samples, sr, fftSize);
                // fallback: average across channels
                std::vector<float> avg;
                for (int i = 0; i < (int)chs.size(); ++i)
                {
                    auto spec = SignalProcessor::calculateFFT(chs[(size_t)i].samples, sr, fftSize);
                    if (i == 0) avg = spec;
                    else for (size_t f = 0; f < spec.size() && f < avg.size(); ++f) avg[f] += spec[f];
                }
                if ((int)chs.size() > 1 && !avg.empty())
                    for (auto& v : avg) v /= (float)chs.size();
                return avg;
            };

            const int fftSize = 4096;
            rec->originalFftDataDb = computeSpec(rec->originalChannels, rec->sampleRate, fftSize, rec->psdReferenceChannelIndex);
            rec->fftDataDb = computeSpec(rec->channels, rec->sampleRate, fftSize, rec->psdReferenceChannelIndex);

            if (!rec->originalFftDataDb.empty())
            {
                rec->fftFreqs.resize(rec->originalFftDataDb.size());
                for (size_t f = 0; f < rec->fftFreqs.size(); ++f)
                    rec->fftFreqs[f] = (float)f * (float)rec->sampleRate / (float)fftSize;
            }

            for (auto* win : bandB1Windows)
            {
                if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(win->getContentComponent()))
                {
                    if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                        content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
                    if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                        content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
                    updateBandB2ZScorePsd(rec, content);
                    content->repaint();
                }
            }

            // Re-run processing so OUT spectrum stays consistent with tools
            updateVisualizerProcessing();
        });
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { testWindows.removeObject(newWindow); });
        };
        testWindows.add(newWindow);
    }
}

void MainComponent::selectRecording(int index)
{
    if (index >= 0 && index < (int)recordings.size()) {
        selectedRecordingIdx = index;
        // Position par défaut de la case "Signal" au centre du plan 2D
        if (toolPositionsOnCanvas.find({index, -1}) == toolPositionsOnCanvas.end()) {
            const int cx = MainComponent::HomeCanvas::canvasWidth_  / 2 - 84;  // crate 168/2
            const int cy = MainComponent::HomeCanvas::canvasHeight_ / 2 - 45;  // crate 90/2
            toolPositionsOnCanvas[{index, -1}] = juce::Point<int>(cx, cy);
        }
        auto& rec = *recordings[index];
        
        // Calculer le spectre original UNE SEULE FOIS au chargement (canal ref PSD si défini)
        if (rec.originalFftDataDb.empty() && !rec.originalChannels.empty())
        {
            const int fftSize = 4096;
            auto computeSpec = [](const std::vector<Recording::Channel>& chs, double sr, int fftSize, int refIdx) -> std::vector<float> {
                if (chs.empty()) return {};
                if (refIdx >= 0 && refIdx < (int)chs.size())
                    return SignalProcessor::calculateFFT(chs[(size_t)refIdx].samples, sr, fftSize);
                std::vector<float> avg;
                for (int i = 0; i < (int)chs.size(); ++i)
                {
                    auto spec = SignalProcessor::calculateFFT(chs[(size_t)i].samples, sr, fftSize);
                    if (i == 0) avg = spec;
                    else for (size_t f = 0; f < spec.size() && f < avg.size(); ++f) avg[f] += spec[f];
                }
                if ((int)chs.size() > 1 && !avg.empty())
                    for (auto& v : avg) v /= (float)chs.size();
                return avg;
            };

            rec.originalFftDataDb = computeSpec(rec.originalChannels, rec.sampleRate, fftSize, rec.psdReferenceChannelIndex);
            rec.fftFreqs.resize(rec.originalFftDataDb.size());
            for (size_t f = 0; f < rec.originalFftDataDb.size(); ++f)
                rec.fftFreqs[f] = (float)f * (float)rec.sampleRate / (float)fftSize;
        }

        // Update all open SignalProcessorWindows with the new recording
        for (auto* win : signalProcessorWindows)
        {
            if (auto* content = dynamic_cast<SignalProcessorWindow::ContentComponent*>(win->getContentComponent()))
            {
                content->setRecording(&rec);
            }
        }

        // Update all open StatssWindows with the new recording
        for (auto* win : statssWindows)
        {
            if (auto* content = dynamic_cast<StatssWindow::ContentComponent*>(win->getContentComponent()))
            {
                content->setRecording(&rec);
            }
        }

        // Update all open FilterParametersWindows with the new recording (sampleRate for filter response)
        for (auto* win : filterWindows)
        {
            if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(win->getContentComponent()))
            {
                content->setRecording(&rec);
            }
        }
        for (auto* win : notchWindows)
        {
            if (auto* content = dynamic_cast<NotchWindow::ContentComponent*>(win->getContentComponent()))
                content->setRecording(&rec);
        }

        // Update all open BandB1Windows with the new recording (FFT IN/OUT)
        for (auto* win : bandB1Windows)
        {
            if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(win->getContentComponent()))
            {
                content->setRecording(&rec);
                if (!rec.fftFreqs.empty() && !rec.originalFftDataDb.empty())
                    content->setPsdIn(rec.fftFreqs, rec.originalFftDataDb);
                if (!rec.fftFreqs.empty() && !rec.fftDataDb.empty())
                    content->setPsdOut(rec.fftFreqs, rec.fftDataDb);
                updateBandB2ZScorePsd(&rec, content);
            }
        }

        visualizer.loadFromRecording(rec);
        visualizer.currentRecording = recordings[index].get(); // Stocker le pointeur pour le renommage
        updateStatus("ACTIVE: " + recordings[index]->fileName);
        sideBar.repaint();
        homeCanvas.repaint();
        processingStrip.updateFileSelector();
        processingStrip.refreshFromCurrentRecording();
    }
}

void MainComponent::updateVisualizerProcessing()
{
    homeCanvas.repaint();
    if (selectedRecordingIdx >= 0 && selectedRecordingIdx < (int)recordings.size())
    {
        runBackgroundProcessing();
    }
}

void MainComponent::runBackgroundProcessing()
{
    if (processingInProgress)
    {
        updatePending = true;
        return;
    }

    auto now = juce::Time::getMillisecondCounter();
    if (now - lastUpdateTime < 50)
    {
        updatePending = true;
        return;
    }

    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size())
        return;

    processingInProgress = true;
    updatePending = false;
    lastUpdateTime = now;

    auto* recPtr = recordings[selectedRecordingIdx].get();
    int recIdxForStages = selectedRecordingIdx;
    std::vector<int> order = getEffectiveToolOrder(selectedRecordingIdx);
    std::vector<Recording::ToolInstance> tools;
    for (int idx : order)
        if (idx >= 0 && idx < (int)recPtr->appliedTools.size())
        {
            const auto& t = recPtr->appliedTools[(size_t)idx];
            const bool visualBypass = [&]() -> bool {
                auto it = toolVisualBypassByRecAndTool_.find({ selectedRecordingIdx, idx });
                return it != toolVisualBypassByRecAndTool_.end() && it->second;
            }();
            if (visualBypass && t.name.equalsIgnoreCase("RE-REF"))
                continue;
            tools.push_back(t);
        }
    auto sampleRate = recPtr->sampleRate;
    auto originalChannels = recPtr->originalChannels;
    const auto bandB2Mode = bandB2ThresholdMode_;

    threadPool.addJob(std::function<juce::ThreadPoolJob::JobStatus()>([this, recPtr, recIdxForStages, tools, sampleRate, originalChannels, bandB2Mode]() -> juce::ThreadPoolJob::JobStatus
    {
        if (originalChannels.empty()) return juce::ThreadPoolJob::jobHasFinished;

        int numChannels = (int)originalChannels.size();
        std::vector<Recording::Channel> processedChannels = originalChannels;
        std::vector<std::vector<Recording::Channel>> stages;

        // 1. Filtrage + construction des étapes intermédiaires (signal après chaque outil)
        for (int k = 0; k < (int)tools.size(); ++k)
        {
            std::vector<Recording::ToolInstance> subset(tools.begin(), tools.begin() + k + 1);
            auto stageChannels = originalChannels;
            SignalProcessor::processChannelsInPlace(stageChannels, sampleRate, subset);
            stages.push_back(std::move(stageChannels));
        }

        // 2. Dernier état = sortie complète (pour recPtr->channels)
        processedChannels = originalChannels;
        SignalProcessor::processChannelsInPlace(processedChannels, sampleRate, tools);

        // 2b. Calcul des flags de dépassement de threshold pour les bandes B2
        std::vector<Recording::BandB2EpochThresholdFlags> bandB2Flags;
        int epochSize = 0;
        int numEpochs = 0;
        if (sampleRate > 0.0)
        {
            const float epochDurationSeconds = 5.0f;
            epochSize = (int)std::round(sampleRate * epochDurationSeconds);

            if (epochSize > 0 && !processedChannels.empty() && !processedChannels[0].samples.empty())
            {
                const int totalSamples = (int)processedChannels[0].samples.size();
                numEpochs = totalSamples / epochSize;

                if (numEpochs > 0)
                {
                    for (int toolIdx = 0; toolIdx < (int)recPtr->appliedTools.size(); ++toolIdx)
                    {
                        const auto& t = recPtr->appliedTools[(size_t)toolIdx];
                        if (!t.name.equalsIgnoreCase("BAND B2"))
                            continue;
                        if (!(t.freqLow > 0.0f && t.freqHigh > t.freqLow))
                            continue;

                        Recording::BandB2EpochThresholdFlags flags;
                        flags.toolIndex = toolIdx;
                        flags.freqLow = t.freqLow;
                        flags.freqHigh = t.freqHigh;
                        flags.thresholdDb = t.thresholdDb;
                        flags.epochDurationSeconds = epochDurationSeconds;
                        flags.epochsAboveThreshold.assign((size_t)numEpochs, false);

                        for (int e = 0; e < numEpochs; ++e)
                        {
                            const int startSample = e * epochSize;
                            const int endSample = startSample + epochSize;

                            float bandPowerSum = 0.0f;
                            int bandBinsTotal = 0;

                            for (int ch = 0; ch < numChannels; ++ch)
                            {
                                // Pour la détection de dépassement de threshold, on calcule la puissance de bande
                                // sur le signal brut (même référentiel que fftDataDb / threshold en REL), pas sur le
                                // signal déjà filtré par tous les outils.
                                const auto& samples = originalChannels[ch].samples;
                                if (endSample > (int)samples.size())
                                    break;

                                std::vector<float> windowSamples(samples.begin() + startSample, samples.begin() + endSample);
                                auto spec = SignalProcessor::calculateFFT(windowSamples, sampleRate, epochSize);
                                if (spec.empty())
                                    continue;

                                const int n = (int)spec.size() * 2;
                                for (int bin = 0; bin < (int)spec.size(); ++bin)
                                {
                                    const float f = (float)bin * (float)sampleRate / (float)n;
                                    if (f >= flags.freqLow && f <= flags.freqHigh)
                                    {
                                        bandPowerSum += spec[(size_t)bin];
                                        ++bandBinsTotal;
                                    }
                                }
                            }

                            if (bandBinsTotal > 0)
                            {
                                const float avgBandPower = bandPowerSum / (float)bandBinsTotal;
                                if (avgBandPower > flags.thresholdDb)
                                    flags.epochsAboveThreshold[(size_t)e] = true;
                            }
                        }

                        bandB2Flags.push_back(std::move(flags));
                    }
                }
            }

            // REJECT ou INTERPOLATE : remplacer les époques où au moins une bande B2 dépasse le threshold
            if ((bandB2Mode == Recording::BandB2ThresholdMode::Reject || bandB2Mode == Recording::BandB2ThresholdMode::Interpolate)
                && !bandB2Flags.empty() && epochSize > 0 && numEpochs > 0)
            {
                std::vector<bool> epochAnyAbove((size_t)numEpochs, false);
                for (const auto& f : bandB2Flags)
                    for (int e = 0; e < numEpochs; ++e)
                        if (f.epochsAboveThreshold[(size_t)e])
                            epochAnyAbove[(size_t)e] = true;

                if (bandB2Mode == Recording::BandB2ThresholdMode::Reject)
                {
                    std::vector<Recording::ToolInstance> toolsWithoutB2;
                    for (const auto& t : tools)
                        if (!t.name.equalsIgnoreCase("BAND B2"))
                            toolsWithoutB2.push_back(t);
                    std::vector<Recording::Channel> processedWithoutB2 = originalChannels;
                    for (int i = 0; i < numChannels; ++i)
                        processedWithoutB2[i].samples = SignalProcessor::processChannel(originalChannels[i].samples, sampleRate, toolsWithoutB2);

                    for (int e = 0; e < numEpochs; ++e)
                    {
                        if (!epochAnyAbove[(size_t)e]) continue;
                        const int start = e * epochSize;
                        const int end = start + epochSize;
                        for (int ch = 0; ch < numChannels; ++ch)
                        {
                            const auto& src = processedWithoutB2[ch].samples;
                            auto& dst = processedChannels[ch].samples;
                            for (int j = start; j < end && j < (int)src.size() && j < (int)dst.size(); ++j)
                                dst[(size_t)j] = src[(size_t)j];
                        }
                    }
                }
                else if (bandB2Mode == Recording::BandB2ThresholdMode::Interpolate)
                {
                    for (int ch = 0; ch < numChannels; ++ch)
                    {
                        auto& smp = processedChannels[ch].samples;
                        const int totalSamples = (int)smp.size();
                        for (int e = 0; e < numEpochs; ++e)
                        {
                            if (!epochAnyAbove[(size_t)e]) continue;
                            const int start = e * epochSize;
                            const int end = std::min(start + epochSize, totalSamples);
                            if (start >= end) continue;

                            int prevValid = -1;
                            for (int e0 = e - 1; e0 >= 0; --e0)
                                if (!epochAnyAbove[(size_t)e0]) { prevValid = e0; break; }
                            int nextValid = -1;
                            for (int e1 = e + 1; e1 < numEpochs; ++e1)
                                if (!epochAnyAbove[(size_t)e1]) { nextValid = e1; break; }

                            const int prevEnd = (prevValid >= 0) ? (prevValid + 1) * epochSize : start;
                            const int nextStart = (nextValid >= 0) ? nextValid * epochSize : end;
                            const int prevSampleIdx = prevEnd - 1;
                            const int nextSampleIdx = nextStart;

                            if (prevValid >= 0 && nextValid >= 0 && prevSampleIdx >= 0 && nextSampleIdx < totalSamples)
                            {
                                const float vPrev = smp[(size_t)prevSampleIdx];
                                const float vNext = smp[(size_t)nextSampleIdx];
                                for (int s = start; s < end; ++s)
                                {
                                    const float t = (end - start) > 1 ? (float)(s - start) / (float)(end - start - 1) : 0.0f;
                                    smp[(size_t)s] = (1.0f - t) * vPrev + t * vNext;
                                }
                            }
                            else if (nextValid >= 0 && nextSampleIdx < totalSamples)
                            {
                                const float v = smp[(size_t)nextSampleIdx];
                                for (int s = start; s < end; ++s)
                                    smp[(size_t)s] = v;
                            }
                            else if (prevValid >= 0 && prevSampleIdx >= 0)
                            {
                                const float v = smp[(size_t)prevSampleIdx];
                                for (int s = start; s < end; ++s)
                                    smp[(size_t)s] = v;
                            }
                        }
                    }
                }
            }
        }

        // 3. Spectre filtré (canal ref PSD si défini)
        int fftSize = 4096;
        std::vector<float> avgFilteredSpectrum;
        const int refIdx = recPtr->psdReferenceChannelIndex;
        if (refIdx >= 0 && refIdx < (int)processedChannels.size())
        {
            avgFilteredSpectrum = SignalProcessor::calculateFFT(processedChannels[(size_t)refIdx].samples, sampleRate, fftSize);
        }
        else
        {
            for (int i = 0; i < numChannels; ++i)
            {
                auto spec = SignalProcessor::calculateFFT(processedChannels[(size_t)i].samples, sampleRate, fftSize);
                if (i == 0) avgFilteredSpectrum = spec;
                else { for (size_t f = 0; f < spec.size() && f < avgFilteredSpectrum.size(); ++f) avgFilteredSpectrum[f] += spec[f]; }
            }
            if (numChannels > 1 && !avgFilteredSpectrum.empty()) {
                for (auto& s : avgFilteredSpectrum) s /= (float)numChannels;
            }
        }

        // 4. Mise à jour UI (dont étapes pour les crates)
        juce::MessageManager::callAsync([this, recPtr, recIdxForStages, processedChannels, avgFilteredSpectrum, stages, bandB2Flags]() 
        {
            if (selectedRecordingIdx >= 0 && recordings[selectedRecordingIdx].get() == recPtr)
            {
                recPtr->channels = processedChannels;
                recPtr->fftDataDb = avgFilteredSpectrum;
                pipelineStagesByRec_[recIdxForStages] = stages;
                recPtr->bandB2EpochFlags = bandB2Flags;

                visualizer.updateChannelsOnly(recPtr->channels);
                
                for (auto* win : filterWindows)
                {
                    if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(win->getContentComponent()))
                    {
                        content->updateActualSpectrum(recPtr->fftFreqs, recPtr->fftDataDb, recPtr->originalFftDataDb);
                    }
                }

                // Update all open BandB1Windows with current PSD IN / OUT
                for (auto* win : bandB1Windows)
                {
                    if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(win->getContentComponent()))
                    {
                        if (!recPtr->fftFreqs.empty() && !recPtr->originalFftDataDb.empty())
                            content->setPsdIn(recPtr->fftFreqs, recPtr->originalFftDataDb);
                        if (!recPtr->fftFreqs.empty() && !recPtr->fftDataDb.empty())
                            content->setPsdOut(recPtr->fftFreqs, recPtr->fftDataDb);
                        updateBandB2ZScorePsd(recPtr, content);
                    }
                }
                homeCanvas.repaint();
            }

            processingInProgress = false;
            if (updatePending) runBackgroundProcessing();
        });

        return juce::ThreadPoolJob::jobHasFinished;
    }));
}

void MainComponent::deleteRecording(int index)
{
    if (index >= 0 && index < (int)recordings.size()) {
        bool wasSelected = (index == selectedRecordingIdx);
        toolInputSourceByRecording_.erase(index);
        std::map<int, std::vector<int>> newSrc;
        for (const auto& kv : toolInputSourceByRecording_) {
            if (kv.first < index) newSrc[kv.first] = kv.second;
            else if (kv.first > index) newSrc[kv.first - 1] = kv.second;
        }
        toolInputSourceByRecording_ = std::move(newSrc);
        recordings.erase(recordings.begin() + index);
        
        if (recordings.empty()) {
            selectedRecordingIdx = -1;
            visualizer.clearData();
            updateStatus("ALL FILES UNLOADED");
        } else if (wasSelected) {
            selectRecording(juce::jmax(0, index - 1));
        } else if (index < selectedRecordingIdx) {
            selectedRecordingIdx--;
        }
        
        processingStrip.updateFileSelector();
        processingStrip.refreshFromCurrentRecording();
        sideBar.repaint();
        homeCanvas.repaint();
        resized();
    }
}

float calculateHealthScore(const std::vector<float>& samples)
{
    if (samples.empty())
        return 0.0f;

    // 1. Calculate Mean Impedance (placeholder - usually requires specific hardware data)
    // For now, we'll use a proxy: high variance/amplitude might imply poor contact (high impedance)
    float sum = 0.0f;
    float sumSq = 0.0f;
    for (float s : samples)
    {
        sum += s;
        sumSq += s * s;
    }
    float mean = sum / (float)samples.size();
    float variance = (sumSq / (float)samples.size()) - (mean * mean);
    float impedanceProxy = std::sqrt(std::abs(variance)); // Higher variance -> worse impedance

    // 2. Calculate RMS Noise
    // For simplicity, directly using RMS of the signal as a noise proxy (ideally, band-pass filtered)
    float rmsNoise = std::sqrt(sumSq / (float)samples.size());

    // 3. Number of Outliers
    // Using a simple Z-score based outlier detection (e.g., > 3 standard deviations from mean)
    float stdDev = std::sqrt(std::abs(variance));
    int outlierCount = 0;
    const float outlierThresholdStdDev = 3.0f;
    for (float s : samples)
    {
        if (std::abs(s - mean) > outlierThresholdStdDev * stdDev)
        {
            outlierCount++;
        }
    }
    float outlierRatio = (float)outlierCount / (float)samples.size();

    // Combine metrics into a 0-100 score
    // Lower impedanceProxy, lower rmsNoise, lower outlierRatio should result in higher score.
    // These weights are arbitrary and would need calibration with real data.
    float impedanceScore = juce::jlimit(0.0f, 100.0f, 100.0f - (impedanceProxy * 5.0f)); // Scale to 0-100, higher proxy means lower score
    float noiseScore = juce::jlimit(0.0f, 100.0f, 100.0f - (rmsNoise * 2.0f));           // Scale to 0-100
    float outlierScore = juce::jlimit(0.0f, 100.0f, 100.0f - (outlierRatio * 500.0f));   // Scale to 0-100

    // Combine scores with some weighting
    float healthScore = (impedanceScore * 0.3f) + (noiseScore * 0.4f) + (outlierScore * 0.3f);
    return juce::jlimit(0.0f, 100.0f, healthScore);
}

double MainComponent::getUnitScaleFactorToMicrovolts(const juce::String& unit)
{
    juce::String u = unit.trim().toLowerCase();
    if (u == "v") return 1e6;
    if (u == "mv") return 1000.0;
    if (u == "uv" || u == juce::String::fromUTF8("µv") || u.containsChar(0x00B5)) return 1.0;
    return 1.0;
}

void MainComponent::normalizeRecordingUnits(Recording& rec, const juce::String& unit)
{
    double factor = getUnitScaleFactorToMicrovolts(unit);
    if (factor == 1.0) return;
    for (auto& ch : rec.channels)
        for (float& s : ch.samples) s = (float)((double)s * factor);
}

void MainComponent::normalizeRecordingUnitsPerChannel(Recording& rec, const std::vector<juce::String>& unitsPerChannel)
{
    for (size_t i = 0; i < rec.channels.size() && i < unitsPerChannel.size(); ++i)
    {
        double factor = getUnitScaleFactorToMicrovolts(unitsPerChannel[i]);
        if (factor == 1.0) continue;
        for (float& s : rec.channels[i].samples) s = (float)((double)s * factor);
    }
}

void MainComponent::loadCsvFileDirect(const juce::File& file) {
    if (!file.existsAsFile()) {
        return;
    }
    
    updateStatus("LOADING CSV...");

    // Fallback C++ loader (ancienne méthode, robuste, sans Python)
    auto loadCsvFallback = [this, file]() {
        DBG_TO_FILE("CSV fallback loader: " << file.getFullPathName());
        updateStatus("LOADING CSV (fallback mode)...");

        juce::FileInputStream stream(file);
        if (!stream.openedOk()) return;

        auto newRec = std::make_unique<Recording>();
        newRec->fileName = file.getFileName();

        juce::String headerLine = stream.readNextLine();
        juce::StringArray headers = juce::StringArray::fromTokens(headerLine, ",;", "");
        std::vector<int> eegColumnIndices;
        int markerColumnIndex = -1;
        int timeColumnIndex = -1;
        for (int k = 0; k < headers.size(); ++k) {
            juce::String h = headers[k].trim().toLowerCase();
            if (h.contains("marker") || h.contains("trigger") || h.contains("event") || h.contains("status")) markerColumnIndex = k;
            else if (h.contains("time") || h.contains("sec") || h.contains("timestamp")) {
                if (timeColumnIndex < 0) timeColumnIndex = k;
            } else {
                eegColumnIndices.push_back(k);
                newRec->channels.push_back({headers[k].trim(), {}});
            }
        }

        bool sampleRateInferredFromTimestamps = false;
        int samplesLoaded = 0;
        float lastMarkerValue = 0.0f;
        double t0 = 0.0, t1 = 0.0;
        while (!stream.isExhausted()) {
            juce::String line = stream.readNextLine();
            if (line.isEmpty()) continue;
            juce::StringArray values = juce::StringArray::fromTokens(line, ",;", "");
            if (values.size() < (int)headers.size()) continue;
            if (timeColumnIndex >= 0 && timeColumnIndex < values.size()) {
                double t = values[timeColumnIndex].trim().getDoubleValue();
                if (samplesLoaded == 0) t0 = t;
                else if (samplesLoaded == 1) {
                    t1 = t;
                    double dt = t1 - t0;
                    if (dt > 0.0) {
                        newRec->sampleRate = 1.0 / dt;
                        sampleRateInferredFromTimestamps = true;
                    }
                }
            }
            for (int k = 0; k < (int)eegColumnIndices.size(); ++k)
                newRec->channels[k].samples.push_back(values[eegColumnIndices[k]].trim().getFloatValue());

            if (markerColumnIndex != -1) {
                float markerVal = values[markerColumnIndex].trim().getFloatValue();
                if (markerVal != 0.0f && markerVal != lastMarkerValue)
                    newRec->markers.push_back({ (double)samplesLoaded / newRec->sampleRate, "EVT: " + juce::String(markerVal, 0) });
                lastMarkerValue = markerVal;
            }
            samplesLoaded++;
        }

        if (samplesLoaded > 0 && !sampleRateInferredFromTimestamps) {
            auto* aw = new juce::AlertWindow(
                "Sample rate",
                "No sampling rate could be detected from the file (no time/timestamp column or invalid timestamps).\nPlease confirm or enter the sample rate (Hz):",
                juce::AlertWindow::QuestionIcon);
            aw->addTextEditor("sampleRate", "250", "Sample rate (Hz):");
            aw->addButton("OK", 1);
            aw->addButton("Cancel", 0);
            aw->enterModalState(true, juce::ModalCallbackFunction::create([this, newRec = std::move(newRec), samplesLoaded, aw](int result) mutable {
                if (result != 1) {
                    updateStatus("CSV loading cancelled");
                    return;
                }
                double entered = aw->getTextEditorContents("sampleRate").trim().getDoubleValue();
                if (entered > 0.0) newRec->sampleRate = entered;
                newRec->totalSamples = samplesLoaded;
                newRec->totalDuration = (double)samplesLoaded / newRec->sampleRate;
                newRec->originalChannels = newRec->channels;
                float totalHealthScore = 0.0f;
                newRec->electrodeHealthScores.reserve(newRec->channels.size());
                for (const auto& channel : newRec->channels)
                {
                    float score = calculateHealthScore(channel.samples);
                    newRec->electrodeHealthScores.push_back(score);
                    totalHealthScore += score;
                }
                newRec->globalHealthScore = totalHealthScore / (float)newRec->channels.size();
                recordings.push_back(std::move(newRec));
                processingStrip.updateFileSelector();
                selectRecording((int)recordings.size() - 1);
                updateStatus("DATASET LOADED");
                resized();
            }), true);
            return;
        }

        if (samplesLoaded > 0) {
            newRec->totalSamples = samplesLoaded;
            newRec->totalDuration = (double)samplesLoaded / newRec->sampleRate;
            newRec->originalChannels = newRec->channels;

            // Calculate health scores
            float totalHealthScore = 0.0f;
            newRec->electrodeHealthScores.reserve(newRec->channels.size());
            for (const auto& channel : newRec->channels)
            {
                float score = calculateHealthScore(channel.samples);
                newRec->electrodeHealthScores.push_back(score);
                totalHealthScore += score;
            }
            newRec->globalHealthScore = totalHealthScore / (float)newRec->channels.size();

            recordings.push_back(std::move(newRec));
            processingStrip.updateFileSelector();
            selectRecording((int)recordings.size() - 1);
            updateStatus("DATASET LOADED");
            resized();
        }
    };

    // Pour l’instant, désactiver complètement le chemin Python et utiliser
    // systématiquement le loader C++ (plus robuste, pas de crash possible côté Python).
    loadCsvFallback();
    return;

    // Use Python script for CSV loading with FOOOF analysis (similar to XDF)
    juce::File pythonScript = juce::File::getSpecialLocation(juce::File::currentApplicationFile)
                              .getParentDirectory() // ...\\Debug
                              .getParentDirectory() // ...\\SignalStudio_artefacts
                              .getParentDirectory() // ...\\build
                              .getParentDirectory() // ...\\Signal Studio (project root)
                              .getChildFile("csv_loader.py");
    
    DBG_TO_FILE("DEBUG (C++): Loading CSV with Python script: " << pythonScript.getFullPathName());
    
    if (!pythonScript.existsAsFile())
    {
        DBG_TO_FILE("WARNING: csv_loader.py not found, using fallback CSV loading");
        loadCsvFallback();
        return;
    }
    
    // Use Python script for CSV loading with FOOOF
    juce::String command = "python3 \"" + pythonScript.getFullPathName().replace("\\\\", "/") + "\" \"" + file.getFullPathName().replace("\\\\", "/") + "\"";
    DBG_TO_FILE("DEBUG (C++): Python command: " << command);
    
    juce::ChildProcess pythonProcess;
    if (pythonProcess.start(command))
    {
        juce::String pythonOutput = pythonProcess.readAllProcessOutput();
        
        int exitCode = pythonProcess.getExitCode();
        
        if (exitCode != 0)
        {
            DBG_TO_FILE("ERROR (C++): Python script exited with code: " << exitCode);
            updateStatus("ERROR: CSV loading failed (exit code: " + juce::String(exitCode) + "), falling back to legacy loader");
            loadCsvFallback();
            return;
        }
        
        // Separate debug messages from the actual JSON payload (same as XDF)
        juce::StringArray pythonOutputLines;
        pythonOutputLines.addLines(pythonOutput.replace("\r\n", "\n"));
        juce::String jsonString = "";
        
        for (const auto& line : pythonOutputLines)
        {
            if (line.startsWith("DEBUG:"))
            {
                DBG_TO_FILE("PYTHON DEBUG: " << line);
            }
            else if (line.startsWith("ERROR:"))
            {
                DBG_TO_FILE("PYTHON ERROR: " << line);
            }
            else
            {
                jsonString << line << "\n";
            }
        }
        
        juce::String jsonOutput = jsonString.trim();
        
        // Parse JSON (same logic as XDF loading)
        juce::var parsedJson;
        juce::Result parseResult = juce::JSON::parse(jsonOutput, parsedJson);
        
        if (parseResult.failed())
        {
            DBG_TO_FILE("ERROR (C++): Failed to parse JSON output from Python script.");
            DBG_TO_FILE("Raw JSON string: " << jsonOutput.substring(0, 200));
            updateStatus("ERROR: Invalid JSON output from Python script, falling back to legacy loader");
            loadCsvFallback();
            return;
        }
        
        // Check for error in JSON
        if (parsedJson.hasProperty("error") && !parsedJson["error"].isVoid())
        {
            juce::String errorMsg = parsedJson["error"];
            DBG_TO_FILE("ERROR (C++): Python script reported error: " << errorMsg);
            updateStatus("ERROR: " + errorMsg + " (falling back to legacy CSV loader)");
            loadCsvFallback();
            return;
        }
        
        // Load data from JSON (reuse XDF loading logic)
        loadCsvFileFromJson(parsedJson, file.getFileName());
    }
    else
    {
        DBG_TO_FILE("ERROR (C++): Failed to start Python process");
        updateStatus("ERROR: Failed to start Python process, falling back to legacy loader");
        loadCsvFallback();
    }
}

void MainComponent::loadCsvFile() { 
    fileChooser = std::make_unique<juce::FileChooser> ("SELECT DATASET", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.csv"); 
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) { 
        auto file = fc.getResult(); 
        if (file.existsAsFile()) {
            loadCsvFileDirect(file);
        } 
    }); 
}
void MainComponent::loadEeglabFile() {
    fileChooser = std::make_unique<juce::FileChooser> ("SELECT EEGLAB .SET", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.set");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
        auto setFile = fc.getResult();
        if (setFile.existsAsFile()) {
            updateStatus ("LOADING EEGLAB...");
            DBG_TO_FILE("[EEGLAB] Loading: " << setFile.getFullPathName() << " (size=" << setFile.getSize() << ")");

            juce::File fdtFile = setFile.withFileExtension(".fdt");
            if (!fdtFile.existsAsFile()) fdtFile = setFile.getSiblingFile(setFile.getFileNameWithoutExtension() + ".fdt");
            DBG_TO_FILE("[EEGLAB] .fdt path: " << fdtFile.getFullPathName() << " exists=" << (fdtFile.existsAsFile() ? "yes" : "no"));

            int nbchan = 0;
            int pnts = 0;
            double srate = 250.0;
            juce::String eeglabUnit = "uV";
            bool mat5HasData = false;
            std::vector<float> mat5Data;

            // 1. Try to read .set as text
            juce::String content;
            {
                juce::FileInputStream stream(setFile);
                if (stream.openedOk()) content = stream.readEntireStreamAsString();
            }
            DBG_TO_FILE("[EEGLAB] .set read ok, length=" << content.length() << " contains(nbchan)=" << (content.contains("nbchan") ? "yes" : "no") << " contains(srate)=" << (content.contains("srate") ? "yes" : "no"));

            if (content.contains("nbchan") || content.contains("srate")) {
                DBG_TO_FILE("[EEGLAB] Parsing .set as TEXT");
                juce::StringArray lines;
                lines.addLines(content);
                DBG_TO_FILE("[EEGLAB] Total lines: " << lines.size());
                for (auto& line : lines) {
                    juce::String l = line.trim().toLowerCase();
                    if (l.startsWith("nbchan")) { nbchan = l.retainCharacters("0123456789").getIntValue(); DBG_TO_FILE("[EEGLAB] raw line: " << line.trim() << " -> nbchan=" << nbchan); }
                    else if (l.startsWith("pnts")) { pnts = l.retainCharacters("0123456789").getIntValue(); DBG_TO_FILE("[EEGLAB] raw line: " << line.trim() << " -> pnts=" << pnts); }
                    else if (l.startsWith("srate")) { srate = l.retainCharacters("0123456789.").getDoubleValue(); DBG_TO_FILE("[EEGLAB] raw line: " << line.trim() << " -> srate=" << srate); }
                    else if (l.startsWith("unit") && l.contains("=")) {
                        juce::String val = l.fromFirstOccurrenceOf("=", false, false).trim().trimCharactersAtEnd(";").unquoted().trim();
                        if (val.isNotEmpty()) eeglabUnit = val;
                        DBG_TO_FILE("[EEGLAB] raw line: " << line.trim() << " -> unit=" << eeglabUnit);
                    }
                }
                DBG_TO_FILE("[EEGLAB] After text parse: nbchan=" << nbchan << " pnts=" << pnts << " srate=" << srate << " unit=" << eeglabUnit);
            } else {
                juce::MemoryBlock mb;
                setFile.loadFileAsData(mb);
                const uint8_t* data = (const uint8_t*)mb.getData();
                size_t size = mb.getSize();

                const char* mat5Magic = "MATLAB 5.0 MAT-file";
                if (size >= 128 && memcmp(data, mat5Magic, 19) == 0) {
                    DBG_TO_FILE("[EEGLAB] Trying MAT v5 binary parsing");
                    bool swapEndian = (data[126] == 'I' && data[127] == 'M');
                    auto read16 = [&](const uint8_t* q) -> uint16_t {
                        uint16_t v; memcpy(&v, q, 2);
                        if (swapEndian) v = (uint16_t)(((v >> 8) & 0xFF) | ((v & 0xFF) << 8));
                        return v;
                    };
                    auto read32 = [&](const uint8_t* q) -> uint32_t {
                        uint32_t v; memcpy(&v, q, 4);
                        if (swapEndian) v = ((v >> 24) & 0xFF) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | ((v << 24) & 0xFF000000);
                        return v;
                    };
                    auto readDouble = [&](const uint8_t* q) -> double {
                        union { double d; uint64_t u; } u;
                        memcpy(&u.u, q, 8);
                        if (swapEndian) {
                            uint64_t x = u.u;
                            u.u = ((x & 0xFFULL) << 56) | ((x & 0xFF00ULL) << 40) | ((x & 0xFF0000ULL) << 24) | ((x & 0xFF000000ULL) << 8) | ((x >> 8) & 0xFF000000ULL) | ((x >> 24) & 0xFF0000ULL) | ((x >> 40) & 0xFF00ULL) | ((x >> 56) & 0xFFULL);
                        }
                        return u.d;
                    };
                    auto mat5Decompress = [](const uint8_t* src, size_t srcLen) -> std::vector<uint8_t> {
                        if (srcLen == 0) return {};
                        z_stream strm = {};
                        if (inflateInit2(&strm, 15) != Z_OK) return {};
                        strm.next_in = (z_const Bytef*)src;
                        strm.avail_in = (uInt)(srcLen > 0xFFFFFFFFu ? 0xFFFFFFFFu : srcLen);
                        std::vector<uint8_t> out;
                        uint8_t buf[65536];
                        int ret;
                        do {
                            strm.next_out = buf;
                            strm.avail_out = (uInt)sizeof(buf);
                            ret = inflate(&strm, Z_NO_FLUSH);
                            if (ret != Z_OK && ret != Z_STREAM_END && ret != Z_BUF_ERROR) { inflateEnd(&strm); return {}; }
                            out.insert(out.end(), buf, buf + sizeof(buf) - strm.avail_out);
                        } while (ret == Z_OK);
                        inflateEnd(&strm);
                        return ret == Z_STREAM_END ? out : std::vector<uint8_t>{};
                    };
                    bool foundEEG = false;
                    std::function<void(const uint8_t* streamData, size_t streamLen)> parseStream;
                    parseStream = [&](const uint8_t* streamData, size_t streamLen) {
                        const uint8_t* dataCur = streamData;
                        const uint8_t* p = streamData;
                        const uint8_t* end = streamData + streamLen;
                        auto read16Cur = [&](const uint8_t* q) -> uint16_t {
                            uint16_t v; memcpy(&v, q, 2);
                            if (swapEndian) v = (uint16_t)(((v >> 8) & 0xFF) | ((v & 0xFF) << 8));
                            return v;
                        };
                        auto read32Cur = [&](const uint8_t* q) -> uint32_t {
                            uint32_t v; memcpy(&v, q, 4);
                            if (swapEndian) v = ((v >> 24) & 0xFF) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | ((v << 24) & 0xFF000000);
                            return v;
                        };
                        auto readDoubleCur = [&](const uint8_t* q) -> double {
                            union { double d; uint64_t u; } u;
                            memcpy(&u.u, q, 8);
                            if (swapEndian) {
                                uint64_t x = u.u;
                                u.u = ((x & 0xFFULL) << 56) | ((x & 0xFF00ULL) << 40) | ((x & 0xFF0000ULL) << 24) | ((x & 0xFF000000ULL) << 8) | ((x >> 8) & 0xFF000000ULL) | ((x >> 24) & 0xFF0000ULL) | ((x >> 40) & 0xFF00ULL) | ((x >> 56) & 0xFFULL);
                            }
                            return u.d;
                        };
                        auto readTagCur = [&]() -> std::pair<uint32_t, uint32_t> {
                            if (p + 8 > end) return {0, 0};
                            uint16_t lo = read16Cur(p);
                            if (lo != 0) {
                                uint32_t typ = (uint32_t)lo, sz = (uint32_t)read16Cur(p + 2);
                                p += 8;
                                return {typ, sz};
                            }
                            uint32_t typ = read32Cur(p), sz = read32Cur(p + 4);
                            p += 8;
                            return {typ, sz};
                        };
                        auto align8Cur = [&]() { while ((size_t)(p - dataCur) & 7) p++; };
                        auto skipCur = [&](uint32_t n) { p += n; align8Cur(); };
                        while (!foundEEG && p + 8 <= end) {
                            auto [tagType, tagSize] = readTagCur();
                            if (tagType == 0 && tagSize == 0) break;
                            if (tagType == 15) {
                                std::vector<uint8_t> dec = mat5Decompress(p, tagSize);
                                if (!dec.empty()) parseStream(dec.data(), dec.size());
                                if (foundEEG) return;
                                skipCur(tagSize);
                                continue;
                            }
                            if (tagType != 14) { skipCur((tagSize + 7) & ~7u); continue; }
                        const uint8_t* matrixEnd = p + tagSize;
                        if (p + 8 > matrixEnd) { skipCur(tagSize); align8Cur(); continue; }
                        (void)read32Cur(p); (void)read32Cur(p + 4);
                        p += 8;
                        uint8_t mxClass = (uint8_t)(p[4]);
                        uint32_t flagsSz = 8;
                        p += (flagsSz + 7) & ~7u;
                        if (p + 8 > matrixEnd) { p = matrixEnd; align8Cur(); continue; }
                        uint32_t dimSz = read32Cur(p + 4);
                        p += 8;
                        int ndims = (int)(dimSz / 4);
                        if (ndims < 1 || ndims > 8 || p + (size_t)dimSz > matrixEnd) { p = matrixEnd; align8Cur(); continue; }
                        int dims[8];
                        for (int d = 0; d < ndims; d++) dims[d] = (int)read32Cur(p + d * 4);
                        p += (dimSz + 7) & ~7u;
                        if (p + 8 > matrixEnd) { p = matrixEnd; align8Cur(); continue; }
                        uint32_t nameSz = read32Cur(p + 4);
                        p += 8;
                        juce::String arrayName;
                        if (nameSz > 0 && nameSz < 1024 && p + nameSz <= matrixEnd) {
                            arrayName = juce::String::fromUTF8((const char*)p, (int)nameSz).trim();
                            p += (nameSz + 7) & ~7u;
                        } else
                            p += (nameSz + 7) & ~7u;
                        if (mxClass == 2 && arrayName == "EEG") {
                            if (p + 8 > matrixEnd) { p = matrixEnd; align8Cur(); break; }
                            int fieldNameLen = 32;
                            if (read16Cur(p) != 0) {
                                fieldNameLen = (int)read32Cur(p + 4);
                                if (fieldNameLen <= 0 || fieldNameLen > 256) fieldNameLen = 32;
                                p += 8;
                            } else {
                                p += 8;
                                if (p + 4 <= matrixEnd) {
                                    fieldNameLen = (int)read32Cur(p);
                                    if (fieldNameLen <= 0 || fieldNameLen > 256) fieldNameLen = 32;
                                    p += 4;
                                }
                                align8Cur();
                            }
                            if (p + 8 > matrixEnd) { p = matrixEnd; align8Cur(); break; }
                            uint32_t fnamesSz = read32Cur(p + 4);
                            p += 8;
                            int nFields = (int)(fnamesSz / (uint32_t)fieldNameLen);
                            if (nFields <= 0 || nFields > 256) { p = matrixEnd; align8Cur(); break; }
                            std::vector<juce::String> fieldNames;
                            for (int f = 0; f < nFields && p + fieldNameLen <= matrixEnd; f++) {
                                fieldNames.push_back(juce::String::fromUTF8((const char*)p, fieldNameLen).trim());
                                p += fieldNameLen;
                            }
                            p = (const uint8_t*)(((size_t)p + 7) & ~7u);
                            int nbchanIdx = -1, pntsIdx = -1, srateIdx = -1, dataIdx = -1;
                            for (int i = 0; i < (int)fieldNames.size(); i++) {
                                if (fieldNames[i] == "nbchan") nbchanIdx = i;
                                else if (fieldNames[i] == "pnts") pntsIdx = i;
                                else if (fieldNames[i] == "srate") srateIdx = i;
                                else if (fieldNames[i] == "data") dataIdx = i;
                            }
                            for (int f = 0; f < nFields && p + 8 <= matrixEnd; f++) {
                                uint32_t subTyp = read32Cur(p), subSz = read32Cur(p + 4);
                                p += 8;
                                if (subTyp == 14 && subSz > 0 && p + subSz <= matrixEnd) {
                                    const uint8_t* q = p;
                                    q += 16;
                                    uint8_t subClass = (uint8_t)(q[4]);
                                    q += 8;
                                    uint32_t dSz = read32Cur(q + 4);
                                    q += 8;
                                    int d0 = (int)read32Cur(q), d1 = dSz >= 8 ? (int)read32Cur(q + 4) : 1;
                                    q += (dSz + 7) & ~7u;
                                    uint32_t subNameSz = read32Cur(q + 4);
                                    q += 8 + ((subNameSz + 7) & ~7u);
                                    if (q + 8 <= p + subSz) {
                                        q += 8;
                                        const uint8_t* prData = q;
                                        if (f == nbchanIdx && (subClass == 6 || subClass == 7 || subClass == 12)) {
                                            double v = readDoubleCur(prData); nbchan = (int)v; if (nbchan <= 0 && prData + 4 <= p + subSz) nbchan = (int)read32Cur(prData);
                                        } else if (f == pntsIdx && (subClass == 6 || subClass == 7 || subClass == 12)) {
                                            double v = readDoubleCur(prData); pnts = (int)v; if (pnts <= 0 && prData + 4 <= p + subSz) pnts = (int)read32Cur(prData);
                                        } else if (f == srateIdx && (subClass == 6 || subClass == 7)) {
                                            srate = readDoubleCur(prData); if (srate <= 0) srate = 250.0;
                                        } else if (f == dataIdx && (subClass == 6 || subClass == 7)) {
                                            int rows = d0, cols = d1;
                                            if (rows > 0 && cols > 0 && (int64_t)rows * cols < 50000000) {
                                                size_t n = (size_t)rows * cols;
                                                mat5Data.resize(n);
                                                const uint8_t* rp = prData;
                                                for (size_t i = 0; i < n && rp + 8 <= p + subSz; i++) {
                                                    mat5Data[i] = (float)readDoubleCur(rp);
                                                    rp += 8;
                                                }
                                                if (rp <= p + subSz) { mat5HasData = true; nbchan = rows; pnts = cols; }
                                            }
                                        }
                                    }
                                }
                                p += (subSz + 7) & ~7u;
                                while ((size_t)(p - dataCur) & 7) p++;
                            }
                            foundEEG = true;
                            break;
                        }
                        p = matrixEnd;
                        align8Cur();
                    }
                    };
                    parseStream(data + 128, size - 128);
                    DBG_TO_FILE("[EEGLAB] After MAT v5 parse: nbchan=" << nbchan << " pnts=" << pnts << " srate=" << srate << " hasData=" << (mat5HasData ? "yes" : "no") << " dataSize=" << mat5Data.size());
                } else {
                    DBG_TO_FILE("[EEGLAB] .set as BINARY (no nbchan/srate in content), trying heuristic search");
                    auto findDouble = [&](const char* key) -> double {
                    for (size_t i = 0; i < size - 32; ++i) {
                        if (memcmp(data + i, key, strlen(key)) == 0) {
                            // Search for a double (8 bytes) or int (4 bytes) in the next 64 bytes
                            // This is still very heuristic-based
                            for (size_t j = i + strlen(key); j < i + 64 && j < size - 8; ++j) {
                                // In MAT-v5, doubles are usually 8-byte aligned and follow a tag
                                double val = *(double*)(data + j);
                                if (val > 0 && val < 1000000) return val;
                            }
                        }
                    }
                    return 0;
                };

                    if (nbchan == 0) nbchan = (int)findDouble("nbchan");
                    if (pnts == 0) pnts = (int)findDouble("pnts");
                    if (srate == 250.0) {
                        double s = findDouble("srate");
                        if (s > 0) srate = s;
                    }
                    DBG_TO_FILE("[EEGLAB] After binary heuristic: nbchan=" << nbchan << " pnts=" << pnts << " srate=" << srate);
                }
            }

            // 3. Fallback: guess from .fdt size if we have one piece of info
            if (fdtFile.existsAsFile()) {
                int64 totalBytes = fdtFile.getSize();
                int64 totalFloats = totalBytes / 4;
                DBG_TO_FILE("[EEGLAB] .fdt size: " << totalBytes << " bytes, totalFloats=" << totalFloats);
                if (nbchan > 0 && pnts == 0) { pnts = (int)(totalFloats / nbchan); DBG_TO_FILE("[EEGLAB] Fallback: pnts from fdt = " << pnts); }
                else if (pnts > 0 && nbchan == 0) { nbchan = (int)(totalFloats / pnts); DBG_TO_FILE("[EEGLAB] Fallback: nbchan from fdt = " << nbchan); }
                else if (nbchan == 0 && pnts == 0) {
                    if (totalFloats % 32 == 0) { nbchan = 32; pnts = (int)(totalFloats / 32); DBG_TO_FILE("[EEGLAB] Fallback: guess nbchan=32 pnts=" << pnts); }
                }
            }
            DBG_TO_FILE("[EEGLAB] Final: nbchan=" << nbchan << " pnts=" << pnts << " fdtExists=" << (fdtFile.existsAsFile() ? "yes" : "no") << " mat5HasData=" << (mat5HasData ? "yes" : "no"));

            if (nbchan > 0 && pnts > 0 && (fdtFile.existsAsFile() || mat5HasData)) {
                auto newRec = std::make_unique<Recording>();
                newRec->fileName = setFile.getFileName();
                newRec->sampleRate = srate;
                newRec->totalSamples = pnts;
                newRec->totalDuration = (double)pnts / srate;
                
                for (int c = 0; c < nbchan; ++c) {
                    newRec->channels.push_back({"CH" + juce::String(c + 1), {}});
                    newRec->channels[c].samples.resize(pnts);
                }
                
                if (mat5HasData && mat5Data.size() == (size_t)(nbchan * pnts)) {
                    for (int c = 0; c < nbchan; ++c)
                        for (int i = 0; i < pnts; ++i)
                            newRec->channels[c].samples[i] = mat5Data[c + i * nbchan];
                    normalizeRecordingUnits(*newRec, eeglabUnit);
                    newRec->originalChannels = newRec->channels;
                    recordings.push_back(std::move(newRec));
                    processingStrip.updateFileSelector();
                    selectRecording((int)recordings.size() - 1);
                    updateStatus ("EEGLAB LOADED (MAT v5): " + juce::String(nbchan) + " CH");
                    resized();
                } else {
                    juce::FileInputStream fdtStream(fdtFile);
                    if (fdtStream.openedOk()) {
                        for (int c = 0; c < nbchan; ++c) {
                            fdtStream.read(newRec->channels[c].samples.data(), pnts * sizeof(float));
                        }
                        normalizeRecordingUnits(*newRec, eeglabUnit);
                        newRec->originalChannels = newRec->channels; // Sauvegarder l'original
                        recordings.push_back(std::move(newRec));
                        processingStrip.updateFileSelector();
                        selectRecording((int)recordings.size() - 1);
                        updateStatus ("EEGLAB LOADED: " + juce::String(nbchan) + " CH");
                        resized();
                    } else {
                        DBG_TO_FILE("[EEGLAB] ERROR: FDT READ ERROR - could not open " << fdtFile.getFullPathName());
                        updateStatus ("FDT READ ERROR");
                    }
                }
            } else if (!fdtFile.existsAsFile() && !mat5HasData) {
                // First try Python eeglab_loader.py (same pattern as xdf_loader)
                juce::File eeglabPythonScript = juce::File::getSpecialLocation(juce::File::currentApplicationFile)
                                                    .getParentDirectory()
                                                    .getParentDirectory()
                                                    .getParentDirectory()
                                                    .getParentDirectory()
                                                    .getChildFile("eeglab_loader.py");
                if (eeglabPythonScript.existsAsFile())
                {
                    juce::String eeglabCommand = "python3 \"" + eeglabPythonScript.getFullPathName().replace("\\\\", "/") + "\" \"" + setFile.getFullPathName().replace("\\\\", "/") + "\"";
                    DBG_TO_FILE("[EEGLAB] Trying Python eeglab_loader: " << eeglabPythonScript.getFullPathName());
                    juce::ChildProcess eeglabPythonProcess;
                    if (eeglabPythonProcess.start(eeglabCommand))
                    {
                        juce::String eeglabPythonOutput = eeglabPythonProcess.readAllProcessOutput();
                        int eeglabExitCode = eeglabPythonProcess.getExitCode();
                        juce::String eeglabJsonString = "";
                        juce::StringArray eeglabOutputLines;
                        eeglabOutputLines.addLines(eeglabPythonOutput.replace("\r\n", "\n"));
                        for (const auto& line : eeglabOutputLines)
                        {
                            if (!line.startsWith("DEBUG:") && !line.startsWith("ERROR:") && !line.startsWith("PYTHON_ERROR_LOG_PATH:"))
                                eeglabJsonString << line << "\n";
                        }
                        if (eeglabExitCode == 0 && !eeglabJsonString.trim().isEmpty())
                        {
                            juce::var eeglabParsedJson = juce::JSON::parse(eeglabJsonString);
                            juce::String eeglabPythonError = eeglabParsedJson.getProperty("error", "").toString();
                            if (eeglabPythonError.isEmpty())
                            {
                                loadCsvFileFromJson(eeglabParsedJson, setFile.getFileName());
                                updateStatus("EEGLAB LOADED (Python): " + setFile.getFileName());
                                DBG_TO_FILE("[EEGLAB] Loaded via eeglab_loader.py");
                                resized();
                                return;
                            }
                        }
                        // Fallback failed: log full Python process output for debugging
                        DBG_TO_FILE("[EEGLAB] Python eeglab_loader fallback failed. Exit code: " << eeglabExitCode);
                        DBG_TO_FILE("[EEGLAB] Python process full output (stdout/stderr):");
                        DBG_TO_FILE(eeglabPythonOutput);
                    }
                    else
                    {
                        DBG_TO_FILE("[EEGLAB] Python eeglab_loader process failed to start.");
                    }
                    DBG_TO_FILE("[EEGLAB] Python eeglab_loader fallback failed or script error, trying HDF5");
                }

                // No .fdt: try embedded EEGLAB format (single-file v7.3 HDF5)
                bool embeddedLoaded = false;
                try {
                    HighFive::File file(setFile.getFullPathName().toStdString(), HighFive::File::ReadOnly);
                    if (file.exist("EEG")) {
                        auto eeg = file.getGroup("EEG");
                        if (eeg.exist("data")) {
                            DBG_TO_FILE("[EEGLAB] Trying embedded (HDF5) .set - no .fdt");
                            int nCh = nbchan, nPnts = pnts;
                            double sr = srate;
                            if (eeg.exist("nbchan")) {
                                std::vector<double> v; eeg.getDataSet("nbchan").read(v);
                                if (!v.empty()) nCh = (int)v[0];
                            }
                            if (eeg.exist("pnts")) {
                                std::vector<double> v; eeg.getDataSet("pnts").read(v);
                                if (!v.empty()) nPnts = (int)v[0];
                            }
                            if (eeg.exist("srate")) {
                                std::vector<double> v; eeg.getDataSet("srate").read(v);
                                if (!v.empty() && v[0] > 0) sr = v[0];
                            }
                            if (nCh <= 0 || nPnts <= 0) {
                                auto dataSet = eeg.getDataSet("data");
                                auto dims = dataSet.getDimensions();
                                if (dims.size() == 2) {
                                    nCh = (int)dims[0]; nPnts = (int)dims[1];
                                } else if (dims.size() == 3) {
                                    int trials = (int)dims[0];
                                    nPnts = (int)dims[1]; nCh = (int)dims[2];
                                    if (trials > 1) nPnts *= trials;
                                }
                            }
                            DBG_TO_FILE("[EEGLAB] Embedded: nbchan=" << nCh << " pnts=" << nPnts << " srate=" << sr);
                            if (nCh > 0 && nPnts > 0) {
                                auto dataSet = eeg.getDataSet("data");
                                auto dims = dataSet.getDimensions();
                                size_t total = dataSet.getElementCount();
                                std::vector<float> dataFloats;
                                try {
                                    dataSet.read(dataFloats);
                                } catch (...) {
                                    std::vector<double> dataDoubles;
                                    dataSet.read(dataDoubles);
                                    dataFloats.resize(dataDoubles.size());
                                    for (size_t i = 0; i < dataDoubles.size(); ++i) dataFloats[i] = (float)dataDoubles[i];
                                }
                                if (dataFloats.size() == total && total == (size_t)(nCh * nPnts)) {
                                    auto newRec = std::make_unique<Recording>();
                                    newRec->fileName = setFile.getFileName();
                                    newRec->sampleRate = sr;
                                    newRec->totalSamples = nPnts;
                                    newRec->totalDuration = (double)nPnts / sr;
                                    for (int c = 0; c < nCh; ++c) {
                                        newRec->channels.push_back({"CH" + juce::String(c + 1), {}});
                                        newRec->channels[c].samples.resize(nPnts);
                                    }
                                    if (dims.size() == 2) {
                                        for (int c = 0; c < nCh; ++c)
                                            for (int i = 0; i < nPnts; ++i)
                                                newRec->channels[c].samples[i] = dataFloats[c * nPnts + i];
                                    } else {
                                        int trials = (int)dims[0];
                                        int pntsPerTrial = (int)dims[1];
                                        int nChan = (int)dims[2];
                                        for (int c = 0; c < nCh; ++c) {
                                            int outIdx = 0;
                                            for (int t = 0; t < trials; ++t)
                                                for (int p = 0; p < pntsPerTrial; ++p)
                                                    newRec->channels[c].samples[outIdx++] = dataFloats[t * pntsPerTrial * nChan + p * nChan + c];
                                        }
                                    }
                                    normalizeRecordingUnits(*newRec, eeglabUnit);
                                    newRec->originalChannels = newRec->channels;
                                    recordings.push_back(std::move(newRec));
                                    processingStrip.updateFileSelector();
                                    selectRecording((int)recordings.size() - 1);
                                    updateStatus ("EEGLAB LOADED (embedded): " + juce::String(nCh) + " CH");
                                    resized();
                                    embeddedLoaded = true;
                                    DBG_TO_FILE("[EEGLAB] Embedded load OK");
                                }
                            }
                        }
                    }
                } catch (const std::exception& e) {
                    DBG_TO_FILE("[EEGLAB] Embedded HDF5 failed: " << e.what());
                }
                if (!embeddedLoaded) {
                    DBG_TO_FILE("[EEGLAB] PARSE ERROR: no .fdt and embedded load failed or not HDF5: " << setFile.getFullPathName());
                    updateStatus ("EEGLAB PARSE ERROR");
                }
            } else {
                if (nbchan <= 0) DBG_TO_FILE("[EEGLAB] PARSE ERROR: nbchan=" << nbchan << " (must be > 0)");
                if (pnts <= 0) DBG_TO_FILE("[EEGLAB] PARSE ERROR: pnts=" << pnts << " (must be > 0)");
                if (!fdtFile.existsAsFile()) DBG_TO_FILE("[EEGLAB] PARSE ERROR: .fdt file not found: " << fdtFile.getFullPathName());
                updateStatus ("EEGLAB PARSE ERROR");
            }
        }
    });
}

void MainComponent::loadBrainVisionFile() {
    fileChooser = std::make_unique<juce::FileChooser> ("SELECT BRAINVISION .VHDR", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.vhdr");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
        auto vhdrFile = fc.getResult();
        if (vhdrFile.existsAsFile()) {
            updateStatus ("LOADING BRAINVISION...");
            
            juce::File eegFile = vhdrFile.withFileExtension(".eeg");
            if (!eegFile.existsAsFile()) eegFile = vhdrFile.getSiblingFile(vhdrFile.getFileNameWithoutExtension() + ".eeg");
            if (!eegFile.existsAsFile()) eegFile = vhdrFile.getSiblingFile(vhdrFile.getFileNameWithoutExtension() + ".dat");

            juce::File vmrkFile = vhdrFile.withFileExtension(".vmrk");
            if (!vmrkFile.existsAsFile()) vmrkFile = vhdrFile.getSiblingFile(vhdrFile.getFileNameWithoutExtension() + ".vmrk");

            int nbchan = 0;
            double srate = 0;
            juce::String binaryFormat = "INT_16";
            juce::String orientation = "MULTIPLEXED";
            juce::String bvUnit = "uV";
            struct BvChan { juce::String name; double resolution; };
            std::vector<BvChan> bvChannels;
            std::vector<juce::String> channelUnits;

            // 1. Parse .vhdr
            juce::StringArray lines;
            vhdrFile.readLines(lines);
            for (auto& line : lines) {
                juce::String l = line.trim();
                if (l.startsWithIgnoreCase("NumberOfChannels=")) nbchan = l.fromFirstOccurrenceOf("=", false, false).getIntValue();
                else if (l.startsWithIgnoreCase("SamplingInterval=")) {
                    double interval = l.fromFirstOccurrenceOf("=", false, false).getDoubleValue();
                    if (interval > 0) srate = 1000000.0 / interval;
                }
                else if (l.startsWithIgnoreCase("BinaryFormat=")) binaryFormat = l.fromFirstOccurrenceOf("=", false, false).trim().toUpperCase();
                else if (l.startsWithIgnoreCase("DataOrientation=")) orientation = l.fromFirstOccurrenceOf("=", false, false).trim().toUpperCase();
                else if (l.startsWithIgnoreCase("Ch")) {
                    // Channel infos: Ch1=Name,Ref,Res,Unit (4th token is physical unit if present)
                    DBG_TO_FILE("[Channel Infos] raw line: " << l);
                    juce::String info = l.fromFirstOccurrenceOf("=", false, false);
                    juce::StringArray tokens = juce::StringArray::fromTokens(info, ",", "");
                    if (tokens.size() >= 3) {
                        DBG_TO_FILE("[Channel Infos] tokens[0] (name): " << tokens[0].trim());
                        bvChannels.push_back({ tokens[0].trim(), tokens[2].getDoubleValue() });
                        if (tokens.size() >= 4) {
                            juce::String chUnit = tokens[3].trim().unquoted().trim();
                            if (chUnit.isNotEmpty()) channelUnits.push_back(chUnit);
                        }
                    }
                }
            }
            // Use most common unit across channels; fallback to "uV" if none
            if (!channelUnits.empty()) {
                std::map<juce::String, int> unitCounts;
                for (const auto& u : channelUnits) unitCounts[u]++;
                int maxCount = 0;
                for (const auto& p : unitCounts) {
                    if (p.second > maxCount) { maxCount = p.second; bvUnit = p.first; }
                }
            }

            if (nbchan > 0 && srate > 0 && eegFile.existsAsFile()) {
                auto newRec = std::make_unique<Recording>();
                newRec->fileName = vhdrFile.getFileName();
                newRec->sampleRate = srate;
                
                int64 totalBytes = eegFile.getSize();
                int bytesPerSample = (binaryFormat == "INT_16") ? 2 : 4;
                int totalSamples = (int)(totalBytes / (nbchan * bytesPerSample));
                newRec->totalSamples = totalSamples;
                newRec->totalDuration = (double)totalSamples / srate;

                for (int c = 0; c < nbchan; ++c) {
                    juce::String name = (c < (int)bvChannels.size()) ? bvChannels[c].name : "CH" + juce::String(c+1);
                    newRec->channels.push_back({ name, {} });
                    newRec->channels[c].samples.resize(totalSamples);
                }

                // 2. Load .eeg data
                juce::FileInputStream eegStream(eegFile);
                if (eegStream.openedOk()) {
                    if (orientation == "MULTIPLEXED") {
                        if (binaryFormat == "INT_16") {
                            std::vector<int16_t> buffer(nbchan);
                            for (int s = 0; s < totalSamples; ++s) {
                                eegStream.read(buffer.data(), nbchan * 2);
                                for (int c = 0; c < nbchan; ++c) {
                                    double res = (c < (int)bvChannels.size()) ? bvChannels[c].resolution : 1.0;
                                    newRec->channels[c].samples[s] = (float)(buffer[c] * res);
                                }
                            }
                        } else if (binaryFormat == "IEEE_FLOAT_32") {
                            std::vector<float> buffer(nbchan);
                            for (int s = 0; s < totalSamples; ++s) {
                                eegStream.read(buffer.data(), nbchan * 4);
                                for (int c = 0; c < nbchan; ++c) {
                                    double res = (c < (int)bvChannels.size()) ? bvChannels[c].resolution : 1.0;
                                    newRec->channels[c].samples[s] = (float)(buffer[c] * res);
                                }
                            }
                        } else if (binaryFormat == "INT_32") {
                            std::vector<int32_t> buffer(nbchan);
                            for (int s = 0; s < totalSamples; ++s) {
                                eegStream.read(buffer.data(), nbchan * 4);
                                for (int c = 0; c < nbchan; ++c) {
                                    double res = (c < (int)bvChannels.size()) ? bvChannels[c].resolution : 1.0;
                                    newRec->channels[c].samples[s] = (float)(buffer[c] * res);
                                }
                            }
                        }
                    } else {
                        // VECTORIZED: all ch1, then all ch2...
                        for (int c = 0; c < nbchan; ++c) {
                            double res = (c < (int)bvChannels.size()) ? bvChannels[c].resolution : 1.0;
                            if (binaryFormat == "INT_16") {
                                std::vector<int16_t> buffer(totalSamples);
                                eegStream.read(buffer.data(), totalSamples * 2);
                                for (int s = 0; s < totalSamples; ++s) newRec->channels[c].samples[s] = (float)(buffer[s] * res);
                            } else if (binaryFormat == "IEEE_FLOAT_32") {
                                eegStream.read(newRec->channels[c].samples.data(), totalSamples * 4);
                                if (res != 1.0) for (int s = 0; s < totalSamples; ++s) newRec->channels[c].samples[s] *= (float)res;
                            } else if (binaryFormat == "INT_32") {
                                std::vector<int32_t> buffer(totalSamples);
                                eegStream.read(buffer.data(), totalSamples * 4);
                                for (int s = 0; s < totalSamples; ++s) newRec->channels[c].samples[s] = (float)(buffer[s] * res);
                            }
                        }
                    }

                    // 3. Load .vmrk markers
                    if (vmrkFile.existsAsFile()) {
                        juce::StringArray mLines;
                        vmrkFile.readLines(mLines);
                        for (auto& ml : mLines) {
                            juce::String m = ml.trim();
                            if (m.startsWithIgnoreCase("Mk")) {
                                // Mk1=Type,Description,Position,Size,Channel
                                juce::String info = m.fromFirstOccurrenceOf("=", false, false);
                                juce::StringArray tokens = juce::StringArray::fromTokens(info, ",", "");
                                if (tokens.size() >= 3) {
                                    int pos = tokens[2].getIntValue();
                                    juce::String desc = tokens[1].trim();
                                    newRec->markers.push_back({ (double)pos / srate, desc });
                                }
                            }
                        }
                    }
                    normalizeRecordingUnits(*newRec, bvUnit);
                    newRec->originalChannels = newRec->channels; // Sauvegarder l'original
                    recordings.push_back(std::move(newRec));
                    processingStrip.updateFileSelector();
                    selectRecording((int)recordings.size() - 1);
                    updateStatus ("BRAINVISION LOADED: " + juce::String(nbchan) + " CH");
                    resized();
                } else {
                    updateStatus ("EEG READ ERROR");
                }
            } else {
                updateStatus ("BRAINVISION PARSE ERROR");
            }
        }
    });
}

void MainComponent::loadEdfBdfFile() {
    fileChooser = std::make_unique<juce::FileChooser> ("SELECT EDF/BDF FILE", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.edf;*.bdf");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file.existsAsFile()) {
            bool isBdf = file.getFileExtension().equalsIgnoreCase(".bdf");
            updateStatus (isBdf ? "LOADING BDF..." : "LOADING EDF...");
            
            juce::FileInputStream stream(file);
            if (!stream.openedOk()) return;

            auto readFixedString = [&](int len) {
                std::vector<char> buf(len + 1, 0);
                stream.read(buf.data(), len);
                return juce::String(buf.data()).trim();
            };

            // 1. Read Fixed Header (256 bytes)
            juce::String version = readFixedString(8);
            juce::String patientId = readFixedString(80);
            juce::String recordId = readFixedString(80);
            juce::String startDate = readFixedString(8);
            juce::String startTime = readFixedString(8);
            int headerBytes = readFixedString(8).getIntValue();
            readFixedString(44); // reserved
            int numRecords = readFixedString(8).getIntValue();
            double recordDuration = readFixedString(8).getDoubleValue();
            int ns = readFixedString(4).getIntValue();

            if (ns <= 0 || ns > 1024) { updateStatus("INVALID NS"); return; }

            // 2. Read Signal Headers (ns * 256 bytes)
            struct SignalHeader {
                juce::String label;
                juce::String transducer;
                juce::String physDim;
                double physMin, physMax;
                double digMin, digMax;
                double gain, offset; 
                juce::String prefilter;
                int nsSamples;
            };
            std::vector<SignalHeader> sigs(ns);

            for (int i = 0; i < ns; ++i) sigs[i].label = readFixedString(16);
            for (int i = 0; i < ns; ++i) sigs[i].transducer = readFixedString(80);
            for (int i = 0; i < ns; ++i) sigs[i].physDim = readFixedString(8);
            for (int i = 0; i < ns; ++i) sigs[i].physMin = readFixedString(8).getDoubleValue();
            for (int i = 0; i < ns; ++i) sigs[i].physMax = readFixedString(8).getDoubleValue();
            for (int i = 0; i < ns; ++i) sigs[i].digMin = readFixedString(8).getDoubleValue();
            for (int i = 0; i < ns; ++i) sigs[i].digMax = readFixedString(8).getDoubleValue();
            for (int i = 0; i < ns; ++i) sigs[i].prefilter = readFixedString(80);
            for (int i = 0; i < ns; ++i) sigs[i].nsSamples = readFixedString(8).getIntValue();
            for (int i = 0; i < ns; ++i) readFixedString(32); // reserved

            auto newRec = std::make_unique<Recording>();
            newRec->fileName = file.getFileName();
            
            // Calculate gain/offset and setup channels
            for (int i = 0; i < ns; ++i) {
                if (sigs[i].digMax - sigs[i].digMin == 0) sigs[i].gain = 1.0;
                else sigs[i].gain = (sigs[i].physMax - sigs[i].physMin) / (sigs[i].digMax - sigs[i].digMin);
                sigs[i].offset = sigs[i].physMin - sigs[i].gain * sigs[i].digMin;
                
                newRec->channels.push_back({ sigs[i].label, {} });
                newRec->channels[i].samples.resize(numRecords * sigs[i].nsSamples);
            }

            // Frequency and duration (assuming common srate if possible, but EDF can vary per channel)
            // For visualization, we'll take the first channel's rate as reference
            if (ns > 0 && recordDuration > 0) {
                newRec->sampleRate = (double)sigs[0].nsSamples / recordDuration;
                newRec->totalSamples = numRecords * sigs[0].nsSamples;
                newRec->totalDuration = (double)numRecords * recordDuration;
            }

            // 3. Read Data Records
            stream.setPosition(headerBytes);
            
            for (int r = 0; r < numRecords; ++r) {
                for (int i = 0; i < ns; ++i) {
                    int n = sigs[i].nsSamples;
                    if (isBdf) {
                        std::vector<uint8_t> buf(n * 3);
                        stream.read(buf.data(), n * 3);
                        for (int s = 0; s < n; ++s) {
                            int32_t val = (buf[s*3] << 8) | (buf[s*3+1] << 16) | (buf[s*3+2] << 24);
                            val >>= 8; // Sign extend 24-bit to 32-bit
                            newRec->channels[i].samples[r * n + s] = (float)(val * sigs[i].gain + sigs[i].offset);
                        }
                    } else {
                        std::vector<int16_t> buf(n);
                        stream.read(buf.data(), n * 2);
                        for (int s = 0; s < n; ++s) {
                            newRec->channels[i].samples[r * n + s] = (float)(buf[s] * sigs[i].gain + sigs[i].offset);
                        }
                    }
                }
            }

            // Normalize to µV using per-channel physDim (V -> ×1e6, mV -> ×1000, uV/µV -> no change)
            std::vector<juce::String> physDims;
            physDims.reserve(ns);
            for (int i = 0; i < ns; ++i) physDims.push_back(sigs[i].physDim);
            normalizeRecordingUnitsPerChannel(*newRec, physDims);

            newRec->originalChannels = newRec->channels; // Sauvegarder l'original
            recordings.push_back(std::move(newRec));
            processingStrip.updateFileSelector();
            selectRecording((int)recordings.size() - 1);
            updateStatus (juce::String(isBdf ? "BDF" : "EDF") + " LOADED: " + juce::String(ns) + " CH");
            resized();

        } else {
            updateStatus ("EDF/BDF FILE NOT FOUND");
        }
    });
}

void MainComponent::loadHdf5File()
{
    fileChooser = std::make_unique<juce::FileChooser>("SELECT HDF5 DATASET",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.h5;*.hdf5");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (!file.existsAsFile()) return;

        updateStatus("LOADING HDF5...");
        auto newRec = std::make_unique<Recording>();
        newRec->fileName = file.getFileName();

        if (HDF5Serializer::importRecording(*newRec, file.getFullPathName().toStdString()))
        {
            newRec->calculateHealthScores();
            recordings.push_back(std::move(newRec));
            processingStrip.updateFileSelector();
            selectRecording((int)recordings.size() - 1);
            updateStatus("HDF5 LOADED: " + file.getFileName());
            resized();
        }
        else
        {
            updateStatus("HDF5 LOAD FAILED");
        }
    });
}

void MainComponent::loadXdfFile()
{
    fileChooser = std::make_unique<juce::FileChooser> ("SELECT XDF DATASET", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.xdf");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file.existsAsFile()) {
            updateStatus ("LOADING XDF...");

            juce::uint32 startOverallTime = juce::Time::getMillisecondCounter();

            juce::File pythonScript = juce::File::getSpecialLocation(juce::File::currentApplicationFile)
                                      .getParentDirectory() // ...\\Debug
                                      .getParentDirectory() // ...\\SignalStudio_artefacts
                                      .getParentDirectory() // ...\\build
                                      .getParentDirectory() // ...\\Signal Studio (project root)
                                      .getChildFile("xdf_loader.py");
            DBG_TO_FILE("DEBUG (C++): Current working directory: " << juce::File::getCurrentWorkingDirectory().getFullPathName());
            DBG_TO_FILE("DEBUG (C++): Expected xdf_loader.py path: " << pythonScript.getFullPathName());
            if (!pythonScript.existsAsFile())
            {
                updateStatus("Error: xdf_loader.py not found!");
                DBG_TO_FILE("ERROR (C++): xdf_loader.py not found at expected path.");
                return;
            }

            // Build Python3 command without manual shell quoting to avoid path/quote issues
            const juce::String pythonExe { "/Library/Developer/CommandLineTools/usr/bin/python3" };
            juce::StringArray pyArgs;
            pyArgs.add(pythonExe);
            pyArgs.add(pythonScript.getFullPathName());
            pyArgs.add(file.getFullPathName());
            DBG_TO_FILE("DEBUG (C++): Python args: " << pyArgs.joinIntoString(" | "));

                juce::uint32 startPythonProcessTime = juce::Time::getMillisecondCounter();
            juce::ChildProcess pythonProcess;
            if (pythonProcess.start(pyArgs))
            {
                juce::uint32 endPythonProcessTime = juce::Time::getMillisecondCounter();
                    auto pythonProcessStartDurationMs = static_cast<int> (endPythonProcessTime - startPythonProcessTime);
                    DBG_TO_FILE(juce::String("DEBUG (C++): Python process start took ")
                                + juce::String(pythonProcessStartDurationMs)
                                + " ms.");

                    juce::uint32 startReadOutputTime = juce::Time::getMillisecondCounter();
                juce::String pythonOutput = pythonProcess.readAllProcessOutput();
                juce::uint32 endReadOutputTime = juce::Time::getMillisecondCounter();
                    auto readOutputDurationMs = static_cast<int> (endReadOutputTime - startReadOutputTime);
                    DBG_TO_FILE(juce::String("DEBUG (C++): Reading Python output took ")
                                + juce::String(readOutputDurationMs)
                                + " ms.");

                int exitCode = pythonProcess.getExitCode();
                DBG_TO_FILE("DEBUG (C++): Python script exited with code: " << exitCode);
                // DBG_TO_FILE("DEBUG (C++): Python script raw output:\n" << pythonOutput); // REMOVED: This causes crashes with large output.

                // Extract Python error log path first, if available
                juce::String pythonErrorLogPath = "";
                int logPathPos = pythonOutput.indexOf("PYTHON_ERROR_LOG_PATH:");
                if (logPathPos != -1)
                {
                    int endOfLinePos = pythonOutput.indexOf(logPathPos, "\n");
                    if (endOfLinePos == -1) endOfLinePos = pythonOutput.length();
                    pythonErrorLogPath = pythonOutput.substring(logPathPos + juce::String("PYTHON_ERROR_LOG_PATH: ").length(), endOfLinePos).trim();
                    DBG_TO_FILE("PYTHON ERROR LOG PATH: " << pythonErrorLogPath);
                }

                // Separate debug messages from the actual JSON payload
                juce::StringArray pythonOutputLines;
                pythonOutputLines.addLines(pythonOutput.replace("\r\n", "\n"));
                juce::String jsonString = "";

                for (const auto& line : pythonOutputLines)
                {
                    if (line.startsWith("DEBUG:"))
                    {
                        DBG_TO_FILE("PYTHON DEBUG: " << line);
                    }
                    else if (line.startsWith("ERROR:"))
                    {
                        DBG_TO_FILE("PYTHON ERROR: " << line);
                    }
                    else if (!line.startsWith("PYTHON_ERROR_LOG_PATH:")) // Avoid adding the log path line to JSON
                    {
                        jsonString << line << "\n"; // Accumulate non-debug/error lines as JSON
                    }
                }

                if (exitCode == 0 && !jsonString.trim().isEmpty())
                {
                    // Check for error field from Python script's JSON output (if any)
                    juce::var preParseCheck = juce::JSON::parse(jsonString); // Quick parse to check for Python-side error field
                    juce::String pythonErrorJson = preParseCheck.getProperty("error", "").toString();
                    if (!pythonErrorJson.isEmpty())
                    {
                        updateStatus ("Python script reported error: " + pythonErrorJson);
                        DBG_TO_FILE("ERROR (C++): Python script returned JSON error: " << pythonErrorJson);
                        return;
                    }

                    juce::uint32 startJsonParseTime = juce::Time::getMillisecondCounter();
                    juce::var parsedJson = juce::JSON::parse(jsonString);
                    juce::uint32 endJsonParseTime = juce::Time::getMillisecondCounter();
                    auto jsonParseDurationMs = static_cast<int> (endJsonParseTime - startJsonParseTime);
                    DBG_TO_FILE(juce::String("DEBUG (C++): JSON parsing took ")
                                + juce::String(jsonParseDurationMs)
                                + " ms.");

                    if (parsedJson.isObject())
                    {
                        auto* eegDataVar = parsedJson.getProperty("eeg_data", juce::var()).getArray();
                        juce::Array<juce::var>* channelNamesVar = parsedJson.getProperty("channel_names", juce::var()).getArray();
                        
                        // Debug: vérifier les noms de canaux
                        if (channelNamesVar != nullptr)
                        {
                            DBG_TO_FILE("DEBUG (C++): channelNamesVar size: " << channelNamesVar->size());
                            for (int i = 0; i < juce::jmin(5, channelNamesVar->size()); ++i)
                            {
                                DBG_TO_FILE("DEBUG (C++): channelNamesVar[" << i << "] = " << channelNamesVar->getUnchecked(i).toString());
                            }
                        }
                        else
                        {
                            DBG_TO_FILE("ERROR (C++): channelNamesVar is null!");
                        }
                        
                        juce::var samplingRateVar = parsedJson.getProperty("sampling_rate", juce::var(0.0));
                        double samplingRate = convertVarToDoubleSafe(samplingRateVar, "Warning: 'sampling_rate' is not a valid number or missing.");
                        if (samplingRate <= 0)
                        {
                            updateStatus("Failed to load XDF: Invalid sampling rate.");
                            DBG_TO_FILE("ERROR (C++): Invalid sampling rate received from Python script: " << samplingRate);
                            return;
                        }

                        juce::Array<juce::var>* timestampsVar = parsedJson.getProperty("timestamps", juce::var()).getArray();
                        juce::var originalTotalDurationVar = parsedJson.getProperty("original_total_duration", juce::var(0.0));
                        double originalTotalDuration = convertVarToDoubleSafe(originalTotalDurationVar, "Warning: 'original_total_duration' is not a valid number or missing.");

                        // Extract FOOOF results if available
                        juce::var fooofResultsVar = parsedJson.getProperty("fooof_quality_analysis", juce::var());
                        bool hasFOOOFResults = false;
                        DBG_TO_FILE("DEBUG (C++): Checking for FOOOF results, fooofResultsVar.isObject(): " << (fooofResultsVar.isObject() ? "true" : "false"));
                        if (fooofResultsVar.isObject())
                        {
                            auto* fooofObj = fooofResultsVar.getDynamicObject();
                            DBG_TO_FILE("DEBUG (C++): fooofObj: " << (fooofObj != nullptr ? "NOT NULL" : "NULL"));
                            if (fooofObj != nullptr)
                            {
                                juce::Array<juce::var>* exponentsArray = fooofObj->getProperty("exponents").getArray();
                                juce::Array<juce::var>* qualityFlagsArray = fooofObj->getProperty("quality_flags").getArray();
                                DBG_TO_FILE("DEBUG (C++): exponentsArray: " << (exponentsArray != nullptr ? "NOT NULL" : "NULL") << ", qualityFlagsArray: " << (qualityFlagsArray != nullptr ? "NOT NULL" : "NULL"));
                                if (exponentsArray != nullptr && qualityFlagsArray != nullptr)
                                {
                                    DBG_TO_FILE("DEBUG (C++): exponentsArray->size(): " << exponentsArray->size() << ", qualityFlagsArray->size(): " << qualityFlagsArray->size());
                                }
                                if (exponentsArray != nullptr && qualityFlagsArray != nullptr && 
                                    exponentsArray->size() == qualityFlagsArray->size() && exponentsArray->size() > 0)
                                {
                                    hasFOOOFResults = true;
                                    DBG_TO_FILE("DEBUG (C++): FOOOF results found in JSON: " << exponentsArray->size() << " channels");
                                }
                                else
                                {
                                    DBG_TO_FILE("DEBUG (C++): FOOOF results validation failed");
                                }
                            }
                        }
                        else if (fooofResultsVar.isUndefined() || fooofResultsVar.isVoid())
                        {
                            DBG_TO_FILE("DEBUG (C++): FOOOF results not found in JSON (undefined/void)");
                        }
                        else
                        {
                            DBG_TO_FILE("DEBUG (C++): FOOOF results var type: " << (fooofResultsVar.isArray() ? "array" : fooofResultsVar.isString() ? "string" : "other"));
                        }

                        if (eegDataVar != nullptr && channelNamesVar != nullptr && samplingRate > 0 && timestampsVar != nullptr)
                        {
                            juce::uint32 startPopulateRecordingTime = juce::Time::getMillisecondCounter();
                            auto newRec = std::make_unique<Recording>();
                            newRec->fileName = file.getFileName();
                            newRec->sampleRate = samplingRate;
                            
                            // eeg_data is channels x samples
                            int numChannels = eegDataVar->size();
                            if (numChannels > 0)
                            {
                                int numSamples = (*eegDataVar)[0].getArray()->size();
                                newRec->totalSamples = numSamples;
                                
                                newRec->totalDuration = 0.0;
                                if (timestampsVar->size() > 0) {
                                    juce::var firstTimestampVar = timestampsVar->getFirst();
                                    juce::var lastTimestampVar = timestampsVar->getLast();
                                    if (firstTimestampVar.isDouble() && lastTimestampVar.isDouble()) {
                                        newRec->totalDuration = convertVarToDoubleSafe(lastTimestampVar, "Warning: 'timestamps' contain non-numeric value, approximating duration.") -
                                                                convertVarToDoubleSafe(firstTimestampVar, "Warning: 'timestamps' contain non-numeric value, approximating duration.");
                                    } else {
                                        newRec->totalDuration = (double)numSamples / samplingRate;
                                        updateStatus ("Warning: 'timestamps' contain non-numeric value, approximating duration.");
                                    }
                                } else {
                                    newRec->totalDuration = (double)numSamples / samplingRate;
                                    updateStatus ("Warning: 'timestamps' are empty, approximating duration.");
                                }
                                DBG_TO_FILE("DEBUG (C++): numSamples: " << numSamples << ", samplingRate: " << samplingRate << ", calculated totalDuration: " << newRec->totalDuration);

                                for (int k = 0; k < numChannels; ++k)
                                {
                                    Recording::Channel newChannel;
                                    
                                    // Récupérer le nom du canal de manière sécurisée
                                    if (channelNamesVar != nullptr && k < channelNamesVar->size())
                                    {
                                        juce::var channelNameVar = channelNamesVar->getUnchecked(k);
                                        newChannel.name = channelNameVar.toString();
                                        DBG_TO_FILE("DEBUG (C++): Channel " << k << " name: " << newChannel.name);
                                    }
                                    else
                                    {
                                        // Fallback: générer un nom par défaut
                                        newChannel.name = "EEG " + juce::String(k + 1);
                                        DBG_TO_FILE("WARNING (C++): Channel " << k << " has no name, using default: " << newChannel.name);
                                    }
                                    
                                    juce::Array<juce::var>* channelSamplesVar = (*eegDataVar)[k].getArray();
                                    newChannel.samples.reserve(numSamples); // Pre-allocate memory
                                    for (int s = 0; s < numSamples; ++s)
                                    {
                                        juce::var sampleVar = channelSamplesVar->getUnchecked(s);
                                        if (sampleVar.isDouble()) {
                                            newChannel.samples.push_back((float)convertVarToDoubleSafe(sampleVar, "Warning: Non-numeric sample found in EEG data, defaulting to 0.0."));
                                        } else {
                                            newChannel.samples.push_back(0.0f); // Default to 0.0 if not a number
                                            updateStatus ("Warning: Non-numeric sample found in EEG data, defaulting to 0.0.");
                                        }
                                    }
                                    newRec->channels.push_back(newChannel);
                                }

                                // Read optional channel_positions and store in each channel
                                juce::var channelPositionsVar = parsedJson.getProperty("channel_positions", juce::var());
                                juce::DynamicObject* channelPositionsObj = channelPositionsVar.isObject() ? channelPositionsVar.getDynamicObject() : nullptr;
                                for (auto& ch : newRec->channels)
                                {
                                    ch.originalName = ch.name;

                                    if (channelPositionsObj == nullptr)
                                        continue;

                                    juce::var xyVar = channelPositionsObj->getProperty(ch.name);
                                    juce::Array<juce::var>* xyArr = xyVar.getArray();
                                    if (xyArr == nullptr || xyArr->size() < 2)
                                        continue;

                                    double x = convertVarToDoubleSafe(xyArr->getUnchecked(0), "");
                                    double y = convertVarToDoubleSafe(xyArr->getUnchecked(1), "");
                                    ch.positionX = (float)x;
                                    ch.positionY = (float)y;
                                    ch.hasPosition = true;
                                }

                                juce::String unit = parsedJson.getProperty("unit", juce::var("uV")).toString();
                                normalizeRecordingUnits(*newRec, unit);
                                // Populate original channels for processing
                                newRec->originalChannels = newRec->channels;

                                // Calculate health scores (replicate CSV logic)
                                float totalHealthScore = 0.0f;
                                newRec->electrodeHealthScores.reserve(newRec->channels.size()); // Pre-allocate memory
                                for (const auto& channel : newRec->channels)
                                {
                                    float score = calculateHealthScore(channel.samples);
                                    newRec->electrodeHealthScores.push_back(score);
                                    totalHealthScore += score;
                                }
                                newRec->globalHealthScore = totalHealthScore / (float)newRec->channels.size();

                                // Store FOOOF results if available
                                if (hasFOOOFResults)
                                {
                                    auto* fooofObj = fooofResultsVar.getDynamicObject();
                                    if (fooofObj != nullptr)
                                    {
                                        juce::Array<juce::var>* exponentsArray = fooofObj->getProperty("exponents").getArray();
                                        juce::Array<juce::var>* qualityFlagsArray = fooofObj->getProperty("quality_flags").getArray();
                                        juce::Array<juce::var>* rSquaredArray = fooofObj->getProperty("r_squared").getArray();
                                        juce::Array<juce::var>* fitErrorsArray = fooofObj->getProperty("fit_errors").getArray();
                                        
                                        DBG_TO_FILE("DEBUG (C++): FOOOF arrays - exponents: " << (exponentsArray != nullptr ? exponentsArray->size() : 0) 
                                                   << ", r_squared: " << (rSquaredArray != nullptr ? rSquaredArray->size() : 0));
                                        
                                        if (exponentsArray != nullptr && qualityFlagsArray != nullptr)
                                        {
                                            newRec->fooofResults.exponents.clear();
                                            newRec->fooofResults.qualityFlags.clear();
                                            newRec->fooofResults.rSquared.clear();
                                            newRec->fooofResults.fitErrors.clear();
                                            newRec->fooofResults.exponents.reserve(exponentsArray->size());
                                            newRec->fooofResults.qualityFlags.reserve(qualityFlagsArray->size());
                                            
                                            for (int i = 0; i < exponentsArray->size(); ++i)
                                            {
                                                float exponent = static_cast<float>(convertVarToDoubleSafe(exponentsArray->getUnchecked(i), "Warning: Invalid FOOOF exponent."));
                                                bool isGood = qualityFlagsArray->getUnchecked(i);
                                                newRec->fooofResults.exponents.push_back(exponent);
                                                newRec->fooofResults.qualityFlags.push_back(isGood);
                                                
                                                // Read R² if available
                                                if (rSquaredArray != nullptr && i < rSquaredArray->size())
                                                {
                                                    juce::var rSquaredVar = rSquaredArray->getUnchecked(i);
                                                    if (!rSquaredVar.isVoid() && (rSquaredVar.isDouble() || rSquaredVar.isInt()))
                                                    {
                                                        newRec->fooofResults.rSquared.push_back(static_cast<float>(convertVarToDoubleSafe(rSquaredVar, "Warning: Invalid R² value.")));
                                                    }
                                                    else
                                                    {
                                                        newRec->fooofResults.rSquared.push_back(-1.0f); // Invalid marker
                                                    }
                                                }
                                                else
                                                {
                                                    newRec->fooofResults.rSquared.push_back(-1.0f); // Not available
                                                }
                                                
                                                // Read fit error if available
                                                if (fitErrorsArray != nullptr && i < fitErrorsArray->size())
                                                {
                                                    juce::var fitErrorVar = fitErrorsArray->getUnchecked(i);
                                                    if (!fitErrorVar.isVoid() && (fitErrorVar.isDouble() || fitErrorVar.isInt()))
                                                    {
                                                        newRec->fooofResults.fitErrors.push_back(static_cast<float>(convertVarToDoubleSafe(fitErrorVar, "Warning: Invalid fit error value.")));
                                                    }
                                                    else
                                                    {
                                                        newRec->fooofResults.fitErrors.push_back(-1.0f); // Invalid marker
                                                    }
                                                }
                                                else
                                                {
                                                    newRec->fooofResults.fitErrors.push_back(-1.0f); // Not available
                                                }
                                            }
                                            
                                            newRec->fooofResults.available = true;
                                            DBG_TO_FILE("DEBUG (C++): Stored FOOOF results: " << newRec->fooofResults.exponents.size() << " channels, R² available: " << (newRec->fooofResults.rSquared.size() > 0 ? "yes" : "no"));
                                        }
                                    }
                                }

                                recordings.push_back(std::move(newRec));
                                processingStrip.updateFileSelector();
                                selectRecording((int)recordings.size() - 1);
                                updateStatus ("XDF Loaded: " + file.getFileName());
                            }
                            else
                            {
                                updateStatus ("Failed to load XDF: No channels found.");
                                DBG_TO_FILE("ERROR (C++): Failed to load XDF: No channels found in JSON.");
                            }
                            juce::uint32 endPopulateRecordingTime = juce::Time::getMillisecondCounter();
                            auto populateRecordingDurationMs = static_cast<int> (endPopulateRecordingTime - startPopulateRecordingTime);
                            DBG_TO_FILE(juce::String("DEBUG (C++): Populating Recording object took ")
                                        + juce::String(populateRecordingDurationMs)
                                        + " ms.");
                        }
                        else
                        {
                            updateStatus ("Failed to parse XDF data: Missing or malformed JSON fields.");
                            DBG_TO_FILE("ERROR (C++): Failed to parse XDF data: Missing or malformed JSON fields from Python output.");
                        }
                    }
                    else
                    {
                        updateStatus ("Failed to parse XDF data: Invalid JSON output from Python script. Output: " + jsonString.substring(0, juce::jmin(jsonString.length(), 500)) + "..."); // Log truncated output
                        DBG_TO_FILE("ERROR (C++): Failed to parse XDF data: Invalid JSON output from Python script. Raw JSON string:\n" << jsonString);
                    }
                }
                else
                {
                    updateStatus ("Python script failed or returned empty JSON. Check log.");
                    DBG_TO_FILE("ERROR (C++): Python script failed or returned empty JSON. Exit code: " << exitCode << ". All non-debug/error output:\n" << jsonString);
                }
            }
            else
            {
                updateStatus ("Failed to start Python script.");
                DBG_TO_FILE("ERROR (C++): Failed to start Python script. Args: " << pyArgs.joinIntoString(" "));
            }
            juce::uint32 endOverallTime = juce::Time::getMillisecondCounter();
            auto overallDurationMs = static_cast<int> (endOverallTime - startOverallTime);
            DBG_TO_FILE(juce::String("DEBUG (C++): Overall loadXdfFile execution took ")
                        + juce::String(overallDurationMs)
                        + " ms.");
        }
    });
}

void MainComponent::loadCsvFileFromJson(const juce::var& parsedJson, const juce::String& fileName)
{
    auto* eegDataVar = parsedJson.getProperty("eeg_data", juce::var()).getArray();
    juce::Array<juce::var>* channelNamesVar = parsedJson.getProperty("channel_names", juce::var()).getArray();
    juce::var samplingRateVar = parsedJson.getProperty("sampling_rate", juce::var(0.0));
    double samplingRate = convertVarToDoubleSafe(samplingRateVar, "Warning: 'sampling_rate' is not a valid number or missing.");
    if (samplingRate <= 0) { updateStatus("Failed to load CSV: Invalid sampling rate."); return; }
    juce::Array<juce::var>* timestampsVar = parsedJson.getProperty("timestamps", juce::var()).getArray();
    juce::var originalTotalDurationVar = parsedJson.getProperty("original_total_duration", juce::var(0.0));
    double originalTotalDuration = convertVarToDoubleSafe(originalTotalDurationVar, "Warning: 'original_total_duration' is not a valid number or missing.");
    juce::var fooofResultsVar = parsedJson.getProperty("fooof_quality_analysis", juce::var());
    bool hasFOOOFResults = false;
    if (fooofResultsVar.isObject()) {
        auto* fooofObj = fooofResultsVar.getDynamicObject();
        if (fooofObj != nullptr) {
            juce::Array<juce::var>* exponentsArray = fooofObj->getProperty("exponents").getArray();
            juce::Array<juce::var>* qualityFlagsArray = fooofObj->getProperty("quality_flags").getArray();
            if (exponentsArray != nullptr && qualityFlagsArray != nullptr && exponentsArray->size() == qualityFlagsArray->size() && exponentsArray->size() > 0) {
                hasFOOOFResults = true;
            }
        }
    }
    if (eegDataVar != nullptr && channelNamesVar != nullptr && samplingRate > 0 && timestampsVar != nullptr) {
        auto newRec = std::make_unique<Recording>();
        newRec->fileName = fileName;
        newRec->sampleRate = samplingRate;
        int numChannels = eegDataVar->size();
        if (numChannels > 0) {
            // Get number of samples from first channel, with safety check
            juce::var firstChannelVar = eegDataVar->getUnchecked(0);
            juce::Array<juce::var>* firstChannelArray = firstChannelVar.getArray();
            if (firstChannelArray == nullptr) {
                updateStatus("Failed to load CSV: Invalid data structure (first channel is not an array).");
                return;
            }
            int numSamples = firstChannelArray->size();
            if (numSamples == 0) {
                updateStatus("Failed to load CSV: No samples found.");
                return;
            }
            newRec->totalSamples = numSamples;
            newRec->totalDuration = originalTotalDuration > 0 ? originalTotalDuration : (double)numSamples / samplingRate;
            for (int k = 0; k < numChannels; ++k) {
                Recording::Channel newChannel;
                if (channelNamesVar != nullptr && k < channelNamesVar->size()) {
                    newChannel.name = channelNamesVar->getUnchecked(k).toString();
                } else {
                    newChannel.name = "EEG " + juce::String(k + 1);
                }
                juce::var channelVar = eegDataVar->getUnchecked(k);
                juce::Array<juce::var>* channelSamplesVar = channelVar.getArray();
                if (channelSamplesVar == nullptr) {
                    DBG_TO_FILE("WARNING (C++): Channel " << k << " is not an array, skipping");
                    continue;
                }
                if (channelSamplesVar->size() != numSamples) {
                    DBG_TO_FILE("WARNING (C++): Channel " << k << " has " << channelSamplesVar->size() << " samples, expected " << numSamples);
                }
                int actualSamples = juce::jmin(numSamples, channelSamplesVar->size());
                newChannel.samples.reserve(actualSamples);
                for (int s = 0; s < actualSamples; ++s) {
                    juce::var sampleVar = channelSamplesVar->getUnchecked(s);
                    newChannel.samples.push_back(sampleVar.isDouble() ? (float)convertVarToDoubleSafe(sampleVar, "") : 0.0f);
                }
                // Fill remaining samples with zeros if channel has fewer samples
                for (int s = actualSamples; s < numSamples; ++s) {
                    newChannel.samples.push_back(0.0f);
                }
                newRec->channels.push_back(newChannel);
            }

            // Read optional channel_positions and store in each channel
            juce::var channelPositionsVar = parsedJson.getProperty("channel_positions", juce::var());
            juce::DynamicObject* channelPositionsObj = channelPositionsVar.isObject() ? channelPositionsVar.getDynamicObject() : nullptr;
            for (auto& ch : newRec->channels)
            {
                ch.originalName = ch.name;

                if (channelPositionsObj == nullptr)
                    continue;

                juce::var xyVar = channelPositionsObj->getProperty(ch.name);
                juce::Array<juce::var>* xyArr = xyVar.getArray();
                if (xyArr == nullptr || xyArr->size() < 2)
                    continue;

                double x = convertVarToDoubleSafe(xyArr->getUnchecked(0), "");
                double y = convertVarToDoubleSafe(xyArr->getUnchecked(1), "");
                ch.positionX = (float)x;
                ch.positionY = (float)y;
                ch.hasPosition = true;
            }
            juce::String unit = parsedJson.getProperty("unit", juce::var("uV")).toString();
            normalizeRecordingUnits(*newRec, unit);
            newRec->originalChannels = newRec->channels;
            float totalHealthScore = 0.0f;
            newRec->electrodeHealthScores.reserve(newRec->channels.size());
            for (const auto& channel : newRec->channels) {
                float score = calculateHealthScore(channel.samples);
                newRec->electrodeHealthScores.push_back(score);
                totalHealthScore += score;
            }
            newRec->globalHealthScore = totalHealthScore / (float)newRec->channels.size();
            if (hasFOOOFResults) {
                auto* fooofObj = fooofResultsVar.getDynamicObject();
                if (fooofObj != nullptr) {
                    juce::Array<juce::var>* exponentsArray = fooofObj->getProperty("exponents").getArray();
                    juce::Array<juce::var>* qualityFlagsArray = fooofObj->getProperty("quality_flags").getArray();
                    juce::Array<juce::var>* rSquaredArray = fooofObj->getProperty("r_squared").getArray();
                    juce::Array<juce::var>* fitErrorsArray = fooofObj->getProperty("fit_errors").getArray();
                    if (exponentsArray != nullptr && qualityFlagsArray != nullptr) {
                        newRec->fooofResults.exponents.clear();
                        newRec->fooofResults.qualityFlags.clear();
                        newRec->fooofResults.rSquared.clear();
                        newRec->fooofResults.fitErrors.clear();
                        newRec->fooofResults.exponents.reserve(exponentsArray->size());
                        newRec->fooofResults.qualityFlags.reserve(qualityFlagsArray->size());
                        for (int i = 0; i < exponentsArray->size(); ++i) {
                            newRec->fooofResults.exponents.push_back(static_cast<float>(convertVarToDoubleSafe(exponentsArray->getUnchecked(i), "")));
                            newRec->fooofResults.qualityFlags.push_back(qualityFlagsArray->getUnchecked(i));
                            if (rSquaredArray != nullptr && i < rSquaredArray->size()) {
                                juce::var rSquaredVar = rSquaredArray->getUnchecked(i);
                                newRec->fooofResults.rSquared.push_back((!rSquaredVar.isVoid() && (rSquaredVar.isDouble() || rSquaredVar.isInt())) ? static_cast<float>(convertVarToDoubleSafe(rSquaredVar, "")) : -1.0f);
                            } else {
                                newRec->fooofResults.rSquared.push_back(-1.0f);
                            }
                            if (fitErrorsArray != nullptr && i < fitErrorsArray->size()) {
                                juce::var fitErrorVar = fitErrorsArray->getUnchecked(i);
                                newRec->fooofResults.fitErrors.push_back((!fitErrorVar.isVoid() && (fitErrorVar.isDouble() || fitErrorVar.isInt())) ? static_cast<float>(convertVarToDoubleSafe(fitErrorVar, "")) : -1.0f);
                            } else {
                                newRec->fooofResults.fitErrors.push_back(-1.0f);
                            }
                        }
                        newRec->fooofResults.available = true;
                    }
                }
            }
            recordings.push_back(std::move(newRec));
            processingStrip.updateFileSelector();
            selectRecording((int)recordings.size() - 1);
            updateStatus("CSV Loaded: " + fileName);
            resized();
        } else {
            updateStatus("Failed to load CSV: No channels found.");
        }
    } else {
        updateStatus("Failed to load CSV: Invalid data structure.");
    }
}

void MainComponent::exportProcessedFile()
{
    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;

    auto& rec = *recordings[selectedRecordingIdx];
    
    fileChooser = std::make_unique<juce::FileChooser>("EXPORT PROCESSED DATA", 
        juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("processed_" + rec.fileName), 
        "*.csv");

    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles, [this, &rec](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file.existsAsFile()) file.deleteFile();

        std::unique_ptr<juce::FileOutputStream> outputStream = file.createOutputStream();
        if (outputStream == nullptr) return;

        updateStatus("EXPORTING...");

        // 1. Header
        juce::String header = "Time";
        for (const auto& channel : rec.channels) header << "," << channel.name;
                outputStream->writeText(header + "\n", false, false, nullptr);

        // 2. Data
        // On suppose que tous les canaux ont la même taille et que le sampleRate est global
        if (!rec.channels.empty()) {
            int numSamples = (int)rec.channels[0].samples.size();
            double samplePeriod = 1.0 / rec.sampleRate;

            for (int s = 0; s < numSamples; ++s) {
                juce::String line = juce::String(s * samplePeriod, 6); // Timestamp
                for (const auto& channel : rec.channels) {
                    line << "," << juce::String(channel.samples[s], 6);
                }
                outputStream->writeText(line + "\n", false, false, nullptr);
            }
        }

        outputStream->flush();
        updateStatus("DATA EXPORTED: " + file.getFileName());
    });
}

void MainComponent::exportHdf5File(bool exportProcessed)
{
    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;

    auto& rec = *recordings[selectedRecordingIdx];
    juce::String defaultName = rec.fileName.upToLastOccurrenceOf(".", false, false) + (exportProcessed ? "_processed.h5" : ".h5");

    fileChooser = std::make_unique<juce::FileChooser>(exportProcessed ? "EXPORT HDF5 (PROCESSED)" : "EXPORT HDF5",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile(defaultName),
        "*.h5;*.hdf5");

    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles, [this, &rec, exportProcessed](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file == juce::File()) return;

        juce::File saveFile = file.getFileExtension().isEmpty() ? file.withFileExtension(".h5") : file;
        updateStatus("EXPORTING HDF5...");

        if (HDF5Serializer::exportRecording(rec, saveFile.getFullPathName().toStdString(), exportProcessed))
            updateStatus("HDF5 EXPORTED: " + saveFile.getFileName());
        else
            updateStatus("HDF5 EXPORT FAILED");
    });
}

void MainComponent::savePresetFile()
{
    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
    auto& rec = *recordings[selectedRecordingIdx];
    const int cardW = 168;
    std::vector<juce::Point<int>> positions;
    positions.reserve(rec.appliedTools.size());
    for (int i = 0; i < (int)rec.appliedTools.size(); ++i)
    {
        auto it = toolPositionsOnCanvas.find({selectedRecordingIdx, i});
        if (it != toolPositionsOnCanvas.end())
            positions.push_back(it->second);
        else
            positions.push_back(juce::Point<int>(80 + i * (cardW + 16), 80));
    }
    fileChooser = std::make_unique<juce::FileChooser>("SAVE PRESET",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.json");
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles, [this, &rec, positions](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file == juce::File()) return;
        juce::File saveFile = file.getFileExtension().isEmpty() ? file.withFileExtension(".json") : file;
        if (PresetManager::savePreset(rec.appliedTools, positions, saveFile.getFullPathName().toStdString()))
            updateStatus("PRESET SAVED: " + saveFile.getFileName());
        else
            updateStatus("PRESET SAVE FAILED");
    });
}

void MainComponent::loadPresetFile()
{
    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
    auto* rec = recordings[selectedRecordingIdx].get();
    int recIdx = selectedRecordingIdx;
    fileChooser = std::make_unique<juce::FileChooser>("LOAD PRESET",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.json");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, rec, recIdx](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (!file.existsAsFile()) return;
        std::vector<juce::Point<int>> positions;
        if (PresetManager::loadPreset(rec->appliedTools, positions, file.getFullPathName().toStdString()))
        {
            for (int i = 0; i < (int)positions.size() && i < (int)rec->appliedTools.size(); ++i)
                toolPositionsOnCanvas[{recIdx, i}] = positions[i];
            for (int i = (int)rec->appliedTools.size(); ; ++i)
            {
                auto it = toolPositionsOnCanvas.find({recIdx, i});
                if (it == toolPositionsOnCanvas.end()) break;
                toolPositionsOnCanvas.erase(it);
            }
            processingStrip.refreshFromCurrentRecording();
            updateVisualizerProcessing();
            homeCanvas.repaint();
            updateStatus("PRESET LOADED: " + file.getFileName());
        }
        else
            updateStatus("PRESET LOAD FAILED");
    });
}

void MainComponent::updateStatus(const juce::String& text)
{
    statusBar.setText(text, juce::dontSendNotification);
}

double MainComponent::convertVarToDoubleSafe(const juce::var& var, const juce::String& warningMessage)
{
    if (var.isDouble())
    {
        return static_cast<double>(var); // Use static_cast as a direct conversion attempt
    }
    updateStatus(warningMessage);
    return 0.0;
}


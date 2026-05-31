#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <functional>

/** Modal editor for EVENT MAPPER mapping table. */
class BuilderEventMapperEditor : public juce::Component
{
public:
    BuilderEventMapperEditor (BuilderGraph::Node& node, std::function<void()> onApplied);

    void paint (juce::Graphics& g) override;
    void resized() override;

    static void showDialog (BuilderGraph::Node& node, std::function<void()> onApplied);

private:
    struct RowWidgets
    {
        std::unique_ptr<juce::TextEditor> codesEditor;
        std::unique_ptr<juce::TextEditor> labelEditor;
        std::unique_ptr<juce::TextButton> removeButton;
    };

    void rebuildRowsFromNode();
    void applyToNode();
    void addRow();
    void removeRow (int index);
    void refreshAdvancedVisibility();

    BuilderGraph::Node& node_;
    std::function<void()> onApplied_;

    juce::Label titleLabel_;
    juce::Label subtitleLabel_;
    juce::Label tableHeaderCodes_;
    juce::Label tableHeaderTarget_;
    juce::Label emptyHintLabel_;
    juce::Label unmappedLabel_;
    juce::ToggleButton unmappedKeepRadio_;
    juce::ToggleButton unmappedDropRadio_;
    juce::ToggleButton advancedToggle_;
    juce::ToggleButton brainVisionTrimToggle_;
    juce::Viewport scroll_;
    juce::Component scrollContent_;
    juce::TextButton addRowButton_;
    juce::TextButton okButton_;
    juce::TextButton cancelButton_;

    std::vector<RowWidgets> rows_;
};

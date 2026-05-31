#include <catch2/catch_test_macros.hpp>
#include "BuilderGraph.h"

TEST_CASE("BuilderGraph default state", "[BuilderGraph]")
{
    BuilderGraph graph;
    REQUIRE(graph.getNodes().empty());
}

TEST_CASE("BuilderGraph addEegNode creates node with valid ID", "[BuilderGraph]")
{
    BuilderGraph graph;
    int id = graph.addEegNode(0, { 100, 200 }, "Test EEG");

    REQUIRE(id > 0);
    REQUIRE(graph.getNodes().size() == 1);

    const auto* node = graph.findNode(id);
    REQUIRE(node != nullptr);
    REQUIRE(node->kind == BuilderGraph::NodeKind::eeg);
    REQUIRE(node->position == juce::Point<int>(100, 200));
    REQUIRE(node->title == "Test EEG");
    REQUIRE(node->recordingIndex == 0);
}

TEST_CASE("BuilderGraph addToolNode assigns unique IDs", "[BuilderGraph]")
{
    BuilderGraph graph;
    int eegId = graph.addEegNode(0, { 0, 0 }, "EEG");
    int toolId = graph.addToolNode({ 200, 0 }, "Filter", "notch", "",
                                    Recording::ToolInstance{}, eegId);

    REQUIRE(eegId != toolId);
    REQUIRE(graph.getNodes().size() == 2);
}

TEST_CASE("BuilderGraph removeNode", "[BuilderGraph]")
{
    BuilderGraph graph;
    int id = graph.addEegNode(0, { 0, 0 }, "EEG");
    REQUIRE(graph.removeNode(id));
    REQUIRE(graph.getNodes().empty());
}

TEST_CASE("BuilderGraph removeNode returns false for missing ID", "[BuilderGraph]")
{
    BuilderGraph graph;
    REQUIRE_FALSE(graph.removeNode(9999));
}

TEST_CASE("BuilderGraph findNode returns nullptr for missing ID", "[BuilderGraph]")
{
    BuilderGraph graph;
    REQUIRE(graph.findNode(9999) == nullptr);
}

TEST_CASE("BuilderGraph clearAllNodes", "[BuilderGraph]")
{
    BuilderGraph graph;
    graph.addEegNode(0, { 0, 0 }, "A");
    graph.addEegNode(1, { 100, 0 }, "B");
    REQUIRE(graph.getNodes().size() == 2);

    graph.clearAllNodes();
    REQUIRE(graph.getNodes().empty());
}

TEST_CASE("BuilderGraph setNodePosition", "[BuilderGraph]")
{
    BuilderGraph graph;
    int id = graph.addEegNode(0, { 0, 0 }, "EEG");
    graph.setNodePosition(id, { 42, 84 });

    const auto* node = graph.findNode(id);
    REQUIRE(node != nullptr);
    REQUIRE(node->position == juce::Point<int>(42, 84));
}

TEST_CASE("BuilderGraph link nodes via setNodeInput", "[BuilderGraph]")
{
    BuilderGraph graph;
    int eegId = graph.addEegNode(0, { 0, 0 }, "EEG");
    int toolId = graph.addToolNode({ 200, 0 }, "Tool", "filter", "",
                                    Recording::ToolInstance{}, -2);

    graph.setNodeInput(toolId, eegId);
    const auto* tool = graph.findNode(toolId);
    REQUIRE(tool != nullptr);
    REQUIRE(tool->inputFromNodeId == eegId);
}

TEST_CASE("BuilderGraph clearInput disconnects node", "[BuilderGraph]")
{
    BuilderGraph graph;
    int eegId = graph.addEegNode(0, { 0, 0 }, "EEG");
    int toolId = graph.addToolNode({ 200, 0 }, "Tool", "filter", "",
                                    Recording::ToolInstance{}, eegId);

    graph.clearInput(toolId);
    const auto* tool = graph.findNode(toolId);
    REQUIRE(tool != nullptr);
    REQUIRE(tool->inputFromNodeId == -2);
}

TEST_CASE("BuilderGraph Node default values", "[BuilderGraph][Node]")
{
    BuilderGraph::Node node;

    REQUIRE(node.id == 0);
    REQUIRE(node.kind == BuilderGraph::NodeKind::eeg);
    REQUIRE(node.inputFromNodeId == -2);
    REQUIRE(node.secondInputFromNodeId == -2);
    REQUIRE(node.viewInputFromNodeId == -2);
    REQUIRE(node.modelInputFromNodeId == -2);
    REQUIRE(node.collapsed == false);
    REQUIRE(node.bypassed == false);
    REQUIRE(node.svmModelTrained == false);
}

TEST_CASE("BuilderGraph hasEegNode", "[BuilderGraph]")
{
    BuilderGraph graph;
    REQUIRE_FALSE(graph.hasEegNode());

    graph.addEegNode(0, { 0, 0 }, "EEG");
    REQUIRE(graph.hasEegNode());
}

TEST_CASE("BuilderGraph toggleNodeBypass", "[BuilderGraph]")
{
    BuilderGraph graph;
    int id = graph.addToolNode({ 0, 0 }, "Tool", "notch", "",
                                Recording::ToolInstance{}, -2);

    REQUIRE_FALSE(graph.findNode(id)->bypassed);
    graph.toggleNodeBypass(id);
    REQUIRE(graph.findNode(id)->bypassed);
    graph.toggleNodeBypass(id);
    REQUIRE_FALSE(graph.findNode(id)->bypassed);
}

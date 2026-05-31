cmake_minimum_required(VERSION 3.15)
set(_SIGNALSTUDIO_TOOLCHAIN_LOCAL "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake")

if(NOT EXISTS "${_SIGNALSTUDIO_TOOLCHAIN_LOCAL}")
    message(FATAL_ERROR "Local vcpkg toolchain missing: ${_SIGNALSTUDIO_TOOLCHAIN_LOCAL}")
endif()

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE OR NOT EXISTS "${CMAKE_TOOLCHAIN_FILE}")
    set(CMAKE_TOOLCHAIN_FILE "${_SIGNALSTUDIO_TOOLCHAIN_LOCAL}" CACHE STRING "" FORCE)
endif()
project(SignalStudio VERSION 0.0.1)

set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Path to JUCE framework root")
if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_DIR}. Set -DJUCE_DIR=/path/to/JUCE or clone JUCE into ${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
endif()
add_subdirectory("${JUCE_DIR}" juce_sdk)

# Melatonin Blur (module JUCE — blur / ombres CPU) https://github.com/sudara/melatonin_blur
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/third_party/melatonin_blur")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/third_party/ed25519")

# HDF5 + HighFive
find_package(hdf5 CONFIG REQUIRED)
find_package(ZLIB REQUIRED)
add_subdirectory(third_party/HighFive)

# ONNX Runtime (ICLabel DNN) — optionnel : stub si introuvable
set(SIGNALSTUDIO_ONNXRUNTIME_ROOT "" CACHE PATH "Arbre précompilé ONNX Runtime (include/ + lib/libonnxruntime*)")
find_package(onnxruntime CONFIG QUIET)
if(onnxruntime_FOUND AND TARGET onnxruntime::onnxruntime)
    message(STATUS "ONNX Runtime: package 'onnxruntime' (onnxruntime::onnxruntime)")
    set(SIGNALSTUDIO_WITH_ONNXRUNTIME 1)
else()
    find_path(SIGNALSTUDIO_ORT_INCLUDE NAMES onnxruntime_cxx_api.h
        PATHS
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime/include"
            "${SIGNALSTUDIO_ONNXRUNTIME_ROOT}/include"
            "$ENV{ONNXRUNTIME_ROOT}/include"
            "/usr/local/include"
    )
    find_library(SIGNALSTUDIO_ORT_LIB NAMES onnxruntime
        PATHS
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime/lib"
            "${SIGNALSTUDIO_ONNXRUNTIME_ROOT}/lib"
            "$ENV{ONNXRUNTIME_ROOT}/lib"
            "/usr/local/lib"
    )
    if(SIGNALSTUDIO_ORT_INCLUDE AND SIGNALSTUDIO_ORT_LIB)
        message(STATUS "ONNX Runtime: ${SIGNALSTUDIO_ORT_LIB}")
        set(SIGNALSTUDIO_WITH_ONNXRUNTIME 1)
    else()
        message(WARNING "ONNX Runtime introuvable — ICLabelClassifier en mode stub (définir vcpkg onnxruntime ou SIGNALSTUDIO_ONNXRUNTIME_ROOT).")
        set(SIGNALSTUDIO_WITH_ONNXRUNTIME 0)
    endif()
endif()

# Ajout des ressources (images)
juce_add_binary_data(Assets SOURCES 
    Images/back.png 
    Images/iconx.png
    Images/log.png
    Images/pet.png
    Images/figma/chassis.png
    Images/figma/A0.png
    Images/figma/A1.png
    Images/figma/A2.png
    Images/figma/A3.png
    Images/figma/A4.png
    Images/figma/A5.png
    Images/figma/A6.png
    Images/figma/A7.png
    Images/figma/audio.png
    Images/figma/bt_++.png
    Images/figma/bt_+.png
    Images/figma/bt_--.png
    Images/figma/bt_-.png
    Images/figma/bt_apply.png
    Images/figma/bt_brain.png
    Images/figma/bt_class.png
    Images/figma/bt_comp.png
    Images/figma/bt_copy.png
    Images/figma/bt_down.png
    Images/figma/bt_empty.png
    Images/figma/bt_eye.png
    Images/figma/bt_ica.png
    Images/figma/bt_left.png
    Images/figma/bt_menu.png
    Images/figma/bt_muscle.png
    Images/figma/bt_noise.png
    Images/figma/bt_reset.png
    Images/figma/bt_right.png
    Images/figma/bt_round.png
    Images/figma/bt_run.png
    Images/figma/bt_select.png
    Images/figma/screen.png
    Images/figma/bt_topo.png
    Images/figma/bt_up.png
    Images/figma/eeg.png
    Images/figma/in.png
    Images/figma/out.png
    Images/figma/Frame.svg
    Images/figma/eeg-structure.json
    Images/models/eegnet.gif
    Resources/electrode_registry.json
    font/pro.ttf
)

# Creation de l'application
juce_add_gui_app(SignalStudio
    PRODUCT_NAME "Signal Studio" 
    VERSION 0.0.1
    ICON_FILE "${CMAKE_CURRENT_SOURCE_DIR}/Images/log.png"
    PLIST_TO_MERGE "${CMAKE_CURRENT_SOURCE_DIR}/InfoPlistExtra.plist"
)

# Littéraux sources + exécution UTF-8 (Windows) : cohérent avec u8"" / SignalStudioUtf8::str.
if(MSVC)
    target_compile_options(SignalStudio PRIVATE /utf-8)
endif()

# Fichiers sources
target_sources(SignalStudio PRIVATE 
    Source/Utf8Literal.h
    Source/Main.cpp 
    Source/MainComponent.h 
    Source/MainComponent.cpp
    Source/MainComponent_Import.cpp
    Source/BuilderCanvas.h
    Source/BuilderCanvas.cpp
    Source/BuilderCanvasHud.cpp
    Source/BuilderNodeSelectionBar.h
    Source/BuilderNodeSelectionBar.cpp
    Source/BuilderNodeInfoPanel.h
    Source/BuilderNodeInfoPanel.cpp
    Source/BuilderMarkdownRenderer.h
    Source/BuilderMarkdownRenderer.cpp
    Source/BuilderCardGuide.h
    Source/BuilderCardGuide.cpp
    Source/BuilderRunButton.h
    Source/BuilderRunButton.cpp
    Source/BuilderStopButton.cpp
    Source/BuilderRunToolbar.cpp
    Source/BuilderSideRail.h
    Source/BuilderSideRail.cpp
    Source/BuilderSideRailIcons.h
    Source/BuilderSideRailIcons.cpp
    Source/BuilderSidePanel.h
    Source/BuilderSidePanel.cpp
    Source/BuilderConsolePanel.h
    Source/BuilderConsolePanel.cpp
    Source/BuilderLibraryModal.h
    Source/BuilderLibraryModal.cpp
    Source/BuilderLibraryModalIcons.h
    Source/BuilderLibraryModalIcons.cpp
    Source/GifAnimator.h
    Source/GifAnimator.cpp
    Source/BuilderLibraryWorkflowVideo.h
    Source/BuilderLibraryWorkflowVideo.cpp
    Source/BuilderGraph.h
    Source/BuilderGraph.cpp
    Source/BuilderGraphIca.h
    Source/BuilderGraphIca.cpp
    Source/Builder/BuilderIcaParams.h
    Source/Builder/BuilderIcaParams.cpp
    Source/Builder/BuilderIcaApply.h
    Source/Builder/BuilderIcaApply.cpp
    Source/BuilderTopoRenderer.cpp
    Source/BuilderSpectrogramRenderer.cpp
    Source/BuilderScatterRenderer.cpp
    Source/BuilderPsdRenderer.cpp
    Source/BuilderGraphPsd.cpp
    Source/BuilderErpRenderer.cpp
    Source/BuilderGraphErp.cpp
    Source/BuilderTrialMapRenderer.cpp
    Source/BuilderGraphTrialMap.cpp
    Source/BuilderEpochsImageRenderer.cpp
    Source/BuilderGraphEpochingMonitor.cpp
    Source/BuilderRejectLogData.cpp
    Source/BuilderRejectLogRenderer.cpp
    Source/BuilderGraphAutoRejectMonitor.cpp
    Source/BuilderThresholdMonitorData.cpp
    Source/BuilderMneThresholdMonitorRenderer.cpp
    Source/BuilderGraphMneThresholdMonitor.cpp
    Source/BuilderGraphScatter.cpp
    Source/BuilderGraphEvents.cpp
    Source/BuilderGraphEventMapper.cpp
    Source/BuilderGraphLatencyShifter.cpp
    Source/BuilderGraphBehavioralLinker.cpp
    Source/BuilderGraphReject.cpp
    Source/BuilderGraphAveraging.cpp
    Source/BuilderGraphAveragingMonitor.cpp
    Source/BuilderGraphChannelMath.cpp
    Source/BuilderGraphChannelMathMonitor.cpp
    Source/BuilderGraphPsdWelch.cpp
    Source/BuilderGraphPsdWelchMonitor.cpp
    Source/BuilderPsdWelchMonitorData.cpp
    Source/BuilderPsdWelchRenderer.cpp
    Source/BuilderGraphMorletTfr.cpp
    Source/BuilderGraphMorletTfrMonitor.cpp
    Source/BuilderMorletTfrMonitorData.cpp
    Source/BuilderMorletTfrRenderer.cpp
    Source/BuilderGraphResample.cpp
    Source/BuilderGraphResampleMonitor.cpp
    Source/BuilderResampleMonitorData.cpp
    Source/BuilderResampleRenderer.cpp
    Source/BuilderGraphDropChannels.cpp
    Source/BuilderGraphDropChannelsMonitor.cpp
    Source/BuilderDropChannelsMonitorData.cpp
    Source/BuilderDropChannelsRenderer.cpp
    Source/BuilderGraphBaseline.cpp
    Source/BuilderGraphBaselineMonitor.cpp
    Source/BuilderBaselineMonitorData.cpp
    Source/BuilderBaselineRenderer.cpp
    Source/BuilderGraphSvm.cpp
    Source/BuilderGraphRiemann.cpp
    Source/BuilderGraphRiemannManifold.cpp
    Source/BuilderRiemannClassifier.cpp
    Source/BuilderRiemannManifoldRunner.cpp
    Source/BuilderRiemannManifoldRenderer.cpp
    Source/BuilderParamUi.cpp
    Source/BuilderGraphMl.cpp
    Source/CardManifest.h
    Source/CardManifest.cpp
    Source/CardRegistry.h
    Source/CardRegistry.cpp
    Source/CardRunner.h
    Source/CardRunner.cpp
    Source/CardUpstreamValidator.h
    Source/CardUpstreamValidator.cpp
    Source/BuilderWorkflowWiring.h
    Source/BuilderWorkflowWiring.cpp
    Source/BuilderRunGolden.h
    Source/BuilderRunGolden.cpp
    Source/CardGraphSync.h
    Source/CardGraphSync.cpp
    Source/BuilderGraphPersistence.h
    Source/BuilderGraphPersistence.cpp
    Source/UserCardCreator.h
    Source/UserCardCreator.cpp
    Source/CardSettings.h
    Source/CardSettings.cpp
    Source/ConnectionValidator.h
    Source/ConnectionValidator.cpp
    Source/RunScheduler.h
    Source/RunScheduler.cpp
    Source/RunPhaseOrder.h
    Source/RunPhaseOrder.cpp
    Source/BuilderCardRenderer.h
    Source/BuilderCardRenderer.cpp
    Source/CardParamStore.h
    Source/CardParamStore.cpp
    Source/CardEditorBridge.h
    Source/CardEditorBridge.cpp
    Source/BuilderCardWebEditor.h
    Source/BuilderCardWebEditor.cpp
    Source/BuilderCardWebEditorHost.h
    Source/BuilderCardWebEditorHost.cpp
    Source/LicenseValidator.h
    Source/LicenseValidator.cpp
    Source/NativeHandlerRegistry.h
    Source/NativeHandlerRegistry.cpp
    Source/BuilderGraphLeakageAuditor.cpp
    Source/BuilderGraphMlPorts.cpp
    Source/BuilderGraphViewerInspect.cpp
    Source/BuilderGraphViewerInspectMonitor.cpp
    Source/BuilderViewerInspectRunner.cpp
    Source/BuilderGraphDl.cpp
    Source/BuilderGraphGnn.cpp
    Source/BuilderGraphGnnPorts.cpp
    Source/BuilderGraphEegNet.cpp
    Source/BuilderGraphDeepConvNet.cpp
    Source/BuilderDeepConvNetExporter.cpp
    Source/BuilderGraphShallowConvNet.cpp
    Source/BuilderShallowConvNetExporter.cpp
    Source/BuilderGraphEegTcNet.cpp
    Source/BuilderEegTcNetExporter.cpp
    Source/BuilderGraphEegConformer.cpp
    Source/BuilderEegConformerExporter.cpp
    Source/BuilderGraphTSCeption.cpp
    Source/BuilderTSCeptionExporter.cpp
    Source/BuilderGraphEegTransformer.cpp
    Source/BuilderGnnExporter.cpp
    Source/BuilderGnnBrainRenderer.cpp
    Source/BuilderMlRunner.cpp
    Source/BuilderDlRunner.cpp
    Source/BuilderSvmClassifier.cpp
    Source/BuilderEegNetExporter.cpp
    Source/BuilderEegTransformerExporter.cpp
    Source/BuilderGraphFcInspect.cpp
    Source/BuilderFcInspectRunner.cpp
    Source/BuilderDlHistoryRenderer.cpp
    Source/BuilderDlEvalRenderer.cpp
    Source/BuilderDlEvalRunner.cpp
    Source/BuilderGraphForwardModel.cpp
    Source/BuilderGraphForwardModelMonitor.cpp
    Source/BuilderForwardModelMonitorData.cpp
    Source/BuilderForwardModelRenderer.cpp
    Source/BuilderGraphSourceEstimate.cpp
    Source/BuilderGraphSourceEstimateMonitor.cpp
    Source/BuilderSourceEstimateMonitorData.cpp
    Source/BuilderSourceEstimateBrainRenderer.cpp
    Source/BuilderGraphConcatenate.cpp
    Source/BuilderGraphConcatenateMonitor.cpp
    Source/BuilderConcatenateMonitorData.cpp
    Source/BuilderConcatenateRenderer.cpp
    Source/BuilderGraphClusterPermutation.cpp
    Source/BuilderClusterPermutationMonitorData.cpp
    Source/BuilderClusterPermutationErpRenderer.cpp
    Source/BuilderGraphExportData.cpp
    Source/BuilderGraphExportMonitor.cpp
    Source/BuilderExportMonitorData.cpp
    Source/BuilderExportRenderer.cpp
    Source/BuilderGraphManualInterpolation.cpp
    Source/BuilderGraphManualInterpolationMonitor.cpp
    Source/BuilderManualInterpolationMonitorData.cpp
    Source/BuilderManualInterpolationRenderer.cpp
    Source/BuilderGraphBasicStats.cpp
    Source/BuilderGraphBasicStatsMonitor.cpp
    Source/BuilderBasicStatsMonitorData.cpp
    Source/BuilderBasicStatsReportRenderer.cpp
    Source/BuilderGraphFunctionalConnectivity.cpp
    Source/BuilderGraphFunctionalConnectivityMonitor.cpp
    Source/BuilderFunctionalConnectivityMonitorData.cpp
    Source/BuilderFunctionalConnectivityRenderer.cpp
    Source/BuilderGraphConfusionMatrixMonitor.cpp
    Source/BuilderConfusionMatrixMonitorData.cpp
    Source/BuilderConfusionMatrixRenderer.cpp
    Source/BuilderConfusionMatrixRunner.cpp
    Source/BuilderGraphMlPredTruthMonitor.cpp
    Source/BuilderGraphClassificationReportMonitor.cpp
    Source/BuilderGraphDataset.cpp
    Source/BuilderClassificationReportMonitorData.cpp
    Source/BuilderClassificationReportRenderer.cpp
    Source/BuilderClassificationReportRunner.cpp
    Source/BuilderGraphRocAucMonitor.cpp
    Source/BuilderRocAucMonitorData.cpp
    Source/BuilderRocAucRenderer.cpp
    Source/BuilderRocAucRunner.cpp
    Source/BuilderMlEvaluationRunner.cpp
    Source/BuilderGraphMlModelInspector.cpp
    Source/BuilderGraphGraphStructureViewer.cpp
    Source/BuilderGraphStructureViewerRunner.cpp
    Source/BuilderGraphStructureRenderer.cpp
    Source/BuilderGraphAutoencoder.cpp
    Source/BuilderAutoencoderExporter.cpp
    Source/BuilderGraphReconMonitor.cpp
    Source/BuilderReconMonitorRunner.cpp
    Source/BuilderReconMonitorRenderer.cpp
    Source/BuilderGraphLatentExplorer.cpp
    Source/BuilderLatentExplorerRunner.cpp
    Source/BuilderLatentExplorerRenderer.cpp
    Source/BuilderGraphSpikesPorts.cpp
    Source/BuilderGraphSpikeEncoder.cpp
    Source/BuilderSpikeEncoderRunner.cpp
    Source/BuilderGraphSnn.cpp
    Source/BuilderSnnExporter.cpp
    Source/BuilderGraphSnnRasterMonitor.cpp
    Source/BuilderSnnRasterRunner.cpp
    Source/BuilderSnnRasterRenderer.cpp
    Source/BuilderGraphDomainPorts.cpp
    Source/BuilderGraphDomainSplitter.cpp
    Source/BuilderDomainSplitterRunner.cpp
    Source/BuilderGraphTransferLearning.cpp
    Source/BuilderTransferLearningExporter.cpp
    Source/BuilderGraphDomainAlignmentMonitor.cpp
    Source/BuilderDomainAlignmentRunner.cpp
    Source/BuilderDomainAlignmentRenderer.cpp
    Source/BuilderGraphGenerativeArchitecture.cpp
    Source/BuilderGenerativeExporter.cpp
    Source/BuilderGraphAdversarialFit.cpp
    Source/BuilderAdversarialFitRunner.cpp
    Source/BuilderGraphSyntheticInjector.cpp
    Source/BuilderSyntheticInjectorRunner.cpp
    Source/BuilderGraphSyntheticInspector.cpp
    Source/BuilderSyntheticInspectorRunner.cpp
    Source/BuilderSyntheticInspectorRenderer.cpp
    Source/BuilderGraphSyntheticPorts.cpp
    Source/BuilderGraphFilterBankExtractor.cpp
    Source/BuilderFilterBankExtractorRunner.cpp
    Source/BuilderGraphFbcspClassifier.cpp
    Source/BuilderFbcspClassifier.cpp
    Source/BuilderGraphFbcspSelectionViewer.cpp
    Source/BuilderFbcspSelectionRunner.cpp
    Source/BuilderFbcspSelectionRenderer.cpp
    Source/BuilderGraphXdawnSpatialFilter.cpp
    Source/BuilderXdawnSpatialFilterRunner.cpp
    Source/BuilderGraphXdawnClassifier.cpp
    Source/BuilderXdawnClassifier.cpp
    Source/BuilderGraphXdawnErpViewer.cpp
    Source/BuilderXdawnErpViewerRunner.cpp
    Source/BuilderXdawnErpViewerRenderer.cpp
    Source/BuilderMlModelInspectorRunner.cpp
    Source/BuilderMlModelInspectorRenderer.cpp
    Source/BuilderAveragingMonitorData.cpp
    Source/BuilderAveragingJointRenderer.cpp
    Source/BuilderRejectRunner.cpp
    Source/BuilderMonitorPlotRender.cpp
    Source/BuilderEventMapperEditor.cpp
    Source/BuilderEventMapperSanityRenderer.cpp
    Source/BuilderLatencyShifterRenderer.cpp
    Source/BuilderBehavioralLinkerRenderer.cpp
    Source/Tools/EventMapper.cpp
    Source/Tools/LatencyShifter.cpp
    Source/Tools/BehavioralLinker.cpp
    Source/BuilderEventsStemRenderer.cpp
    Source/BuilderGraphEventsStem.cpp
    Source/Tools/CspEngine.cpp
    Source/BuilderPipelineProcessor.h
    Source/BuilderPipelineProcessor.cpp
    Source/BuilderPipelinePaint.h
    Source/BuilderPipelinePaint.cpp
    Source/BuilderDrag.h
    Source/BuilderDrag.cpp
    Source/BuilderToolLibrary.h
    Source/BuilderToolLibrary.cpp
    Source/BuilderFilesLibrary.h
    Source/BuilderFilesLibrary.cpp
    Source/BuilderNodesPanel.h
    Source/BuilderNodesPanel.cpp
    Source/BuilderFilesPanel.h
    Source/BuilderFilesPanel.cpp
    Source/Import/Hdf5AccessLock.h
    Source/Import/Hdf5AccessLock.cpp
    Source/Import/CanonicalHdf5Importer.h
    Source/Import/CanonicalHdf5Importer.cpp
    Source/Import/ImportSanityChecks.h
    Source/Import/ImportSanityChecks.cpp
    Source/Import/PythonBridgeRunner.h
    Source/Import/PythonBridgeRunner.cpp
    Source/Import/EegImportFacade.h
    Source/Import/EegImportFacade.cpp
    Source/Tools/EventsImporter.h
    Source/Tools/EventsImporter.cpp
    Source/SignalStudioPython.h
    Source/SignalStudioPython.cpp
    Source/CodeTokenisers.cpp
    Source/CodeTokenisers.h
    Source/ParticleData.h
    Source/GraphEngine.h
    Source/GraphEngine.cpp
    Source/ElectrodeRegistry.cpp
    Source/MontageResolver.cpp
    Source/HeadRenderer.cpp
    Source/Tools/ModernLookAndFeel.h
    Source/Tools/ModernLookAndFeel.cpp
    Source/Tools/SignalProcessor.h
    Source/Tools/SignalProcessor.cpp
    Source/Tools/Recording.h
    Source/Tools/Recording.cpp
    Source/Tools/FilterParametersWindow.h
    Source/Tools/FilterParametersWindow.cpp
    Source/Tools/NotchWindow.h
    Source/Tools/NotchWindow.cpp
    Source/Tools/BandB1Window.h
    Source/Tools/BandB1Window.cpp
    Source/Tools/SignalProcessorWindow.h
    Source/Tools/SignalProcessorWindow.cpp
    Source/Tools/SignalProcessorColours.h
    Source/Tools/SignalProcessorButton.h
    Source/Tools/SignalProcessorButton.cpp
    Source/Tools/SignalProcessorKnob.cpp
    Source/Tools/GlassmorphismContainer.cpp
    Source/Tools/VerticalLevelMeter.cpp
    Source/Tools/ColorGrading.h
    Source/Tools/SignalProcessorLayout.h
    Source/Tools/AnimationCurves.h
    Source/Tools/GlowEffects.h
    Source/Tools/SkeletonPlaceholder.cpp
    Source/Tools/SvgStyledComponent.cpp
    Source/Tools/CircularTrack.cpp
    Source/Tools/SignalVisualizerTab.h
    Source/Tools/SignalVisualizerTab.cpp
    Source/Tools/SensorHealthCheckTab.h
    Source/Tools/SensorHealthCheckTab.cpp
    Source/Tools/SensorHealthCheckWindow.h
    Source/Tools/SensorHealthCheckWindow.cpp
    Source/Tools/DebugHealthCheckTab.h
    Source/Tools/DebugHealthCheckTab.cpp
    Source/Tools/InnerShadowContainer.h
    Source/Tools/InnerShadowContainer.cpp
    Source/Tools/Stats.h
    Source/Tools/Stats.cpp
    Source/Tools/StatsWindow.h
    Source/Tools/StatsWindow.cpp
    Source/Tools/TemplateWindow.h
    Source/Tools/TemplateWindow.cpp
    Source/Tools/KnobWindow.h
    Source/Tools/KnobWindow.cpp
    Source/Tools/TestWindow.h
    Source/Tools/TestWindow.cpp
    Source/Tools/KestrelWindow.h
    Source/Tools/KestrelWindow.cpp
    Source/Tools/NaiveBayesQdaClassifier.h
    Source/Tools/NaiveBayesQdaClassifier.cpp
    Source/Tools/NbQdaGaussianPlotComponent.h
    Source/Tools/NbQdaGaussianPlotComponent.cpp
    Source/Tools/NbQdaVizTabBar.h
    Source/Tools/NbQdaVizTabBar.cpp
    Source/Tools/NbQdaConfusionMatrixPlotComponent.h
    Source/Tools/NbQdaConfusionMatrixPlotComponent.cpp
    Source/Tools/NbQdaCovariancePlotComponent.h
    Source/Tools/NbQdaCovariancePlotComponent.cpp
    Source/Tools/NbQdaRocPlotComponent.h
    Source/Tools/NbQdaRocPlotComponent.cpp
    Source/Tools/NbQdaLogProbaPlotComponent.h
    Source/Tools/NbQdaLogProbaPlotComponent.cpp
    Source/Tools/NbQdaFeatureImportancePlotComponent.h
    Source/Tools/NbQdaFeatureImportancePlotComponent.cpp
    Source/Tools/NbQdaCalibrationPlotComponent.h
    Source/Tools/NbQdaCalibrationPlotComponent.cpp
    Source/Tools/NaiveBayesQdaWindow.h
    Source/Tools/NaiveBayesQdaWindow.cpp
    Source/Tools/PreferencesWindow.h
    Source/Tools/PreferencesWindow.cpp
    Source/Tools/Map2DWindow.h
    Source/Tools/Map2DWindow.cpp
    Source/Tools/TopomapWindow.h
    Source/Tools/TopomapWindow.cpp
    Source/Tools/R1RejectWindow.h
    Source/Tools/R1RejectWindow.cpp
    Source/Tools/FastIca.h
    Source/Tools/FastIca.cpp
    Source/Tools/ICLabelClassifier.h
    Source/Tools/ICLabelClassifier.cpp
    Source/Tools/PresetManager.h
    Source/Tools/PresetManager.cpp
    Source/Tools/CircularGauge.h
    Source/Tools/CircularGauge.cpp
    Source/Tools/SignalProcessorWindowMainTabContent.cpp
    Source/Components/RotaryKnob3D.h
    Source/Components/RotaryKnob3D.cpp
    Source/Components/RotaryKnobWithArc.h
    Source/Components/RotaryKnobWithArc.cpp
    Source/Components/RotaryKnobContainer.h
    Source/Components/RotaryKnobContainer.cpp
    Source/Components/FLStudioKnob.h
    Source/Components/FLStudioKnob.cpp
    Source/Tools/HDF5Serializer.h
    Source/Tools/HDF5Serializer.cpp
)

# Modules JUCE
target_link_libraries(SignalStudio PRIVATE 
    Assets
    melatonin_blur
    signalstudio_ed25519
    juce::juce_core 
    juce::juce_graphics 
    juce::juce_gui_basics 
    juce::juce_events 
    juce::juce_data_structures 
    juce::juce_gui_extra
    juce::juce_video
    juce::juce_opengl
    juce::juce_audio_basics
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    hdf5::hdf5-static
    HighFive
    ZLIB::ZLIB
)

if(SIGNALSTUDIO_WITH_ONNXRUNTIME)
    target_compile_definitions(SignalStudio PRIVATE SIGNALSTUDIO_WITH_ONNXRUNTIME=1)
    if(TARGET onnxruntime::onnxruntime)
        target_link_libraries(SignalStudio PRIVATE onnxruntime::onnxruntime)
    else()
        target_include_directories(SignalStudio PRIVATE ${SIGNALSTUDIO_ORT_INCLUDE})
        target_link_libraries(SignalStudio PRIVATE ${SIGNALSTUDIO_ORT_LIB})
        get_filename_component (_SIGNALSTUDIO_ORT_LIB_DIR "${SIGNALSTUDIO_ORT_LIB}" DIRECTORY)
        set_target_properties (SignalStudio PROPERTIES BUILD_RPATH "${_SIGNALSTUDIO_ORT_LIB_DIR}")
    endif()
else()
    target_compile_definitions(SignalStudio PRIVATE SIGNALSTUDIO_WITH_ONNXRUNTIME=0)
endif()

# Options
target_compile_definitions(SignalStudio PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0)

# GENERATION DU HEADER (Indispensable)
juce_generate_juce_header(SignalStudio)

# Python unifié : scripts + venv relocatable (third_party/signalstudio_venv → Resources/)
option(SIGNALSTUDIO_BUNDLE_PYTHON_VENV "Copier third_party/signalstudio_venv dans le bundle à chaque build" ON)

set(_SIGNALSTUDIO_VENV "${CMAKE_CURRENT_SOURCE_DIR}/third_party/signalstudio_venv")
if(WIN32)
    set(_SIGNALSTUDIO_VENV_PY "${_SIGNALSTUDIO_VENV}/Scripts/python.exe")
else()
    set(_SIGNALSTUDIO_VENV_PY "${_SIGNALSTUDIO_VENV}/bin/python")
endif()

set(_SIGNALSTUDIO_PY_MARKER "${CMAKE_CURRENT_SOURCE_DIR}/third_party/signalstudio_python_executable.txt")
set(_SIGNALSTUDIO_ICLABEL_PYDEPS_SRC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/iclabel_pydeps")

if(APPLE OR WIN32)
    set(_SS_PY_RESOURCES "$<TARGET_FILE_DIR:SignalStudio>/../Resources")
    set(_SS_PY_SCRIPTS_DEST "${_SS_PY_RESOURCES}/scripts")
elseif(UNIX)
    set(_SS_PY_RESOURCES "$<TARGET_FILE_DIR:SignalStudio>/Resources")
    set(_SS_PY_SCRIPTS_DEST "${_SS_PY_RESOURCES}/scripts")
endif()

if(APPLE OR WIN32 OR UNIX)
    set(_SS_PY_DEPLOY_COMMANDS
        COMMAND ${CMAKE_COMMAND} -E make_directory "${_SS_PY_SCRIPTS_DEST}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/iclabel_run.py"
                "${_SS_PY_SCRIPTS_DEST}/iclabel_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/compute_ica.py"
                "${_SS_PY_SCRIPTS_DEST}/compute_ica.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/universal_eeg_loader.py"
                "${_SS_PY_SCRIPTS_DEST}/universal_eeg_loader.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mne_montage_resolve.py"
                "${_SS_PY_SCRIPTS_DEST}/mne_montage_resolve.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/nbqda_run.py"
                "${_SS_PY_SCRIPTS_DEST}/nbqda_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/svm_run.py"
                "${_SS_PY_SCRIPTS_DEST}/svm_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/riemann_run.py"
                "${_SS_PY_SCRIPTS_DEST}/riemann_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/riemann_manifold_monitor_run.py"
                "${_SS_PY_SCRIPTS_DEST}/riemann_manifold_monitor_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ml_pipeline_run.py"
                "${_SS_PY_SCRIPTS_DEST}/ml_pipeline_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/signalstudio_ml_utils.py"
                "${_SS_PY_SCRIPTS_DEST}/signalstudio_ml_utils.py"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/signalstudio_sdk"
                "${_SS_PY_SCRIPTS_DEST}/signalstudio_sdk"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/Resources/cards"
                "${_SS_PY_RESOURCES}/cards"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/Resources/CardEditor"
                "${_SS_PY_RESOURCES}/CardEditor"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ml_evaluation_monitor.py"
                "${_SS_PY_SCRIPTS_DEST}/ml_evaluation_monitor.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ml_model_inspector_run.py"
                "${_SS_PY_SCRIPTS_DEST}/ml_model_inspector_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/dl_pipeline_run.py"
                "${_SS_PY_SCRIPTS_DEST}/dl_pipeline_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/eegnet_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/eegnet_torch.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/deepconvnet_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/deepconvnet_torch.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/shallowconvnet_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/shallowconvnet_torch.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/eeg_tcnet_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/eeg_tcnet_torch.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/eeg_conformer_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/eeg_conformer_torch.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/tsception_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/tsception_torch.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/eeg_transformer_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/eeg_transformer_torch.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gnn_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/gnn_torch.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gnn_graph_adjacency.py"
                "${_SS_PY_SCRIPTS_DEST}/gnn_graph_adjacency.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gnn_brain_monitor_run.py"
                "${_SS_PY_SCRIPTS_DEST}/gnn_brain_monitor_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/graph_structure_viewer_run.py"
                "${_SS_PY_SCRIPTS_DEST}/graph_structure_viewer_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/autoencoder_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/autoencoder_torch.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/signal_reconstruction_monitor_run.py"
                "${_SS_PY_SCRIPTS_DEST}/signal_reconstruction_monitor_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/latent_space_explorer_run.py"
                "${_SS_PY_SCRIPTS_DEST}/latent_space_explorer_run.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/snn_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/snn_torch.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/snn_raster_monitor_run.py"
                "${_SS_PY_SCRIPTS_DEST}/snn_raster_monitor_run.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/domain_adaptation_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/domain_adaptation_torch.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/domain_alignment_monitor_run.py"
                "${_SS_PY_SCRIPTS_DEST}/domain_alignment_monitor_run.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/generative_torch.py"
                "${_SS_PY_SCRIPTS_DEST}/generative_torch.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/synthetic_eeg_inspector_run.py"
                "${_SS_PY_SCRIPTS_DEST}/synthetic_eeg_inspector_run.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/fbcsp_core.py"
                "${_SS_PY_SCRIPTS_DEST}/fbcsp_core.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/fbcsp_run.py"
                "${_SS_PY_SCRIPTS_DEST}/fbcsp_run.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/fbcsp_selection_monitor_run.py"
                "${_SS_PY_SCRIPTS_DEST}/fbcsp_selection_monitor_run.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/xdawn_core.py"
                "${_SS_PY_SCRIPTS_DEST}/xdawn_core.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/xdawn_run.py"
                "${_SS_PY_SCRIPTS_DEST}/xdawn_run.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/xdawn_erp_viewer_run.py"
                "${_SS_PY_SCRIPTS_DEST}/xdawn_erp_viewer_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/fc_matrix_monitor_run.py"
                "${_SS_PY_SCRIPTS_DEST}/fc_matrix_monitor_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/topo_monitor_run.py"
                "${_SS_PY_SCRIPTS_DEST}/topo_monitor_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/psd_monitor_run.py"
                "${_SS_PY_SCRIPTS_DEST}/psd_monitor_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/dl_eval_monitor.py"
                "${_SS_PY_SCRIPTS_DEST}/dl_eval_monitor.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ml_confusion_matrix.py"
                "${_SS_PY_SCRIPTS_DEST}/ml_confusion_matrix.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ml_classification_report.py"
                "${_SS_PY_SCRIPTS_DEST}/ml_classification_report.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ml_roc_auc.py"
                "${_SS_PY_SCRIPTS_DEST}/ml_roc_auc.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/events_loader.py"
                "${_SS_PY_SCRIPTS_DEST}/events_loader.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/verify_signalstudio_python.py"
                "${_SS_PY_SCRIPTS_DEST}/verify_signalstudio_python.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ica_rejection_post.py"
                "${_SS_PY_SCRIPTS_DEST}/ica_rejection_post.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/reject_common.py"
                "${_SS_PY_SCRIPTS_DEST}/reject_common.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/plot_config.py"
                "${_SS_PY_SCRIPTS_DEST}/plot_config.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/epoching_run.py"
                "${_SS_PY_SCRIPTS_DEST}/epoching_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/autoreject_run.py"
                "${_SS_PY_SCRIPTS_DEST}/autoreject_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mne_threshold_reject_run.py"
                "${_SS_PY_SCRIPTS_DEST}/mne_threshold_reject_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/averaging_run.py"
                "${_SS_PY_SCRIPTS_DEST}/averaging_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/channel_math_run.py"
                "${_SS_PY_SCRIPTS_DEST}/channel_math_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/psd_welch_run.py"
                "${_SS_PY_SCRIPTS_DEST}/psd_welch_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/morlet_tfr_run.py"
                "${_SS_PY_SCRIPTS_DEST}/morlet_tfr_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/resample_run.py"
                "${_SS_PY_SCRIPTS_DEST}/resample_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/drop_channels_run.py"
                "${_SS_PY_SCRIPTS_DEST}/drop_channels_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/baseline_correction_run.py"
                "${_SS_PY_SCRIPTS_DEST}/baseline_correction_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/forward_model_run.py"
                "${_SS_PY_SCRIPTS_DEST}/forward_model_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/source_estimate_loreta_run.py"
                "${_SS_PY_SCRIPTS_DEST}/source_estimate_loreta_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/concatenate_epochs_run.py"
                "${_SS_PY_SCRIPTS_DEST}/concatenate_epochs_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/dataset_pool_epochs_run.py"
                "${_SS_PY_SCRIPTS_DEST}/dataset_pool_epochs_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/cluster_permutation_run.py"
                "${_SS_PY_SCRIPTS_DEST}/cluster_permutation_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_data_run.py"
                "${_SS_PY_SCRIPTS_DEST}/export_data_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/manual_interpolation_run.py"
                "${_SS_PY_SCRIPTS_DEST}/manual_interpolation_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/basic_stats_ttest_run.py"
                "${_SS_PY_SCRIPTS_DEST}/basic_stats_ttest_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/functional_connectivity_run.py"
                "${_SS_PY_SCRIPTS_DEST}/functional_connectivity_run.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ica_stability_post.py"
                "${_SS_PY_SCRIPTS_DEST}/ica_stability_post.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ica_menu_params.py"
                "${_SS_PY_SCRIPTS_DEST}/ica_menu_params.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ica_symmetric_nl.py"
                "${_SS_PY_SCRIPTS_DEST}/ica_symmetric_nl.py"
        COMMAND ${CMAKE_COMMAND} -E rm -rf "${_SS_PY_SCRIPTS_DEST}/ica_backends"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ica_backends"
                "${_SS_PY_SCRIPTS_DEST}/ica_backends"
    )

    if(SIGNALSTUDIO_BUNDLE_PYTHON_VENV AND EXISTS "${_SIGNALSTUDIO_VENV_PY}")
        list(APPEND _SS_PY_DEPLOY_COMMANDS
            COMMAND ${CMAKE_COMMAND} -E rm -rf "${_SS_PY_RESOURCES}/signalstudio_venv"
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${_SIGNALSTUDIO_VENV}"
                    "${_SS_PY_RESOURCES}/signalstudio_venv"
            COMMAND "${_SIGNALSTUDIO_VENV_PY}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/verify_signalstudio_python.py"
        )
        if(WIN32)
            list(APPEND _SS_PY_DEPLOY_COMMANDS
                COMMAND ${CMAKE_COMMAND}
                        -DMARKER_FILE=${_SS_PY_RESOURCES}/signalstudio_python_executable.txt
                        -DPYTHON_EXE=${_SS_PY_RESOURCES}/signalstudio_venv/Scripts/python.exe
                        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/WriteBundledPythonMarker.cmake
            )
        else()
            list(APPEND _SS_PY_DEPLOY_COMMANDS
                COMMAND ${CMAKE_COMMAND}
                        -DMARKER_FILE=${_SS_PY_RESOURCES}/signalstudio_python_executable.txt
                        -DPYTHON_EXE=${_SS_PY_RESOURCES}/signalstudio_venv/bin/python
                        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/WriteBundledPythonMarker.cmake
            )
        endif()
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/iclabel_python_executable.txt")
            list(APPEND _SS_PY_DEPLOY_COMMANDS
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/iclabel_python_executable.txt"
                        "${_SS_PY_RESOURCES}/iclabel_python_executable.txt"
            )
        endif()
        message(STATUS "Signal Studio: bundling Python venv → Resources/signalstudio_venv")
    else()
        if(EXISTS "${_SIGNALSTUDIO_PY_MARKER}")
            list(APPEND _SS_PY_DEPLOY_COMMANDS
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${_SIGNALSTUDIO_PY_MARKER}"
                        "${_SS_PY_RESOURCES}/signalstudio_python_executable.txt"
            )
        endif()
        if(EXISTS "${_SIGNALSTUDIO_ICLABEL_PYDEPS_SRC}/mne_icalabel")
            list(APPEND _SS_PY_DEPLOY_COMMANDS
                COMMAND ${CMAKE_COMMAND} -E rm -rf "${_SS_PY_RESOURCES}/iclabel_pydeps"
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                        "${_SIGNALSTUDIO_ICLABEL_PYDEPS_SRC}"
                        "${_SS_PY_RESOURCES}/iclabel_pydeps"
            )
            message(STATUS "Signal Studio: legacy iclabel_pydeps (venv absent — préférez install_signalstudio_python.sh)")
        else()
            message(WARNING "Python: exécutez bash scripts/install_signalstudio_python.sh puis recompilez.")
        endif()
    endif()

    add_custom_command(TARGET SignalStudio POST_BUILD
        ${_SS_PY_DEPLOY_COMMANDS}
        COMMENT "Deploy Python scripts and runtime (unified venv or legacy iclabel_pydeps)"
    )
endif()

# Cross-platform resource deployment helper
if(APPLE)
    set(_SS_RESOURCES_PREFIX "$<TARGET_FILE_DIR:SignalStudio>/../Resources")
else()
    set(_SS_RESOURCES_PREFIX "$<TARGET_FILE_DIR:SignalStudio>/Resources")
endif()

macro(ss_deploy_resource_dir SRC_DIR DEST_NAME COMMENT_MSG)
    add_custom_command(TARGET SignalStudio POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -rf "${_SS_RESOURCES_PREFIX}/${DEST_NAME}"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${SRC_DIR}" "${_SS_RESOURCES_PREFIX}/${DEST_NAME}"
        COMMENT "${COMMENT_MSG}")
endmacro()

ss_deploy_resource_dir("${CMAKE_CURRENT_SOURCE_DIR}/Resources/JSAudioKnobs" "JSAudioKnobs" "Deploy JSAudioKnobs (local KNOB gallery)")
ss_deploy_resource_dir("${CMAKE_CURRENT_SOURCE_DIR}/Resources/EEGNet"       "EEGNet"       "Deploy EEGNet (Micro Drive UI)")
ss_deploy_resource_dir("${CMAKE_CURRENT_SOURCE_DIR}/Resources/NbQda"        "NbQda"        "Deploy NbQda (Gaussian display UI)")
ss_deploy_resource_dir("${CMAKE_CURRENT_SOURCE_DIR}/Videos"                 "Videos"        "Deploy Videos (workflow library previews)")
ss_deploy_resource_dir("${CMAKE_CURRENT_SOURCE_DIR}/Resources/BuilderCardGuides" "BuilderCardGuides" "Deploy BuilderCardGuides (card inspector docs)")

# Model library thumbnails (single file, not a directory)
add_custom_command(TARGET SignalStudio POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${_SS_RESOURCES_PREFIX}/Images/models"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/Images/models/eegnet.gif"
            "${_SS_RESOURCES_PREFIX}/Images/models/eegnet.gif"
    COMMENT "Deploy Images/models (library thumbnails)")

# SECURITE : On dit au compilateur de regarder dans le dossier Source
target_include_directories(SignalStudio PRIVATE 
    Source 
    Source/Tools
    third_party/HighFive/include
)

# ──────────────── Tests (Catch2) ────────────────
option(SIGNALSTUDIO_BUILD_TESTS "Build unit tests" OFF)
if(SIGNALSTUDIO_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.7.1
    )
    FetchContent_MakeAvailable(Catch2)

    add_executable(SignalStudioTests
        tests/test_main.cpp
        tests/test_builder_graph.cpp
        Source/BuilderGraph.h
        Source/BuilderGraph.cpp
        Source/Tools/Recording.h
        Source/Tools/Recording.cpp
        Source/GraphEngine.h
        Source/GraphEngine.cpp
        Source/ElectrodeRegistry.cpp
        Source/MontageResolver.cpp
        Source/Tools/SignalProcessor.h
        Source/Tools/SignalProcessor.cpp
    )
    target_link_libraries(SignalStudioTests PRIVATE
        Catch2::Catch2WithMain
        juce::juce_core
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_events
        juce::juce_data_structures
        juce::juce_gui_extra
        juce::juce_audio_basics
        hdf5::hdf5-static
        HighFive
        ZLIB::ZLIB
    )
    target_include_directories(SignalStudioTests PRIVATE
        Source
        Source/Tools
        third_party/HighFive/include
    )
    target_compile_definitions(SignalStudioTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1
    )
    juce_generate_juce_header(SignalStudioTests)

    include(CTest)
    include(Catch)
    catch_discover_tests(SignalStudioTests)
endif()
cmake_minimum_required(VERSION 3.15)
set(CMAKE_TOOLCHAIN_FILE "/Users/constellation/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
project(SignalStudio VERSION 0.0.1)

# Lien vers JUCE
add_subdirectory(/Users/constellation/JUCE juce_sdk)

# Melatonin Blur (module JUCE — blur / ombres CPU) https://github.com/sudara/melatonin_blur
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/third_party/melatonin_blur")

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
            "${SIGNALSTUDIO_ONNXRUNTIME_ROOT}/include"
            "$ENV{ONNXRUNTIME_ROOT}/include"
            "/usr/local/include"
    )
    find_library(SIGNALSTUDIO_ORT_LIB NAMES onnxruntime
        PATHS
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

# Fichiers sources
target_sources(SignalStudio PRIVATE 
    Source/Main.cpp 
    Source/MainComponent.h 
    Source/MainComponent.cpp
    Source/CodeTokenisers.cpp
    Source/CodeTokenisers.h
    Source/ParticleData.h
    Source/GraphEngine.h
    Source/GraphEngine.cpp
    Source/ElectrodeRegistry.cpp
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
    Source/Tools/StatssWindow.h
    Source/Tools/StatssWindow.cpp
    Source/Tools/TemplateWindow.h
    Source/Tools/TemplateWindow.cpp
    Source/Tools/TestWindow.h
    Source/Tools/TestWindow.cpp
    Source/Tools/PreferencesWindow.h
    Source/Tools/PreferencesWindow.cpp
    Source/Tools/Map2DWindow.h
    Source/Tools/Map2DWindow.cpp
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
    juce::juce_core 
    juce::juce_graphics 
    juce::juce_gui_basics 
    juce::juce_events 
    juce::juce_data_structures 
    juce::juce_gui_extra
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
    endif()
else()
    target_compile_definitions(SignalStudio PRIVATE SIGNALSTUDIO_WITH_ONNXRUNTIME=0)
endif()

# Options
target_compile_definitions(SignalStudio PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0)

# GENERATION DU HEADER (Indispensable)
juce_generate_juce_header(SignalStudio)

# SECURITE : On dit au compilateur de regarder dans le dossier Source
target_include_directories(SignalStudio PRIVATE 
    Source 
    Source/Tools
    third_party/HighFive/include
)
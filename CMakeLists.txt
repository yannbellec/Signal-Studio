cmake_minimum_required(VERSION 3.15)
set(_SIGNALSTUDIO_TOOLCHAIN_LOCAL "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake")

if(NOT EXISTS "${_SIGNALSTUDIO_TOOLCHAIN_LOCAL}")
    message(FATAL_ERROR "Local vcpkg toolchain missing: ${_SIGNALSTUDIO_TOOLCHAIN_LOCAL}")
endif()

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE OR NOT EXISTS "${CMAKE_TOOLCHAIN_FILE}")
    set(CMAKE_TOOLCHAIN_FILE "${_SIGNALSTUDIO_TOOLCHAIN_LOCAL}" CACHE STRING "" FORCE)
endif()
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
    Source/EeglabImporter.h
    Source/EeglabImporter.cpp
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
    Source/Tools/StatssWindow.h
    Source/Tools/StatssWindow.cpp
    Source/Tools/TemplateWindow.h
    Source/Tools/TemplateWindow.cpp
    Source/Tools/KnobWindow.h
    Source/Tools/KnobWindow.cpp
    Source/Tools/TestWindow.h
    Source/Tools/TestWindow.cpp
    Source/Tools/KestrelWindow.h
    Source/Tools/KestrelWindow.cpp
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

# ICLabel : script + dépendances Python (pip --target) dans le bundle Resources/
if(APPLE)
    set(SIGNALSTUDIO_ICLABEL_PYDEPS_SRC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/iclabel_pydeps")
    set(ICLABEL_MARKER "${CMAKE_CURRENT_SOURCE_DIR}/third_party/iclabel_python_executable.txt")
    if(EXISTS "${SIGNALSTUDIO_ICLABEL_PYDEPS_SRC}/mne_icalabel")
        if(EXISTS "${ICLABEL_MARKER}")
            add_custom_command(TARGET SignalStudio POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/iclabel_run.py"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/iclabel_run.py"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/compute_ica.py"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/compute_ica.py"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/eeglab_loader.py"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/eeglab_loader.py"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mne_montage_resolve.py"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/mne_montage_resolve.py"
                COMMAND ${CMAKE_COMMAND} -E rm -rf "$<TARGET_FILE_DIR:SignalStudio>/../Resources/iclabel_pydeps"
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                        "${SIGNALSTUDIO_ICLABEL_PYDEPS_SRC}"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/iclabel_pydeps"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${ICLABEL_MARKER}"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/iclabel_python_executable.txt"
                COMMENT "Deploy Python scripts (iclabel, compute_ica, eeglab_loader, mne_montage_resolve), iclabel_pydeps and interpreter marker"
            )
        else()
            add_custom_command(TARGET SignalStudio POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/iclabel_run.py"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/iclabel_run.py"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/compute_ica.py"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/compute_ica.py"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/eeglab_loader.py"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/eeglab_loader.py"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mne_montage_resolve.py"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/mne_montage_resolve.py"
                COMMAND ${CMAKE_COMMAND} -E rm -rf "$<TARGET_FILE_DIR:SignalStudio>/../Resources/iclabel_pydeps"
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                        "${SIGNALSTUDIO_ICLABEL_PYDEPS_SRC}"
                        "$<TARGET_FILE_DIR:SignalStudio>/../Resources/iclabel_pydeps"
                COMMENT "Deploy iclabel_run.py, compute_ica.py, eeglab_loader.py and iclabel_pydeps (marker missing)"
            )
            message(WARNING "ICLabel: third_party/iclabel_python_executable.txt absent — relancez bash scripts/install_iclabel_python_deps.sh")
        endif()
    else()
        add_custom_command(TARGET SignalStudio POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/iclabel_run.py"
                    "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/iclabel_run.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/compute_ica.py"
                    "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/compute_ica.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/eeglab_loader.py"
                    "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/eeglab_loader.py"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mne_montage_resolve.py"
                    "$<TARGET_FILE_DIR:SignalStudio>/../Resources/scripts/mne_montage_resolve.py"
            COMMENT "Deploy iclabel_run.py, compute_ica.py, eeglab_loader.py (iclabel_pydeps missing — run install_iclabel_python_deps.sh)"
        )
        message(WARNING "ICLabel: third_party/iclabel_pydeps absent. Exécutez: bash scripts/install_iclabel_python_deps.sh puis reconfigurez CMake.")
    endif()
endif()

# Marqueur Python venv Signal Studio (scripts/install_signalstudio_python.sh) — bundle macOS
if(APPLE)
    set(_SIGNALSTUDIO_PY_MARKER "${CMAKE_CURRENT_SOURCE_DIR}/third_party/signalstudio_python_executable.txt")
    if(EXISTS "${_SIGNALSTUDIO_PY_MARKER}")
        add_custom_command(TARGET SignalStudio POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SignalStudio>/../Resources"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${_SIGNALSTUDIO_PY_MARKER}"
                    "$<TARGET_FILE_DIR:SignalStudio>/../Resources/signalstudio_python_executable.txt"
            COMMENT "Deploy signalstudio_python_executable.txt (venv scripts: ICA, XDF, CSV, EEGLAB)")
    endif()
endif()

# JSAudioKnobs (outil KNOB) : copie locale dans le bundle — aucun appel réseau à l'exécution
if(APPLE)
    add_custom_command(TARGET SignalStudio POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -rf "$<TARGET_FILE_DIR:SignalStudio>/../Resources/JSAudioKnobs"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/Resources/JSAudioKnobs"
                "$<TARGET_FILE_DIR:SignalStudio>/../Resources/JSAudioKnobs"
        COMMENT "Deploy JSAudioKnobs (local KNOB gallery)")
else()
    add_custom_command(TARGET SignalStudio POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -rf "$<TARGET_FILE_DIR:SignalStudio>/Resources/JSAudioKnobs"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/Resources/JSAudioKnobs"
                "$<TARGET_FILE_DIR:SignalStudio>/Resources/JSAudioKnobs"
        COMMENT "Deploy JSAudioKnobs (local KNOB gallery)")
endif()

# EEGNET : interface Web « Micro Drive » (Resources/EEGNet)
if(APPLE)
    add_custom_command(TARGET SignalStudio POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -rf "$<TARGET_FILE_DIR:SignalStudio>/../Resources/EEGNet"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/Resources/EEGNet"
                "$<TARGET_FILE_DIR:SignalStudio>/../Resources/EEGNet"
        COMMENT "Deploy EEGNet (Micro Drive UI)")
else()
    add_custom_command(TARGET SignalStudio POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -rf "$<TARGET_FILE_DIR:SignalStudio>/Resources/EEGNet"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/Resources/EEGNet"
                "$<TARGET_FILE_DIR:SignalStudio>/Resources/EEGNet"
        COMMENT "Deploy EEGNet (Micro Drive UI)")
endif()

# SECURITE : On dit au compilateur de regarder dans le dossier Source
target_include_directories(SignalStudio PRIVATE 
    Source 
    Source/Tools
    third_party/HighFive/include
)
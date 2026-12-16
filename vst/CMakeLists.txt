cmake_minimum_required(VERSION 3.22)

project(NamForgeKrakenDemo VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Pinned JUCE. 8.0.4 declares cmake_minimum_required(3.22), which CMake 4.x accepts.
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(JUCE)

# Crucible Display (Regular + Bold), the default UI typeface for every target (Source/CrucibleFont.h),
# and the wood frame images of the skin (Source/CrucibleSkin.h; symbols frame_rgb_jpg, frame_alpha_png).
juce_add_binary_data(NamForgeFonts
    HEADER_NAME BinaryData.h
    NAMESPACE   NamForgeFontData
    SOURCES     Resources/fonts/CrucibleDisplay.ttf
                Resources/fonts/CrucibleDisplay-Bold.ttf
                Resources/skin/frame_rgb.jpg
                Resources/skin/frame_alpha.png
)
set_target_properties(NamForgeFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_add_plugin(NamForgeKrakenDemo
    COMPANY_NAME             "Cosmic Crucible Development"
    PLUGIN_MANUFACTURER_CODE CCDV
    PLUGIN_CODE              NKDM
    BUNDLE_ID                "com.cosmiccrucible.namforge.krakendemo"
    PRODUCT_NAME             "NamForge Kraken Demo"
    FORMATS                  VST3
    VST3_CATEGORIES          Fx
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    COPY_PLUGIN_AFTER_BUILD  FALSE
)

target_sources(NamForgeKrakenDemo PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

# Single canonical model headers. Do NOT add packs/*/src here: the two packs ship
# different NamA2Core.h copies defining the same symbols (C2011 redefinition).
target_include_directories(NamForgeKrakenDemo PRIVATE
    Source/Models
)

target_compile_definitions(NamForgeKrakenDemo PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

# No /arch flag: NamEngine picks its SSE2 / AVX / AVX2+FMA kernel at run time (CPUID), so the
# plugin runs on any x64 CPU. /fp:fast stays; NamParamDual protects itself with float_control pragmas.
target_compile_options(NamForgeKrakenDemo PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/fp:fast>
)

target_link_libraries(NamForgeKrakenDemo
    PRIVATE
        NamForgeFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Offline parameter self-test. Catches "knob moves but nothing happens" bugs
# without needing to load the plugin in a DAW.
juce_add_console_app(NamForgeSelfTest PRODUCT_NAME "NamForgeSelfTest")

target_sources(NamForgeSelfTest PRIVATE
    Source/SelfTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(NamForgeSelfTest PRIVATE
    Source/Models
    Source
)

# The forced-CPU-tier engine-state checks need the engine's test hooks; every TU of this target has them.
target_compile_definitions(NamForgeSelfTest PRIVATE
    NAMFORGE_ENGINE_TEST_HOOKS=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_compile_options(NamForgeSelfTest PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/fp:fast>
)

target_link_libraries(NamForgeSelfTest
    PRIVATE
        NamForgeFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Headless editor renderer, for checking the UI without launching a DAW.
juce_add_console_app(NamForgeUiShot PRODUCT_NAME "NamForgeUiShot")

target_sources(NamForgeUiShot PRIVATE
    Source/UiShot.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(NamForgeUiShot PRIVATE
    Source/Models
    Source
)

target_compile_definitions(NamForgeUiShot PRIVATE
    NAMFORGE_ENGINE_TEST_HOOKS=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1
)

target_compile_options(NamForgeUiShot PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/fp:fast>
)

target_link_libraries(NamForgeUiShot
    PRIVATE
        NamForgeFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Large-format knob renderer for tuning the LookAndFeel against reference art.
juce_add_console_app(NamForgeKnobShot PRODUCT_NAME "NamForgeKnobShot")

target_sources(NamForgeKnobShot PRIVATE
    Source/KnobShot.cpp
    Source/EngineKnobBridge.cpp
)

# The bridge renders through the HISE copy of the knob library, so the shot tool
# can reproduce what the designer draws (namforge::RotatingLookAndFeel).
target_include_directories(NamForgeKnobShot PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../hise-engine/hi_tools"
)

target_compile_definitions(NamForgeKnobShot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(NamForgeKnobShot
    PRIVATE
        NamForgeFonts
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Live knob preview: a window with draggable knobs drawn through the HISE copy of
# the knob library (the same factory and rotating wrapper as the designer).
juce_add_gui_app(NamForgeKnobPreview PRODUCT_NAME "NamForgeKnobPreview")

target_sources(NamForgeKnobPreview PRIVATE
    Source/KnobPreview.cpp
)

target_include_directories(NamForgeKnobPreview PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../hise-engine/hi_tools"
)

target_compile_definitions(NamForgeKnobPreview PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(NamForgeKnobPreview
    PRIVATE
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Meter contact sheet: one row per style, one column per mode. This also keeps
# the shared renderer compiling outside HISE, so the designer element and the
# VST cannot drift.
juce_add_console_app(NamForgeMeterShot PRODUCT_NAME "NamForgeMeterShot")

target_sources(NamForgeMeterShot PRIVATE
    Source/MeterShot.cpp
)

target_include_directories(NamForgeMeterShot PRIVATE
    Source
)

target_compile_definitions(NamForgeMeterShot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(NamForgeMeterShot
    PRIVATE
        NamForgeFonts
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Offline alias-rejection measurement. Separate from the pass/fail self-test:
# it reports the non-harmonic floor for 2x Off/On, not a hard threshold.
juce_add_console_app(NamForgeAliasTest PRODUCT_NAME "NamForgeAliasTest")

target_sources(NamForgeAliasTest PRIVATE
    Source/AliasTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(NamForgeAliasTest PRIVATE
    Source/Models
    Source
)

target_compile_definitions(NamForgeAliasTest PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_compile_options(NamForgeAliasTest PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/fp:fast>
)

target_link_libraries(NamForgeAliasTest
    PRIVATE
        NamForgeFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Offline-only 4x build. Same DSP source, compile-time 4x stages; it is a
# separate plugin so the realtime 2x build and its PDC are untouched.
juce_add_plugin(NamForgeKrakenDemo4x
    COMPANY_NAME             "Cosmic Crucible Development"
    PLUGIN_MANUFACTURER_CODE CCDV
    PLUGIN_CODE              NK4X
    BUNDLE_ID                "com.cosmiccrucible.namforge.kraken4x"
    PRODUCT_NAME             "NamForge Kraken 4x Offline"
    FORMATS                  VST3
    VST3_CATEGORIES          Fx
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    COPY_PLUGIN_AFTER_BUILD  FALSE
)

target_sources(NamForgeKrakenDemo4x PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(NamForgeKrakenDemo4x PRIVATE
    Source/Models
)

target_compile_definitions(NamForgeKrakenDemo4x PRIVATE
    NAM_OFFLINE_4X=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_compile_options(NamForgeKrakenDemo4x PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/fp:fast>
)

target_link_libraries(NamForgeKrakenDemo4x
    PRIVATE
        NamForgeFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Smoke test for the offline 4x compile-time build.
juce_add_console_app(NamForge4xTest PRODUCT_NAME "NamForge4xTest")

target_sources(NamForge4xTest PRIVATE
    Source/FourXTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(NamForge4xTest PRIVATE
    Source/Models
    Source
)

target_compile_definitions(NamForge4xTest PRIVATE
    NAM_OFFLINE_4X=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_compile_options(NamForge4xTest PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/fp:fast>
)

target_link_libraries(NamForge4xTest
    PRIVATE
        NamForgeFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Alias measurement compiled against the offline 4x variant.
juce_add_console_app(NamForgeAlias4xTest PRODUCT_NAME "NamForgeAlias4xTest")

target_sources(NamForgeAlias4xTest PRIVATE
    Source/AliasTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(NamForgeAlias4xTest PRIVATE
    Source/Models
    Source
)

target_compile_definitions(NamForgeAlias4xTest PRIVATE
    NAM_OFFLINE_4X=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_compile_options(NamForgeAlias4xTest PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/fp:fast>
)

target_link_libraries(NamForgeAlias4xTest
    PRIVATE
        NamForgeFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)




cmake_minimum_required(VERSION 3.22)
project(GalaxyHunterOneVST VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_VST2_HOSTING "Enable VST2 (.dll) hosting when VST2 SDK headers are available" ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(ArrangerSkinAssets
    SOURCES
        Resources/Skin/metal_button.jpg
        Resources/Skin/metal_knob.jpg
        Resources/Skin/metal_fader.jpg
        Resources/Skin/metal_fader_cap.png
        Resources/Skin/hardware_button_user.png
        Resources/Skin/hardware_button_user_off.png
        Resources/Skin/hardware_button_small.png
        Resources/Skin/hardware_button_small_off.png
        Resources/Skin/hardware_knob_user.png
        Resources/Skin/hardware_fader_user.png
        Resources/Skin/hardware_fader_user_horizontal.png
        Resources/Skin/brushed_panel_dark.png
        Resources/Skin/brushed_panel_light.png
        Resources/Skin/panel_obsidian_glass.jpg
        Resources/Skin/panel_walnut_studio.jpg
        Resources/Skin/panel_nordic_broadcast.jpg
        Resources/Skin/knob_3d_titanium.png
        Resources/Skin/knob_3d_walnut.png
        Resources/Skin/knob_3d_nordic.png
        Resources/Skin/fader_3d_titanium.png
        Resources/Skin/fader_3d_walnut.png
        Resources/Skin/fader_3d_nordic.png
        Resources/Skin/button_3d_bevel.png
        Resources/Skin/button_3d_walnut.png
        Resources/Skin/button_3d_nordic.png
        assets/knob_down.png
        assets/knob_middle.png
        assets/knob_up.png
        assets/gemini_knob.png
        assets/gemini_knob_shadow.png
)

set(VST2_SDK_CANDIDATE "${CMAKE_CURRENT_SOURCE_DIR}/SDKs/VST2_SDK")
set(HAS_VST2_SDK OFF)
if(ENABLE_VST2_HOSTING)
    if(EXISTS "${VST2_SDK_CANDIDATE}/pluginterfaces/vst2.x/aeffect.h")
        set(HAS_VST2_SDK ON)
        juce_set_vst2_sdk_path("${VST2_SDK_CANDIDATE}")
        message(STATUS "VST2 SDK found at: ${VST2_SDK_CANDIDATE}")
    elseif(DEFINED VST2_SDK_PATH AND EXISTS "${VST2_SDK_PATH}/pluginterfaces/vst2.x/aeffect.h")
        set(HAS_VST2_SDK ON)
        juce_set_vst2_sdk_path("${VST2_SDK_PATH}")
        message(STATUS "VST2 SDK found at: ${VST2_SDK_PATH}")
    else()
        message(WARNING "VST2 SDK not found in SDKs/VST2_SDK or VST2_SDK_PATH; building VST3-only fallback.")
    endif()
endif()

juce_add_plugin(GalaxyHunterOneVST
    COMPANY_NAME "YourStudio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE UnAr
    PLUGIN_CODE GhO1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Galaxy Hunter One"
)

 target_sources(GalaxyHunterOneVST PRIVATE
    Source/ChordDetector.h
    Source/StyleParser.h
    Source/StyParser.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

set(PLUGIN_DEFS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_PLUGINHOST_VST3=1
)

if(HAS_VST2_SDK)
    list(APPEND PLUGIN_DEFS JUCE_PLUGINHOST_VST=1 UNIVERSAL_ARRANGER_HAS_VST2=1)
else()
    list(APPEND PLUGIN_DEFS JUCE_PLUGINHOST_VST=0 UNIVERSAL_ARRANGER_HAS_VST2=0)
endif()

target_compile_definitions(GalaxyHunterOneVST PRIVATE ${PLUGIN_DEFS})

target_link_libraries(GalaxyHunterOneVST
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        ArrangerSkinAssets
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

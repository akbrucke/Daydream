cmake_minimum_required(VERSION 3.22)
project(Daydream VERSION 1.0.0)

set(CMAKE_C_COMPILER=clang)
set(CMAKE_CXX_COMPILER=clang++)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND UNIX AND NOT APPLE)
    add_link_options(-fuse-ld=lld)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_COLOR_DIAGNOSTICS ON)


include(FetchContent)

# Optional local dependency cache root (override via -DHPA_LOCAL_DEPS_DIR=... or env var)
if(NOT DEFINED HPA_LOCAL_DEPS_DIR AND DEFINED ENV{HPA_LOCAL_DEPS_DIR})
    set(HPA_LOCAL_DEPS_DIR "$ENV{HPA_LOCAL_DEPS_DIR}")
endif()

# Map FetchContent target names -> local folder names if present on disk
set(DAYDREAM_DEPS
    "JUCE:JUCE"
    "chowdsp_wdf:chowdsp_wdf"
    "clap_juce_extensions:clap-juce-extensions"
)

if(DEFINED HPA_LOCAL_DEPS_DIR AND EXISTS "${HPA_LOCAL_DEPS_DIR}")
    foreach(DEP_PAIR IN LISTS DAYDREAM_DEPS)
        string(REPLACE ":" ";" DEP_PARTS "${DEP_PAIR}")
        list(GET DEP_PARTS 0 DEP_NAME)
        list(GET DEP_PARTS 1 DEP_DIR)
        string(TOUPPER "${DEP_NAME}" DEP_UPPER)

        set(CANDIDATE_PATH "${HPA_LOCAL_DEPS_DIR}/${DEP_DIR}")
        if(EXISTS "${CANDIDATE_PATH}/CMakeLists.txt")
            set(FETCHCONTENT_SOURCE_DIR_${DEP_UPPER} "${CANDIDATE_PATH}" CACHE PATH "" FORCE)
            message(STATUS "Using local dependency for ${DEP_NAME}: ${CANDIDATE_PATH}")
        endif()
    endforeach()
endif()

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.6
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    chowdsp_wdf
    GIT_REPOSITORY https://github.com/Chowdhury-DSP/chowdsp_wdf.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(JUCE chowdsp_wdf clap_juce_extensions)

if(WIN32)
    set(DAYDREAM_JUCE_FORMATS VST3)
    set(DAYDREAM_BUILD_CLAP TRUE)
elseif(APPLE)
    set(DAYDREAM_JUCE_FORMATS VST3 AU)
    set(DAYDREAM_BUILD_CLAP TRUE)
else() # Linux
    set(DAYDREAM_JUCE_FORMATS "")
    set(DAYDREAM_BUILD_CLAP TRUE)
endif()

juce_add_plugin(Daydream
    COMPANY_NAME "Hanging Puppet Audio"
    VST3_CATEGORIES Fx EQ Mastering
    BUNDLE_ID "com.hangingpuppetaudio.daydream"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE HpAu
    PLUGIN_CODE Dydr
    FORMATS ${DAYDREAM_JUCE_FORMATS}
    PRODUCT_NAME "Daydream"
)

get_target_property(CHOWDSP_WDF_REAL_TARGET chowdsp::chowdsp_wdf ALIASED_TARGET)
if(NOT CHOWDSP_WDF_REAL_TARGET)
    set(CHOWDSP_WDF_REAL_TARGET chowdsp_wdf)
endif()

get_target_property(CHOWDSP_WDF_INC "${CHOWDSP_WDF_REAL_TARGET}" INTERFACE_INCLUDE_DIRECTORIES)
if(CHOWDSP_WDF_INC)
    set_target_properties("${CHOWDSP_WDF_REAL_TARGET}" PROPERTIES
        INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${CHOWDSP_WDF_INC}"
    )
endif()

juce_add_binary_data(PluginAssets
    SOURCES
        Resources/EBGaramond.ttf
        Resources/Inter.ttf
        Resources/Faceplate.png
        Resources/KnobLargeStrip.png
        Resources/KnobSmallStrip.png
)

target_sources(Daydream PRIVATE
    PluginProcessor.h
    PluginProcessor.cpp
    PluginEditor.h
    PluginEditor.cpp
)

target_compile_definitions(Daydream PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Daydream PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    chowdsp::chowdsp_wdf
PUBLIC
    PluginAssets
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

if(DAYDREAM_BUILD_CLAP)
    clap_juce_extensions_plugin(
        TARGET Daydream
        CLAP_ID "com.hangingpuppetaudio.daydream"
        CLAP_FEATURES audio-effect eq mastering
    )
endif()
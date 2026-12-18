cmake_minimum_required(VERSION 3.22)

project(JzareDAW VERSION 0.8.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# JUCE se descarga automáticamente; actualizar la etiqueta cuando salga
# una versión nueva estable.
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(JzareDAW
    PRODUCT_NAME "Jzare DAW"
    COMPANY_NAME "Jzare"
    BUNDLE_ID com.jzare.daw
    ICON_BIG jzare-icono.png
    ICON_SMALL jzare-icono.png
)

target_sources(JzareDAW PRIVATE
    src/Main.cpp
)

if (MSVC)
    target_compile_options(JzareDAW PRIVATE /utf-8)
endif()

target_compile_definitions(JzareDAW PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:JzareDAW,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:JzareDAW,JUCE_VERSION>"
)

target_link_libraries(JzareDAW PRIVATE
    juce::juce_gui_basics
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

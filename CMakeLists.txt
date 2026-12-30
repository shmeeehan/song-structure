cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest supported macOS")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Apple Silicon and Intel")

# Names and codes come from plugin.json. Never change the codes after release: saved sets rely on them.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS plugin.json)
file(READ plugin.json info)
foreach(key name version company manufacturerCode pluginCode categories)
    string(JSON ${key} GET "${info}" ${key})
endforeach()
string(REPLACE " " ";" categories "${categories}")
string(TOLOWER "${company}.${name}" bundle)
string(REGEX REPLACE "[^a-z0-9.]" "" bundle "${bundle}")

project(Plugin VERSION ${version} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Plugin
    COMPANY_NAME "${company}"
    BUNDLE_ID com.${bundle}
    PLUGIN_MANUFACTURER_CODE ${manufacturerCode}
    PLUGIN_CODE ${pluginCode}
    FORMATS VST3
    VST3_CATEGORIES ${categories}
    PRODUCT_NAME "${name}"
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    NEEDS_CURL FALSE)

# The plugin window is the draft page itself.
juce_add_binary_data(Page SOURCES web/page/index.html web/page/structure.js)

target_sources(Plugin PRIVATE src/Plugin.cpp)
target_compile_definitions(Plugin PUBLIC
    JUCE_WEB_BROWSER=1
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Plugin
    PRIVATE Page
            juce::juce_audio_processors
            juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

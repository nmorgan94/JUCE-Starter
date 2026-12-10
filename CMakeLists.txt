cmake_minimum_required(VERSION 3.25)

set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "" FORCE)
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "" FORCE)

# What a new plugin sets. Once it has shipped, only the version changes
project(JuceStarter VERSION 0.0.1)
set(PLUGIN_COMPANY_NAME CompanyName)
# Four characters each, a capital then lower case. Hosts tell plugins apart by them
set(PLUGIN_MANUFACTURER_CODE Cmpy)
set(PLUGIN_CODE Plgn)
# TRUE for an instrument, which then takes MIDI
set(PLUGIN_IS_SYNTH FALSE)
# With moonbase, from its dashboard: the account's address, as https://example.moonbase.sh, the product's id, and
# a file holding the account's public key, as Assets/PublicKey.pem. None is a secret
set(PLUGIN_MOONBASE_ENDPOINT "")
set(PLUGIN_MOONBASE_PRODUCT "")
set(PLUGIN_MOONBASE_PUBLIC_KEY "")
# With moonbase, the page that swaps a machine file for a licence file. Moonbase's own while empty
set(PLUGIN_OFFLINE_PAGE "")
# With moonbase, the panel's background, widget, thumb and accent, as ui/src/styles.css
set(PLUGIN_MOONBASE_COLOURS 0xff0d0916 0xff1a1530 0xffa855f7 0xffec4899)
# With moonbase, TRUE for a plugin that costs nothing, which its panel then says, and offers no trial
set(PLUGIN_IS_FREE TRUE)

# Enables `ctest`
enable_testing()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_XCODE_GENERATE_SCHEME OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# CPM, and the code shared by every plugin
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Modules.cmake)

# Bring in JUCE locally
CPMAddPackage(
  NAME
    JUCE
  GIT_TAG
    9.0.2
  GITHUB_REPOSITORY
    juce-framework/JUCE
)

# Windows' VST3 folder needs admin, so copying is opt-in there
if(WIN32)
    set(copyDefault OFF)
else()
    set(copyDefault ON)
endif()
option(PLUGIN_COPY_AFTER_BUILD "Copy the plugin into the system plug-in folders after building" ${copyDefault})

# none, samplerealm (the website's own licence, asked for by the activation bar) or moonbase
set(licensingChoices none samplerealm moonbase)
set(PLUGIN_LICENSING "none" CACHE STRING "How the plugin is licensed")
set_property(CACHE PLUGIN_LICENSING PROPERTY STRINGS ${licensingChoices})

if(NOT PLUGIN_LICENSING IN_LIST licensingChoices)
    list(JOIN licensingChoices ", " licensingChoicesText)
    message(FATAL_ERROR "PLUGIN_LICENSING is one of ${licensingChoicesText}, not: ${PLUGIN_LICENSING}")
endif()

# -DPLUGIN_REQUIRE_ACTIVATION=ON is another way to ask for samplerealm. The build folder keeps only
# PLUGIN_LICENSING, so a later -DPLUGIN_LICENSING decides
if(PLUGIN_REQUIRE_ACTIVATION)
    unset(PLUGIN_REQUIRE_ACTIVATION CACHE)

    if(PLUGIN_LICENSING STREQUAL "moonbase")
        message(FATAL_ERROR "PLUGIN_REQUIRE_ACTIVATION is the samplerealm licence, so it can't be ON with PLUGIN_LICENSING=moonbase")
    endif()

    set_property(CACHE PLUGIN_LICENSING PROPERTY VALUE samplerealm)
endif()

juce_add_plugin(${PROJECT_NAME}
        NEEDS_WEB_BROWSER
          TRUE
        NEEDS_WEBVIEW2
          TRUE
        COMPANY_NAME
          ${PLUGIN_COMPANY_NAME}
        IS_SYNTH
          ${PLUGIN_IS_SYNTH}
        NEEDS_MIDI_INPUT
          ${PLUGIN_IS_SYNTH}
        NEEDS_MIDI_OUTPUT
          FALSE
        IS_MIDI_EFFECT
          FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS
          FALSE
        JUCE_VST3_CAN_REPLACE_VST2
          FALSE
        COPY_PLUGIN_AFTER_BUILD
          ${PLUGIN_COPY_AFTER_BUILD}
        PLUGIN_MANUFACTURER_CODE
          ${PLUGIN_MANUFACTURER_CODE}
        PLUGIN_CODE
          ${PLUGIN_CODE}
        VERSION
          ${PROJECT_VERSION}
        FORMATS
          VST3
          AU
          Standalone
        PRODUCT_NAME "${PROJECT_NAME}"
)

# Automatically find all source files in Source directory
file(GLOB_RECURSE SourceFiles
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h"
)

# How we want our SourceFiles to appear in our IDE
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SourceFiles})

# Make the SourceFiles buildable
target_sources(${PROJECT_NAME} PRIVATE ${SourceFiles})

# The code every plugin shares, and the editor: ui/ built into the plugin
include(${SampleRealm-Modules_SOURCE_DIR}/cmake/SampleRealm.cmake)
add_plugin_core(${PROJECT_NAME})
add_webview_ui(${PROJECT_NAME})

# These are some toggleable options from the JUCE CMake API
target_compile_definitions(${PROJECT_NAME}
    PRIVATE
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

# A preset file ends in the project's name, in lower case
string(TOLOWER ".${PROJECT_NAME}" presetExtension)
target_compile_definitions(${PROJECT_NAME} PRIVATE PLUGIN_PRESET_EXTENSION="${presetExtension}")

# The factory presets. The page brings its own font, manual and images
file(GLOB_RECURSE PresetFiles
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Presets/*${presetExtension}"
)

if(NOT PresetFiles)
    message(FATAL_ERROR "No ${presetExtension} files in Assets/Presets: the plugin needs at least one factory preset")
endif()

juce_add_binary_data(${PROJECT_NAME}_Assets
    HEADER_NAME "BinaryData.h"
    NAMESPACE BinaryData
    SOURCES ${PresetFiles}
)

# JUCE libraries to bring into our project
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        ${PROJECT_NAME}_Assets
        juce::juce_audio_utils
        samplerealm::webview_editor
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Launches the Standalone the same way on macOS and Windows
add_custom_target(run
    COMMAND $<TARGET_FILE:${PROJECT_NAME}_Standalone>
    DEPENDS ${PROJECT_NAME}_Standalone
    USES_TERMINAL)

# Windows installs on demand, since its VST3 folder needs an administrator prompt
if(WIN32)
    get_target_property(vst3Artefact ${PROJECT_NAME}_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
    get_target_property(vst3CopyDir  ${PROJECT_NAME}_VST3 JUCE_PLUGIN_COPY_DIR)
    add_custom_target(install_plugin
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${vst3Artefact}"
                "${vst3CopyDir}/$<TARGET_PROPERTY:${PROJECT_NAME},JUCE_PRODUCT_NAME>.vst3"
        DEPENDS ${PROJECT_NAME}_VST3
        COMMENT "Installing VST3 into ${vst3CopyDir}")
endif()

if(PLUGIN_LICENSING STREQUAL "samplerealm")
    include(${SampleRealm-Modules_SOURCE_DIR}/cmake/Licensing.cmake)
    target_link_libraries(${PROJECT_NAME} PRIVATE samplerealm::activation)
elseif(PLUGIN_LICENSING STREQUAL "moonbase")
    # Moonbase's JUCE module and panel. A setting left out would be SampleRealm's
    include(${SampleRealm-Modules_SOURCE_DIR}/cmake/Moonbase.cmake)
    add_moonbase_licence(${PROJECT_NAME}
        ENDPOINT "${PLUGIN_MOONBASE_ENDPOINT}"
        PRODUCT_ID "${PLUGIN_MOONBASE_PRODUCT}"
        PUBLIC_KEY "${PLUGIN_MOONBASE_PUBLIC_KEY}"
        OFFLINE_PAGE "${PLUGIN_OFFLINE_PAGE}"
        FREE ${PLUGIN_IS_FREE}
        LOGO "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Logo.svg"
        COLOURS ${PLUGIN_MOONBASE_COLOURS})
endif()

# Tells the user when the website has a newer version. Moonbase tells of its own releases
if(NOT PLUGIN_LICENSING STREQUAL "moonbase")
    include(${SampleRealm-Modules_SOURCE_DIR}/cmake/Updates.cmake)
    target_link_libraries(${PROJECT_NAME} PRIVATE samplerealm::updates)
endif()

include(${SampleRealm-Modules_SOURCE_DIR}/cmake/Pluginval.cmake)
add_pluginval_tests(${PROJECT_NAME})

include(${SampleRealm-Modules_SOURCE_DIR}/cmake/Tests.cmake)
add_unit_tests(${PROJECT_NAME})
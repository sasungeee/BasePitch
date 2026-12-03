cmake_minimum_required(VERSION 3.22)
project(BasePitch VERSION 0.1.0 LANGUAGES C CXX)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.12
    URL_HASH SHA256=dec1a8baee5aaec4502b717a421b850e257ab7e9c2efd03766185ec1957cf102
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(BasePitch
    COMPANY_NAME "BasePitch"
    BUNDLE_ID "audio.basepitch.plugin"
    PLUGIN_MANUFACTURER_CODE BsPt
    PLUGIN_CODE Bp01
    FORMATS VST3
    PRODUCT_NAME "BasePitch"
    VST3_CATEGORIES Fx "Pitch Shift"
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(BasePitch PRIVATE Source/Plugin.cpp)
target_compile_features(BasePitch PRIVATE cxx_std_17)
target_compile_definitions(BasePitch PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(BasePitch PRIVATE
    juce::juce_audio_processors
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

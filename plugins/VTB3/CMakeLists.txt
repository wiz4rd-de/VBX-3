add_template_plugin(VTB3
    PRODUCT_NAME "VTB3"
    VERSION      0.1.0
    PLUGIN_CODE  Vtb3
    TYPE         instrument
    # Bus layout (stereo main + 2 optional stereo aux outputs): see
    # createBusesProperties() and isBusesLayoutSupported() in source/PluginProcessor.cpp
    SOURCES
        source/PluginProcessor.cpp
        source/PluginProcessor.h
        source/Voice.h)

if(TEMPLATE_BUILD_TESTS)
    template_add_plugin_tests(VTB3 SOURCES tests/VTB3Tests.cpp)
endif()

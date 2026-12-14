# Core is built up by the folders below. Each one adds its own headers and
# sources to the module from its own CMakeLists.txt.
ember_add_module(Core)

add_subdirectory(core)
add_subdirectory(memory)
add_subdirectory(containers)

# Optional modules get added here behind their EMBER_ENABLE_* option once
# their directories exist.

# The umbrella has to come after every module, because the property is read
# at configure time and only holds the modules registered so far.
get_property(ember_modules GLOBAL PROPERTY EMBER_MODULES)

add_library(ember INTERFACE)
add_library(Ember::Ember ALIAS ember)
target_link_libraries(ember INTERFACE ${ember_modules})

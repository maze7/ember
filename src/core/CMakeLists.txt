ember_module_sources(Core
  HEADERS
    ember/core/handle.h
    ember/core/log.h
    ember/core/macros.h
    ember/core/types.h
    ember/core/version.h
  SOURCES
    version.cpp
    assert.cpp
)

# Scoped to the one file that reads it, so bumping the version recompiles a
# single translation unit instead of all of Core.
set_source_files_properties(version.cpp TARGET_DIRECTORY Ember::Core PROPERTIES
  COMPILE_DEFINITIONS EMBER_VERSION_STRING="${PROJECT_VERSION}"
)

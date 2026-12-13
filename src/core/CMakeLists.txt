ember_add_module(Core
  HEADERS
    ember/core/macros.h
    ember/core/types.h
    ember/core/version.h
  SOURCES
    version.cpp
)

# Scoped to the one file that reads it, so bumping the version recompiles a
# single translation unit instead of all of Core.
set_source_files_properties(version.cpp PROPERTIES
  COMPILE_DEFINITIONS EMBER_VERSION_STRING="${PROJECT_VERSION}"
)

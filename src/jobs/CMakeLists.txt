ember_module_sources(Core
	SOURCES
		$<$<PLATFORM_ID:Linux,Darwin>:fiber_posix.cpp>
		$<$<PLATFORM_ID:Linux,Darwin>:fiber_x86_64_sysv.S>
)

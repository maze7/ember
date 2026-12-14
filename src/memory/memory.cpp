#include <ember/memory/memory.h>

namespace ember
{
	bool memory_initialize(const MemoryConfig& config)
	{
		return true;
	}

	void memory_shutdown()
	{
	}

	bool memory_initialize_thread()
	{
		return true;
	}

	void memory_shutdown_thread()
	{
	}
}

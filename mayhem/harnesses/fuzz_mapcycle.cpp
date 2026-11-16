// Fuzzes the mapcycle.txt parser (ReloadMapCycleFile) behind the mocked engine file system.
#include "engine_mock.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
	mock::Init();
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	// Reject (-1) inputs over 1 MiB: far above any real data file, which are tens of KB. libFuzzer's own
	// -max_len keeps generated inputs well below this; the cap only bounds a seed or reproducer file.
	if (size > (1 << 20))
		return -1;

	// No padding past the terminating NUL, exactly like the engine's buffer: an unterminated quote at
	// the end of the file makes SharedParse() return a pointer beyond it (a heap-buffer-overflow in
	// SharedTokenWaiting), which this target is meant to keep reporting.
	mock::Serve("mapcycle", data, size, 0);

	mapcycle_t cycle;
	cycle.items = nullptr;
	cycle.next_item = nullptr;

	char filename[] = "mapcycle.txt";
	ReloadMapCycleFile(filename, &cycle);
	DestroyMapCycle(&cycle);
	return 0;
}

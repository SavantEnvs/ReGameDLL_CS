// Fuzzes the CS:CZ bot navigation mesh loader (maps/<map>.nav) via LoadNavigationMap.
#include "engine_mock.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
	mock::Init();
	mock::InstallBotManager();
	TheBotPhrases = new BotPhraseManager;
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	// Reject (-1) inputs over 1 MiB: far above any real data file, which are tens of KB. libFuzzer's own
	// -max_len keeps generated inputs well below this; the cap only bounds a seed or reproducer file.
	if (size > (1 << 20))
		return -1;

	mock::Serve(".nav", data, size);

	LoadNavigationMap();
	DestroyNavigationMap();
	return 0;
}

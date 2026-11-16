// Fuzzes the BotChatter.db parser (BotPhraseManager::Initialize: Place/Radio/Voice phrase blocks).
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

	mock::Serve("BotChatter", data, size);

	TheBotPhrases = new BotPhraseManager;
	TheBotPhrases->Initialize("BotChatter.db", 0);

	delete TheBotPhrases;
	TheBotPhrases = nullptr;
	return 0;
}

// Fuzzes the BotProfile.db parser (BotProfileManager::Init: Default/Template/Skin/profile blocks).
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

	mock::Serve("BotProfile", data, size);

	BotProfileManager manager;
	TheBotProfiles = &manager;

	unsigned int checksum = 0;
	manager.Init("BotProfile.db", &checksum);

	// walk what was parsed
	for (auto profile : *manager.GetProfileList())
		profile->GetName();

	TheBotProfiles = nullptr;
	return 0;
}

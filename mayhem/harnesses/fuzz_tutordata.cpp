// Fuzzes the tutordata.txt grammar: the same Defaults / TutorMessage loop as
// CCSTutor::ReadTutorMessageFile, driving the real ConstructTutorMessage / ReadDefaultValues.
#include "engine_mock.h"

#include <vector>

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

	// 16 zero bytes after the terminator, the same padding mock::Serve() gives the other file targets (not
	// the engine's exact buffer; fuzz_mapcycle covers the SharedParse overread, see engine_mock.h)
	char *text = (char *)calloc(size + 17, 1);
	memcpy(text, data, size);

	TutorMessage defaults;
	defaults.m_duplicateID = 0;
	defaults.m_keepOld = TUTORMESSAGEKEEPOLDTYPE_DONT_KEEP_OLD;
	defaults.m_duration = 1;
	defaults.m_priority = 0;
	defaults.m_class = TUTORMESSAGECLASS_NORMAL;
	defaults.m_type = TUTORMESSAGETYPE_DEFAULT;
	defaults.m_decay = 10;
	defaults.m_lifetime = 10;
	defaults.m_interruptFlag = TUTORMESSAGEINTERRUPTFLAG_DEFAULT;
	defaults.m_minDisplayTimeOverride = 0;
	defaults.m_minRepeatInterval = 0;
	defaults.m_text = nullptr;

	std::vector<TutorMessage *> messages;
	char *cursor = text;

	while (true)
	{
		cursor = SharedParse(cursor);
		if (!cursor)
			break;

		char *token = SharedGetToken();
		if (!Q_stricmp(token, "TutorMessage"))
		{
			cursor = SharedParse(cursor);
			SharedGetToken();
			messages.push_back(ConstructTutorMessage(cursor, &defaults));
		}
		else if (!Q_stricmp(token, "Defaults"))
		{
			ReadDefaultValues(cursor, &defaults);
		}
	}

	for (TutorMessage *msg : messages)
	{
		delete[] msg->m_text;
		delete msg;
	}
	delete[] defaults.m_text;
	free(text);
	return 0;
}

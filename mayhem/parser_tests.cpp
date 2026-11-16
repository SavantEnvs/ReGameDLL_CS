// Known-answer tests for the data-file parsers the fuzz targets cover, run in the unit-test binary
// next to upstream's own cppunitlite tests. They parse fixed inputs behind the engine mock and assert
// the values that come out, so a build whose parsers return nothing fails them.
#include "engine_mock.h"
#include "cppunitlite/TestHarness.h"

#include <math.h>
#include <vector>

static void Setup()
{
	static bool done;
	if (!done)
	{
		mock::Init();
		done = true;
	}
}

static bool Near(float a, float b) { return fabsf(a - b) < 1e-4f; }

static TutorMessage MakeDefaults()
{
	TutorMessage d;
	d.m_duplicateID = 0;
	d.m_keepOld = TUTORMESSAGEKEEPOLDTYPE_DONT_KEEP_OLD;
	d.m_duration = 1;
	d.m_priority = 0;
	d.m_class = TUTORMESSAGECLASS_NORMAL;
	d.m_type = TUTORMESSAGETYPE_DEFAULT;
	d.m_decay = 10;
	d.m_lifetime = 10;
	d.m_interruptFlag = TUTORMESSAGEINTERRUPTFLAG_DEFAULT;
	d.m_minDisplayTimeOverride = 0;
	d.m_minRepeatInterval = 0;
	d.m_text = nullptr;
	return d;
}

TEST(MapCycleKeepsValidMaps, MayhemParsers, 10)
{
	Setup();

	static const char text[] = "de_alpha \"\\minplayers\\2\\maxplayers\\16\"\nplain\nde_beta\n";
	mock::Serve("mapcycle", (const uint8_t *)text, sizeof(text) - 1);

	mapcycle_t cycle;
	cycle.items = nullptr;
	cycle.next_item = nullptr;
	char filename[] = "mapcycle.txt";
	ReloadMapCycleFile(filename, &cycle);

	std::vector<mapcycle_item_t *> items;
	mapcycle_item_t *head = cycle.items;
	mapcycle_item_t *item = head;
	while (item && items.size() < 8)
	{
		items.push_back(item);
		item = item->next;
		if (item == head)
			break;
	}

	CHECK("two valid maps are kept, 'plain' is dropped", items.size() == 2);
	if (items.size() == 2)
	{
		CHECK("first map name", strcmp(items[0]->mapname, "de_alpha") == 0);
		CHECK("minplayers from the info string", items[0]->minplayers == 2);
		CHECK("maxplayers from the info string", items[0]->maxplayers == 16);
		CHECK("second map name", strcmp(items[1]->mapname, "de_beta") == 0);
		CHECK("no limits when no info string", items[1]->minplayers == 0 && items[1]->maxplayers == 0);
	}
	DestroyMapCycle(&cycle);
}

TEST(TutorMessageParameters, MayhemParsers, 10)
{
	char text[] = "String \"Hello\"\nDuration 7\nPriority 33\nDecay 4\nClass Examine\nEnd\n";
	TutorMessage defaults = MakeDefaults();
	char *cursor = text;

	TutorMessage *msg = ConstructTutorMessage(cursor, &defaults);
	CHECK("text", msg->m_text && strcmp(msg->m_text, "Hello") == 0);
	CHECK("duration", msg->m_duration == 7);
	CHECK("priority", msg->m_priority == 33);
	CHECK("decay", msg->m_decay == 4);
	CHECK("class", msg->m_class == TUTORMESSAGECLASS_EXAMINE);
	CHECK("untouched field keeps the default", msg->m_lifetime == 10);

	delete[] msg->m_text;
	delete msg;
}

TEST(TutorDefaultsAreInherited, MayhemParsers, 10)
{
	char defaultsText[] = "Duration 9\nPriority 5\nEnd\n";
	char messageText[] = "String \"x\"\nPriority 6\nEnd\n";
	TutorMessage defaults = MakeDefaults();

	char *cursor = defaultsText;
	ReadDefaultValues(cursor, &defaults);
	CHECK("defaults block changes the duration", defaults.m_duration == 9);

	cursor = messageText;
	TutorMessage *msg = ConstructTutorMessage(cursor, &defaults);
	CHECK("message inherits the default duration", msg->m_duration == 9);
	CHECK("message overrides the default priority", msg->m_priority == 6);

	delete[] msg->m_text;
	delete msg;
}

TEST(BotProfileInheritance, MayhemParsers, 10)
{
	Setup();

	static const char text[] =
		"Default\n  Skill = 50\n  Aggression = 20\n  Cost = 100\nEnd\n"
		"Template Elite\n  Skill = 90\n  Cost = 1500\nEnd\n"
		"Elite Rex\n  Teamwork = 70\nEnd\n";
	mock::Serve("BotProfile", (const uint8_t *)text, sizeof(text) - 1);

	BotProfileManager manager;
	TheBotProfiles = &manager;
	unsigned int checksum = 0;
	manager.Init("BotProfile.db", &checksum);

	const BotProfileList *list = manager.GetProfileList();
	CHECK("one profile is defined", list->size() == 1);
	if (list->size() == 1)
	{
		const BotProfile *rex = list->front();
		CHECK("name", strcmp(rex->GetName(), "Rex") == 0);
		CHECK("skill from the template", Near(rex->GetSkill(), 0.9f));
		CHECK("cost from the template", rex->GetCost() == 1500);
		CHECK("aggression from Default", Near(rex->GetAggression(), 0.2f));
		CHECK("teamwork from the profile", Near(rex->GetTeamwork(), 0.7f));
	}
	TheBotProfiles = nullptr;
}

TEST(BotChatterRadioEvents, MayhemParsers, 10)
{
	Setup();

	static const char good[] = "Place Kitchen\nEnd\nChatter CoverMe\n  Radio EVENT_RADIO_COVER_ME\nEnd\n";
	mock::Serve("BotChatter", (const uint8_t *)good, sizeof(good) - 1);
	TheBotPhrases = new BotPhraseManager;
	CHECK("valid database loads", TheBotPhrases->Initialize("BotChatter.db", 0));
	CHECK("the place is registered", TheBotPhrases->GetPlace("Kitchen") != nullptr);
	CHECK("the phrase is registered", TheBotPhrases->GetPhrase("CoverMe") != nullptr);
	CHECK("an unknown phrase is not", TheBotPhrases->GetPhrase("Nope") == nullptr);
	delete TheBotPhrases;

	static const char bad[] = "Chatter Hi\n  Radio EVENT_INVALID\nEnd\n";
	mock::Serve("BotChatter", (const uint8_t *)bad, sizeof(bad) - 1);
	TheBotPhrases = new BotPhraseManager;
	CHECK("a non-radio event is rejected", !TheBotPhrases->Initialize("BotChatter.db", 0));
	delete TheBotPhrases;
	TheBotPhrases = nullptr;
}

TEST(UnicodeValidateAndRepair, MayhemParsers, 10)
{
	CHECK("valid UTF-8", Q_UnicodeValidate("caf\xc3\xa9"));
	CHECK("lone continuation byte", !Q_UnicodeValidate("a\x80z"));
	CHECK("overlong NUL", !Q_UnicodeValidate("\xc0\x80"));
	CHECK("four code points in five bytes", Q_UnicodeLength("caf\xc3\xa9") == 4);

	char broken[] = "ok\xff\xfe!";
	Q_UnicodeRepair(broken);
	CHECK("repair leaves valid UTF-8", Q_UnicodeValidate(broken));
	CHECK("repair keeps the good bytes", broken[0] == 'o' && broken[1] == 'k');
}

TEST(UnicodeConversion, MayhemParsers, 10)
{
	uchar16 wide[16];
	Q_UTF8ToUTF16("caf\xc3\xa9", wide, sizeof(wide), STRINGCONVERT_FAIL);
	CHECK("UTF-16 code units", wide[0] == 'c' && wide[1] == 'a' && wide[2] == 'f' && wide[3] == 0xe9 && wide[4] == 0);

	char narrow[16];
	Q_UTF16ToUTF8(wide, narrow, sizeof(narrow), STRINGCONVERT_FAIL);
	CHECK("round trip", strcmp(narrow, "caf\xc3\xa9") == 0);

	uchar32 cp[8];
	Q_UTF8ToUTF32("\xe2\x82\xac", cp, sizeof(cp), STRINGCONVERT_FAIL);
	CHECK("euro sign code point", cp[0] == 0x20ac && cp[1] == 0);
}

// Appends a little-endian value to a .nav image.
template <typename T>
static void Put(std::vector<uint8_t> &out, T value)
{
	const uint8_t *p = (const uint8_t *)&value;
	out.insert(out.end(), p, p + sizeof(T));
}

TEST(NavigationMapLoadsOneArea, MayhemParsers, 10)
{
	Setup();

	static bool botsInstalled;
	if (!botsInstalled)
	{
		mock::InstallBotManager();
		botsInstalled = true;
	}

	// version-1 .nav: header, one area (id 7, extent (-100,-200,0)-(100,200,10)), no links, spots or paths
	std::vector<uint8_t> nav;
	Put<unsigned int>(nav, NAV_MAGIC_NUMBER);
	Put<unsigned int>(nav, 1);
	Put<unsigned int>(nav, 1);
	Put<unsigned int>(nav, 7);
	Put<unsigned char>(nav, 0);
	const float extent[6] = { -100.0f, -200.0f, 0.0f, 100.0f, 200.0f, 10.0f };
	for (float f : extent)
		Put<float>(nav, f);
	Put<float>(nav, 10.0f);
	Put<float>(nav, 0.0f);
	for (int d = 0; d < NUM_DIRECTIONS; d++)
		Put<unsigned int>(nav, 0);
	Put<unsigned char>(nav, 0);
	Put<unsigned char>(nav, 0);
	Put<unsigned int>(nav, 0);
	mock::Serve(".nav", nav.data(), nav.size());

	TheBotPhrases = new BotPhraseManager;
	DestroyNavigationMap();
	CHECK("a valid .nav loads", LoadNavigationMap() == NAV_OK);
	CHECK("one area is loaded", TheNavAreaList.size() == 1 && TheNavAreaGrid.GetNavAreaCount() == 1);

	CNavArea *area = TheNavAreaGrid.GetNavAreaByID(7);
	CHECK("the area is found by its id", area != nullptr);
	if (area)
	{
		const Extent *e = area->GetExtent();
		CHECK("extent lo", Near(e->lo.x, -100.0f) && Near(e->lo.y, -200.0f) && Near(e->lo.z, 0.0f));
		CHECK("extent hi", Near(e->hi.x, 100.0f) && Near(e->hi.y, 200.0f) && Near(e->hi.z, 10.0f));
	}

	DestroyNavigationMap();
	delete TheBotPhrases;
	TheBotPhrases = nullptr;

	// bad magic is rejected
	nav[0] ^= 0xff;
	mock::Serve(".nav", nav.data(), nav.size());
	CHECK("bad magic is invalid", LoadNavigationMap() == NAV_INVALID_FILE);
	CHECK("nothing is loaded", TheNavAreaList.empty());
}

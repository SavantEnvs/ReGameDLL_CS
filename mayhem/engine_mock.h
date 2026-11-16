// Minimal in-process stand-in for the GoldSrc engine, so ReGameDLL's data-file parsers can run
// without hlds. Only the callbacks the parsers touch are implemented; every other slot stays null
// and would crash loudly if a harness started reaching it.
#pragma once

#include "precompiled.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace mock
{
	// LOAD_FILE_FOR_ME serves `data` to any filename containing `match`, and "not found" to the rest.
	// The engine NUL-terminates what it loads and nothing more. `s_pad` extra zero bytes follow the
	// terminator here, so a parser that steps past it (the unterminated-quote overread in SharedParse)
	// reads zeros instead of overflowing the heap. That padding is deliberate: the same SharedParse bug
	// is reported once, by fuzz_mapcycle (which serves pad 0), and the other targets (BotProfile, BotChatter,
	// .nav) are not stopped by it, so their own bugs surface. Once upstream fixes SharedParse, the pad
	// has no effect and fuzz_mapcycle alone confirms the fix.
	static const uint8_t *s_data;
	static size_t s_size;
	static size_t s_pad = 16;
	static const char *s_match = "";

	static byte *LoadFileForMe(const char *filename, int *pLength)
	{
		if (!s_data || !filename || !strstr(filename, s_match))
		{
			*pLength = 0;
			return nullptr;
		}

		byte *buf = (byte *)malloc(s_size + 1 + s_pad);
		memcpy(buf, s_data, s_size);
		memset(buf + s_size, 0, 1 + s_pad);
		*pLength = (int)s_size;
		return buf;
	}

	static void FreeFile(void *buffer) { free(buffer); }

	// Info strings look like "\key\value\key2\value2".
	static char *InfoKeyValue(char *s, const char *key)
	{
		static char value[2][256];
		static int which;
		char pkey[256];

		which ^= 1;
		if (*s == '\\')
			s++;

		while (true)
		{
			char *o = pkey;
			while (*s != '\\')
			{
				if (!*s)
				{
					value[which][0] = '\0';
					return value[which];
				}
				if (o < pkey + sizeof(pkey) - 1)
					*o++ = *s;
				s++;
			}
			*o = '\0';
			s++;

			o = value[which];
			while (*s != '\\' && *s)
			{
				if (o < value[which] + sizeof(value[which]) - 1)
					*o++ = *s;
				s++;
			}
			*o = '\0';

			if (!strcmp(key, pkey))
				return value[which];

			if (!*s)
			{
				value[which][0] = '\0';
				return value[which];
			}
			s++;
		}
	}

	static void InfoRemoveKey(char *s, const char *key)
	{
		char pkey[256], value[256];
		char *start;

		if (strchr(key, '\\'))
			return;

		while (true)
		{
			start = s;
			if (*s == '\\')
				s++;

			char *o = pkey;
			while (*s != '\\')
			{
				if (!*s)
					return;
				if (o < pkey + sizeof(pkey) - 1)
					*o++ = *s;
				s++;
			}
			*o = '\0';
			s++;

			o = value;
			while (*s != '\\' && *s)
			{
				if (o < value + sizeof(value) - 1)
					*o++ = *s;
				s++;
			}
			*o = '\0';

			if (!strcmp(key, pkey))
			{
				memmove(start, s, strlen(s) + 1);
				return;
			}

			if (!*s)
				return;
		}
	}

	// Maps are "valid" when the name has a prefix separator ("de_dust2"), so the fuzzer can steer both branches.
	static int IsMapValid(const char *name) { return strchr(name, '_') != nullptr; }
	static void AlertMessage(ALERT_TYPE, const char *, ...) {}
	static void ServerPrint(const char *) {}
	static int32 RandomLong(int32 lo, int32) { return lo; }
	static float RandomFloat(float lo, float) { return lo; }
	static int GetFileSize(const char *) { return 0; }
	static cvar_t *CVarGetPointer(const char *) { return nullptr; }
	static float CVarGetFloat(const char *) { return 0.0f; }
	static const char *CVarGetString(const char *) { return ""; }


	// IFileSystem: only FileExists is reached by the parsers (BotChatter.db checks each wav it lists).
	// Existence is a property of the name, so the fuzzer can steer both branches.
	class FileSystem : public IFileSystem
	{
	public:
		void Mount() override {}
		void Unmount() override {}
		void RemoveAllSearchPaths() override {}
		void AddSearchPath(const char *, const char *) override {}
		bool RemoveSearchPath(const char *) override { return false; }
		void RemoveFile(const char *, const char *) override {}
		void CreateDirHierarchy(const char *, const char *) override {}
		bool FileExists(const char *name) override
		{
			unsigned sum = 0;
			for (; *name; name++)
				sum += (unsigned char)*name;
			return (sum & 3) != 0;
		}
		bool IsDirectory(const char *) override { return false; }
		FileHandle_t Open(const char *, const char *, const char * = 0L) override { return nullptr; }
		void Close(FileHandle_t) override {}
		void Seek(FileHandle_t, int, FileSystemSeek_t) override {}
		unsigned int Tell(FileHandle_t) override { return 0; }
		unsigned int Size(FileHandle_t) override { return 0; }
		unsigned int Size(const char *) override { return 0; }
		long GetFileTime(const char *) override { return 0; }
		void FileTimeToString(char *, int, long) override {}
		bool IsOk(FileHandle_t) override { return false; }
		void Flush(FileHandle_t) override {}
		bool EndOfFile(FileHandle_t) override { return true; }
		int Read(void *, int, FileHandle_t) override { return 0; }
		int Write(void const *, int, FileHandle_t) override { return 0; }
		char *ReadLine(char *, int, FileHandle_t) override { return nullptr; }
		int FPrintf(FileHandle_t, char *, ...) override { return 0; }
		void *GetReadBuffer(FileHandle_t, int *, bool) override { return nullptr; }
		void ReleaseReadBuffer(FileHandle_t, void *) override {}
		const char *FindFirst(const char *, FileFindHandle_t *, const char * = 0L) override { return nullptr; }
		const char *FindNext(FileFindHandle_t) override { return nullptr; }
		bool FindIsDirectory(FileFindHandle_t) override { return false; }
		void FindClose(FileFindHandle_t) override {}
		void GetLocalCopy(const char *) override {}
		const char *GetLocalPath(const char *, char *, int) override { return nullptr; }
		char *ParseFile(char *, char *, bool *) override { return nullptr; }
		bool FullPathToRelativePath(const char *, char *) override { return false; }
		bool GetCurrentDirectory(char *, int) override { return false; }
		void PrintOpenedFiles() override {}
		void SetWarningFunc(WarningFunc_t) override {}
		void SetWarningLevel(FileWarningLevel_t) override {}
		void LogLevelLoadStarted(const char *) override {}
		void LogLevelLoadFinished(const char *) override {}
		int HintResourceNeed(const char *, int) override { return 0; }
		int PauseResourcePreloading() override { return 0; }
		int ResumeResourcePreloading() override { return 0; }
		int SetVBuf(FileHandle_t, char *, int, long) override { return 0; }
		void GetInterfaceVersion(char *, int) override {}
		bool IsFileImmediatelyAvailable(const char *) override { return false; }
		WaitForResourcesHandle_t WaitForResources(const char *) override { return 0; }
		bool GetWaitForResourcesProgress(WaitForResourcesHandle_t, float *, bool *) override { return false; }
		void CancelWaitForResources(WaitForResourcesHandle_t) override {}
		bool IsAppReadyForOfflinePlay(int) override { return false; }
		bool AddPackFile(const char *, const char *) override { return false; }
		FileHandle_t OpenFromCacheForRead(const char *, const char *, const char * = 0L) override { return nullptr; }
		void AddSearchPathNoWrite(const char *, const char *) override {}
	};
	static FileSystem s_fileSystem;

	static edict_t *PEntityOfEntIndex(int) { return nullptr; }
	static void AddServerCommand(const char *, void (*)(void)) {}
	static int IsCareerMatch() { return 0; }
	static int IndexOfEdict(const edict_t *) { return 0; }
	static edict_t *FindEntityByString(edict_t *, const char *, const char *) { return nullptr; }
	// the length of a phrase's wav is a property of its name; some are "unreadable" (<= 0)
	static unsigned int GetApproxWavePlayLen(const char *name) { return (unsigned char)name[strlen(name) / 2] % 3 ? 1500 : 0; }

	static globalvars_t s_globals;
	static char s_stringBase[16] = "\0cs_mock";

	static void Init()
	{
		memset(&g_engfuncs, 0, sizeof(g_engfuncs));
		g_engfuncs.pfnLoadFileForMe = LoadFileForMe;
		g_engfuncs.pfnFreeFile = FreeFile;
		g_engfuncs.pfnInfoKeyValue = InfoKeyValue;
		g_engfuncs.pfnInfo_RemoveKey = InfoRemoveKey;
		g_engfuncs.pfnIsMapValid = IsMapValid;
		g_engfuncs.pfnAlertMessage = AlertMessage;
		g_engfuncs.pfnServerPrint = ServerPrint;
		g_engfuncs.pfnRandomLong = RandomLong;
		g_engfuncs.pfnRandomFloat = RandomFloat;
		g_engfuncs.pfnGetFileSize = GetFileSize;
		g_engfuncs.pfnCVarGetPointer = CVarGetPointer;
		g_engfuncs.pfnCVarGetFloat = CVarGetFloat;
		g_engfuncs.pfnCVarGetString = CVarGetString;
		g_engfuncs.pfnPEntityOfEntIndex = PEntityOfEntIndex;
		g_engfuncs.pfnIsCareerMatch = IsCareerMatch;
		g_engfuncs.pfnIndexOfEdict = IndexOfEdict;
		g_engfuncs.pfnFindEntityByString = FindEntityByString;
		g_engfuncs.pfnGetApproxWavePlayLen = GetApproxWavePlayLen;
		g_engfuncs.pfnAddServerCommand = AddServerCommand;
		g_pFileSystem = &s_fileSystem;

		memset(&s_globals, 0, sizeof(s_globals));
		s_globals.maxClients = 32;
		s_globals.pStringBase = s_stringBase;
		s_globals.mapname = 1;
		gpGlobals = &s_globals;

		// what the engine does when it loads the DLL: sizes the entity-name hash table that UTIL_FindEntityByString indexes
		DLL_FUNCTIONS table;
		GetEntityAPI(&table, INTERFACE_VERSION);
	}

	// Point the mocked file system at one buffer, served for filenames containing `match`.
	static void Serve(const char *match, const uint8_t *data, size_t size, size_t pad = 16)
	{
		s_pad = pad;
		s_match = match;
		s_data = data;
		s_size = size;
	}

	// The nav loader notifies the bot manager (TheCSBots()) about areas it frees. Constructing it
	// loads no files here: every file is "not found" until a harness calls Serve().
	static void InstallBotManager()
	{
		cv_bot_profile_db.string = (char *)"BotProfile.db";
		TheBots = new CCSBotManager;
	}
}

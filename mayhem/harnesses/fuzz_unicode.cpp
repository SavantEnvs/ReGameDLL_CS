// Fuzzes the engine's UTF-8/16/32 conversion, validation and repair helpers (unicode_strtools).
#include "precompiled.h"

#include <stdlib.h>
#include <string.h>

static const EStringConvertErrorPolicy kPolicies[] = {
	STRINGCONVERT_REPLACE, STRINGCONVERT_SKIP, STRINGCONVERT_FAIL
};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	// The first byte picks the error policy, so an empty input has none. Over 1 MiB is rejected: far above
	// any real string, and it keeps the int byte counts below from overflowing.
	if (size < 1 || size > (1 << 20))
		return -1;

	const EStringConvertErrorPolicy policy = kPolicies[data[0] % 3];
	data++;
	size--;

	char *utf8 = (char *)malloc(size + 1);
	memcpy(utf8, data, size);
	utf8[size] = '\0';

	Q_UnicodeValidate(utf8);
	Q_UnicodeLength(utf8);

	// UTF-8 -> UTF-16 -> UTF-8
	const int bytes16 = (int)((size + 1) * sizeof(uchar16));
	uchar16 *utf16 = (uchar16 *)malloc(bytes16);
	Q_UTF8ToUTF16(utf8, utf16, bytes16, policy);

	const int back8 = (int)(size * 3 + 4);
	char *roundtrip = (char *)malloc(back8);
	Q_UTF16ToUTF8(utf16, roundtrip, back8, policy);

	// UTF-8 -> UTF-32 -> UTF-8
	const int bytes32 = (int)((size + 1) * sizeof(uchar32));
	uchar32 *utf32 = (uchar32 *)malloc(bytes32);
	Q_UTF8ToUTF32(utf8, utf32, bytes32, policy);
	Q_UTF32ToUTF8(utf32, roundtrip, back8, policy);

	// UTF-16 <-> UTF-32
	Q_UTF16ToUTF32(utf16, utf32, bytes32, policy);
	Q_UTF32ToUTF16(utf32, utf16, bytes16, policy);

	// repair must always leave valid UTF-8
	Q_UnicodeRepair(utf8);
	if (!Q_UnicodeValidate(utf8))
		abort();

	Q_StripUnprintableAndSpace(utf8);
	Q_StripPrecedingAndTrailingWhitespace(utf8);

	free(roundtrip);
	free(utf32);
	free(utf16);
	free(utf8);
	return 0;
}

/*
 * <uuid/uuid.h> replacement for Android. See compat/uuid/uuid.h.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "uuid/uuid.h"

static void fill_random(uuid_t out)
{
	FILE *fp = fopen("/dev/urandom", "rb");

	if (fp) {
		size_t got = fread(out, 1, sizeof(uuid_t), fp);

		fclose(fp);
		if (got == sizeof(uuid_t))
			return;
	}

	/* /dev/urandom is always present on Android; this is only a fallback so
	 * a context id is still unique enough to not collide. */
	unsigned long seed = (unsigned long)time(NULL) ^
			     ((unsigned long)getpid() << 16);

	for (size_t i = 0; i < sizeof(uuid_t); i++) {
		seed = seed * 6364136223846793005UL + 1442695040888963407UL;
		out[i] = (unsigned char)(seed >> 33);
	}
}

void uuid_generate(uuid_t out)
{
	fill_random(out);

	/* RFC 4122 version 4 ("random") and variant bits. */
	out[6] = (out[6] & 0x0f) | 0x40;
	out[8] = (out[8] & 0x3f) | 0x80;
}

void uuid_unparse_lower(const uuid_t uuid, char *out)
{
	snprintf(out, 37,
		 "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
		 uuid[0], uuid[1], uuid[2], uuid[3], uuid[4], uuid[5], uuid[6],
		 uuid[7], uuid[8], uuid[9], uuid[10], uuid[11], uuid[12],
		 uuid[13], uuid[14], uuid[15]);
}

/*
 * Minimal <uuid/uuid.h> shim for Android.
 *
 * Bionic has no libuuid (that is a util-linux thing), but libobs's
 * util/platform-nix.c calls uuid_generate()/uuid_unparse_lower() to give every
 * obs context a stable id. compat/uuid.c implements these on top of
 * /dev/urandom.
 */

#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char uuid_t[16];

void uuid_generate(uuid_t out);
void uuid_unparse_lower(const uuid_t uuid, char *out);

#ifdef __cplusplus
}
#endif

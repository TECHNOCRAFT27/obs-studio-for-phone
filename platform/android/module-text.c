#include <obs-module.h>

/*
 * obs-outputs' property labels call obs_module_text(). Desktop plugins get
 * it from the OBS_DECLARE_MODULE boilerplate in their main file; this build
 * registers modules statically and ships no locale files, so the lookup
 * string is returned as-is (labels show their keys, untranslated).
 */
const char *obs_module_text(const char *lookup_string)
{
	return lookup_string;
}

/******************************************************************************
    Copyright (C) 2026 by the obs-studio-for-phone authors

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
******************************************************************************/

/*
 * Android platform layer for libobs.
 *
 * This replaces libobs/obs-nix.c. Android has no desktop, no X11 and no
 * windowing protocol to query: the app owns the surface and hands it to
 * libobs-gles. Only three things are needed here:
 *
 *   1. a module-extension string (".so" - the backend is dlopen()ed),
 *   2. data-file lookup (the app adds its extracted data directory with
 *      obs_add_data_path(), so find_libobs_data_file() only has to fail),
 *   3. inert hotkey handling, because libobs initialises it unconditionally.
 */

#include <obs-internal.h>

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/utsname.h>

const char *get_module_extension(void)
{
	return ".so";
}

char *find_libobs_data_file(const char *file)
{
	(void)file;
	/* obs_find_data_file() falls through to the app-provided data paths. */
	return NULL;
}

void log_system_info(void)
{
	struct utsname info;
	long cores = sysconf(_SC_NPROCESSORS_ONLN);

	if (uname(&info) == 0)
		blog(LOG_INFO, "Kernel Version: %s %s", info.sysname,
		     info.release);

	if (cores > 0)
		blog(LOG_INFO, "Logical Cores: %ld", cores);
}

/* ------------------------------------------------------------------------- */
/* Core modules                                                             */
/*
 * obs-module.c calls load_core_modules() unconditionally, but the loader
 * implementations are platform-specific and read paths relative to the
 * executable (../lib/obs-plugins, ../share/obs). Neither exists in an APK.
 * The mobile app registers its sources statically, so the generated
 * obs_core_modules[] list is empty and this is a no-op by construction.
 */
void load_core_modules(obs_find_module_callback2_t callback, void *data)
{
	(void)callback;
	(void)data;
}

/* ------------------------------------------------------------------------- */
/* Hotkeys                                                                  */

bool obs_hotkeys_platform_init(struct obs_core_hotkeys *hotkeys)
{
	(void)hotkeys;
	return true;
}

void obs_hotkeys_platform_free(struct obs_core_hotkeys *hotkeys)
{
	(void)hotkeys;
}

bool obs_hotkeys_platform_is_pressed(obs_hotkeys_platform_t *context,
				     obs_key_t key)
{
	(void)context;
	(void)key;
	return false;
}

void obs_key_to_str(obs_key_t key, struct dstr *str)
{
	(void)key;
	if (str)
		dstr_copy(str, "");
}

obs_key_t obs_key_from_virtual_key(int code)
{
	(void)code;
	return OBS_KEY_NONE;
}

int obs_key_to_virtual_key(obs_key_t key)
{
	(void)key;
	return 0;
}

void obs_key_combination_to_str(obs_key_combination_t combination,
				struct dstr *str)
{
	(void)combination;
	if (str)
		dstr_copy(str, "");
}

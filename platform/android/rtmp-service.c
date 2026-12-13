#include <obs-module.h>
#include <util/bmem.h>
#include <util/dstr.h>

/*
 * mobile_rtmp_custom — a bare RTMP service holding just a server URL and a
 * stream key, so the phone can push to any RTMP endpoint (local nginx-rtmp,
 * YouTube, Twitch, ...) without the rtmp-services plugin's service list.
 * The stream key lives only in this settings object for the duration of the
 * stream; it is never persisted by the app.
 */

struct mobile_rtmp_service {
	obs_service_t *service;
	struct dstr server;
	struct dstr key;
};

static const char *mobile_rtmp_name(void *unused)
{
	(void)unused;
	return "RTMP (custom server)";
}

static void *mobile_rtmp_create(obs_data_t *settings, obs_service_t *service)
{
	struct mobile_rtmp_service *svc = bzalloc(sizeof(*svc));

	if (!svc)
		return NULL;
	svc->service = service;
	dstr_copy(&svc->server, obs_data_get_string(settings, "server"));
	dstr_copy(&svc->key, obs_data_get_string(settings, "key"));
	return svc;
}

static void mobile_rtmp_destroy(void *data)
{
	struct mobile_rtmp_service *svc = data;

	if (!svc)
		return;
	dstr_free(&svc->server);
	dstr_free(&svc->key);
	bfree(svc);
}

static void mobile_rtmp_update(void *data, obs_data_t *settings)
{
	struct mobile_rtmp_service *svc = data;

	dstr_copy(&svc->server, obs_data_get_string(settings, "server"));
	dstr_copy(&svc->key, obs_data_get_string(settings, "key"));
}

static const char *mobile_rtmp_url(void *data)
{
	struct mobile_rtmp_service *svc = data;

	return svc->server.array;
}

static const char *mobile_rtmp_key(void *data)
{
	struct mobile_rtmp_service *svc = data;

	return svc->key.array;
}

static const char *mobile_rtmp_output_type(void *data)
{
	(void)data;
	return "rtmp_output";
}

static obs_properties_t *mobile_rtmp_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_text(props, "server", "Server URL",
				OBS_TEXT_DEFAULT);
	obs_properties_add_text(props, "key", "Stream key", OBS_TEXT_PASSWORD);
	return props;
}

struct obs_service_info mobile_rtmp_service_info = {
	.id = "mobile_rtmp_custom",
	.get_name = mobile_rtmp_name,
	.create = mobile_rtmp_create,
	.destroy = mobile_rtmp_destroy,
	.update = mobile_rtmp_update,
	.get_properties = mobile_rtmp_properties,
	.get_url = mobile_rtmp_url,
	.get_key = mobile_rtmp_key,
	.get_output_type = mobile_rtmp_output_type,
};

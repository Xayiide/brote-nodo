#include <stdio.h> /* SÓLO PRUEBAS */
#include <stdint.h> /* uint */
#include <stdio.h> /* snprintf */
#include <stddef.h> /* NULL */
#include <assert.h> /* static_assert */

#include <esp_log.h>
#include <esp_err.h>
#include <mqtt_client.h>

#include "mqtt_node.h"

#if !defined(MQTT_USER)
#error "MQTT_USER no está definido"
#endif

#if !defined(MQTT_PASS)
#error "MQTT_PASS no está definido"
#endif

_Static_assert(sizeof(MQTT_USER) > 1, "MQTT_USER está vacío");
_Static_assert(sizeof(MQTT_PASS) > 1, "MQTT_PASS está vacío");

#define TAG "MQTT"
#define URI_SIZE 128

#define MSG_ONLINE "online"
#define MSG_OFFLINE "offline"
#define MQTT_STRLEN(s) (sizeof(s) - 1U) /* -1 para quitar el \0 del final */

static char t_status[TOPIC_SIZE];
static char t_config[TOPIC_SIZE];

static char t_set[TOPIC_SIZE];
static char t_cmd[TOPIC_SIZE];
static char t_fn_set[TOPIC_SIZE];


static esp_err_t fn_topic(char *dst,
                          const struct mqtt_node_cfg *cfg,
                          const struct mqtt_fn *fn,
                          const char *leaf);
static esp_err_t build_topics(const struct mqtt_node_cfg *cfg);
static void event_handler(void *handler_args,
                          esp_event_base_t base,
                          int32_t event_id,
                          void *event_data);
static esp_err_t event_handler_cb(esp_mqtt_event_handle_t event);
static esp_err_t on_connected(esp_mqtt_client_handle_t client);


esp_err_t mqtt_init(struct mqtt_node_cfg *cfg)
{
	esp_err_t ret = ESP_OK;
	char uri[URI_SIZE];
	esp_mqtt_client_config_t mqtt_cfg = {0};
	esp_mqtt_client_handle_t client;

	snprintf(uri, URI_SIZE, "mqtt://%s:%u", cfg->ip, cfg->port);
	mqtt_cfg.uri = uri;
	mqtt_cfg.username = MQTT_USER;
	mqtt_cfg.password = MQTT_PASS;
	mqtt_cfg.lwt_topic = t_status;
	mqtt_cfg.lwt_msg = MSG_OFFLINE;
	mqtt_cfg.lwt_msg_len = (int) MQTT_STRLEN(MSG_OFFLINE);
	mqtt_cfg.lwt_qos = 1;
	mqtt_cfg.lwt_retain = 1;

	ESP_LOGI(TAG, "MQTT_USER: %s | MQTT_PASS: %s", MQTT_USER, MQTT_PASS);
	ESP_LOGI(TAG, "MQTT_URI: %s", uri);

	build_topics();

	client = esp_mqtt_client_init(&mqtt_cfg);
	if (client == NULL) {
		ret = ESP_FAIL;
		goto exit;
	}

	ret = esp_mqtt_client_register_event(client,
	                                     ESP_EVENT_ANY_ID,
	                                     event_handler,
	                                     client);
	if (ret != ESP_OK)
		goto exit;

	ret = esp_mqtt_client_start(client);

exit:
	return ret;
}

/* Funciones estáticas */

static esp_err_t fn_topic(char *dst,
                          const struct mqtt_node_cfg *cfg,
                          const struct mqtt_fn *fn,
                          const char *leaf)
{
	esp_err_t ret = ESP_OK;

	int n = snprintf(dst, TOPIC_SIZE, "%s/%s/%s/%s/%s",
                     cfg->root, cfg->family, cfg->id, fn->name, leaf);

	if (n < 0 || n >= TOPIC_SIZE)
		ret = ESP_ERR_INVALID_SIZE;

	return ret;
}

static esp_err_t build_topics(const struct mqtt_node_cfg *cfg)
{
	esp_err_t ret = ESP_OK;
	size_t i;
	struct mqtt_fn *fn;

	for (i = 0; i < cfg->num_fns && ret == ESP_OK; i++) {
		fn = &cfg->fns[i];

		ret = fn_topic(fn->t_state, cfg, fn, "state");
		if (ret == ESP_OK)
			ret = fn_topic(fn->t_config, cfg, fn, "config");
		if (ret == ESP_OK)
			ret = fn_topic(fn->t_set, cfg, fn, "set");
	}

	return ret;
}

static void event_handler(void *handler_args,
                               esp_event_base_t base,
                               int32_t event_id,
                               void *event_data)
{
	event_handler_cb(event_data);
}

static esp_err_t  event_handler_cb(esp_mqtt_event_handle_t event)
{
	esp_err_t ret = ESP_OK;
	esp_mqtt_client_handle_t client = event->client;
	int msg_id;

	switch (event->event_id) {
	case MQTT_EVENT_CONNECTED:
		msg_id = esp_mqtt_client_publish(client, "/topic/qos1", "data_3",
		                                 0, 1, 0);
		ESP_LOGI(TAG, "connected: sent publish succesful, msg_id=%d", msg_id);

		msg_id = esp_mqtt_client_subscribe(client, "/topic/qos0", 0);
		ESP_LOGI(TAG, "connected: sent subscribe succesful, msg_id=%d", msg_id);

		msg_id = esp_mqtt_client_subscribe(client, "/topic/qos1", 1);
		ESP_LOGI(TAG, "connected: sent subscribe succesful, msg_id=%d", msg_id);

		msg_id = esp_mqtt_client_unsubscribe(client, "/topic/qos1");
		ESP_LOGI(TAG, "connected: sent unsuscribe succesful, msg_id=%d", msg_id);

		break;
	case MQTT_EVENT_DISCONNECTED:
		ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
		break;
	case MQTT_EVENT_SUBSCRIBED:
		ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
		msg_id = esp_mqtt_client_publish(client, "/topic/qos0", "data", 0, 0, 0);
		ESP_LOGI(TAG, "subscribed: sent publish succesful, msg_id=%d", msg_id);
		break;
	case MQTT_EVENT_UNSUBSCRIBED:
		ESP_LOGI(TAG, "MQTT_EVENT_UNSUSCRIBED, msg_id=%d", event->msg_id);
		break;
	case MQTT_EVENT_PUBLISHED:
		ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
		break;
	case MQTT_EVENT_DATA:
		ESP_LOGI(TAG, "MQTT_EVENT_DATA");
		printf("TOPIC=%.*s\r\n", event->topic_len, event->topic);
		printf("DATA=%.*s\r\n", event->data_len, event->data);
		break;
	case MQTT_EVENT_BEFORE_CONNECT:
		break;
	default:
		break;
	}

	return ret;
}

esp_err_t on_connected(esp_mqtt_client_handle_t client)
{
	esp_err_t ret = ESP_OK;

	/* Suscribir primero */
	if (esp_mqtt_client_subscribe(client, t_cmd, 1) < 0 ||
		esp_mqtt_client_subscribe(client, t_set, 1) < 0 ||
		esp_mqtt_client_subscribe(client, t_fn_set, 1) < 0) {
			ret = ESP_FAIL;
	}

	/* Anunciar después, limpiando el LWT retenido de "offline" */
	if (esp_mqtt_client_publish(client, t_status, "online", 0, 1, 1) < 0 ||
		esp_mqtt_client_publish(client, t_config, "{...}", 0, 1, 1) < 0) {
			ret = ESP_FAIL;
	}

	return ret;
}

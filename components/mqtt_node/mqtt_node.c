#include <stdint.h> /* uint */
#include <stdio.h> /* snprintf */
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
#define MQTT_URI_SIZE 128

esp_err_t mqtt_init(char *ip, uint16_t port)
{
	esp_err_t ret = ESP_OK;
	char uri[MQTT_URI_SIZE];
	esp_mqtt_client_config_t mqtt_cfg = {0};

	snprintf(uri, MQTT_URI_SIZE, "mqtt://%s:%u", ip, port);
	mqtt_cfg.uri = uri;
	mqtt_cfg.username = MQTT_USER;
	mqtt_cfg.password = MQTT_PASS;

	ESP_LOGI(TAG, "MQTT_USER: %s | MQTT_PASS: %s", MQTT_USER, MQTT_PASS);
	ESP_LOGI(TAG, "MQTT_URI: %s", uri);

	return ret;
}

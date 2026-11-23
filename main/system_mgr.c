#include <stdint.h> /* uint */
#include <stddef.h> /* NULL */

#include <FreeRTOS.h> /* Es necesario ponerlo primero */
#include <task.h> /* xTaskCreate, vTaskDelay */
#include <esp_log.h> /* ESP_LOG */
#include <esp_err.h> /* esp_err */
#include <projdefs.h> /* pdMS_TO_TICKS */
#include <esp_event_base.h> /* esp_event_base_t */

#include "system_mgr.h"
#include "sensor_mgr.h"
#include "node_cfg.h"
#include "msg_api.h"
#include "net.h"
#include "wifi.h"
#include "led.h"
#include "event.h"

#define TAG "SYSMGR"

#define SYSTASK_PERIOD_MS 100

static void sysmgr_task(void *p);
static esp_err_t build_and_send_node_config(void);
static void evt_handler(void *arg, esp_event_base_t base, int32_t id, void *data);

void sysmgr_init(void)
{
	wifi_init_sta();
	led_init();
	event_suscribe(NET_EVT_CFG_REQ, evt_handler, NULL);

	xTaskCreate(&sysmgr_task, "sysmgr_task", 4096, NULL, 1, NULL);
}

/* Funciones estáticas */

void sysmgr_task(void *p)
{
	msg_send_node_started();
	build_and_send_node_config();

	for (;;) {
		led_main();
		vTaskDelay(pdMS_TO_TICKS(SYSTASK_PERIOD_MS));
	}
}

esp_err_t build_and_send_node_config(void)
{
	esp_err_t error = ESP_OK;

	struct sensor_cfg veml_cfgs[VEML7700_COUNT];
	struct sensor_cfg am23_cfgs[AM2315C_COUNT];

	struct sensor_item veml_sensors[VEML7700_COUNT];
	struct sensor_item am23_sensors[AM2315C_COUNT];
	struct sensor_model models[SENSOR_TYPES];
	struct node_config node_cfg;

	uint8_t i;


	_Static_assert(SENSOR_TYPES == 2,
	               "sensors[] asume exactamente VEML7700 y AM2315C");
	_Static_assert(SENSOR_COUNT == VEML7700_COUNT + AM2315C_COUNT,
	               "SENSOR_COUNT debe cuadrar con el numero de sensores");

	error = snsmgr_get_veml_items(veml_cfgs);
	if (error == ESP_OK)
		error = snsmgr_get_am23_items(am23_cfgs);
	if (error != ESP_OK)
		goto exit;

	for (i = 0; i < VEML7700_COUNT; i++) {
		veml_sensors[i].sensor_id = veml_cfgs[i].id;
		veml_sensors[i].period_ms = veml_cfgs[i].period_ms;
	}

	for (i = 0; i < AM2315C_COUNT; i++) {
		am23_sensors[i].sensor_id = am23_cfgs[i].id;
		am23_sensors[i].period_ms = am23_cfgs[i].period_ms;
	}

	models[0].name  = VEML7700_TYPENAME;
	models[0].items = veml_sensors;
	models[0].count = VEML7700_COUNT;

	models[1].name  = AM2315C_TYPENAME;
	models[1].items = am23_sensors;
	models[1].count = AM2315C_COUNT;

	node_cfg.node_id    = CONFIG_NODE_ID;
	node_cfg.node_name  = CONFIG_NODE_NAME;
	node_cfg.models     = models;
	node_cfg.num_models = SENSOR_TYPES;


	error = msg_send_node_config(&node_cfg);

exit:
	return error;
}


static void evt_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
	switch (id) {
	case NET_EVT_CFG_REQ:
		build_and_send_node_config();
		break;
	}
}

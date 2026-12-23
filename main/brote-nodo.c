#include <stdint.h> /* uint */

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <driver/i2c.h> /* i2c */
#include <portmacro.h> /* TickType_t */
#include <projdefs.h> /* pdMS_TO_TICKS */

#include <esp_log.h> /* ESP_LOG */
#include <event.h>
#include <sdkconfig.h>

#include "network_mgr.h"
#include "sensor_mgr.h"
#include "system_mgr.h"
#include "event.h"

#if !defined(NODE_IP)
#error "IP no está definido"
#endif

#if !defined(NODE_GW)
#error "GW no está definido"
#endif

#if !defined(NODE_SUBMASK)
#error "SUBMASK no está definido"
#endif

#if !defined(MQTT_IP)
#error "MQTT_IP no está definido"
#endif

#if !defined(MQTT_PORT) || MQTT_PORT == 0
#error "MQTT_PORT no definido o inválido"
#endif

#if !defined(BROTE_IP)
#error "DST_IP no está definido"
#endif

#if !defined(BROTE_DATA_PORT) || BROTE_DATA_PORT == 0
#error "BROTE_DATA_PORT no definido o inválido"
#endif

#if !defined(BROTE_LOG_PORT) || BROTE_LOG_PORT == 0
#error "BROTE_LOG_PORT no definido o inválido"
#endif

#if !defined(BROTE_LISTEN_PORT) || BROTE_LISTEN_PORT == 0
#error "BROTE_LISTEN_PORT no definido o inválido"
#endif



#define TAG "BROTE-NODO"

void i2c_master_setup(void)
{
	i2c_config_t conf;

	conf.mode = I2C_MODE_MASTER;
	conf.sda_io_num = GPIO_NUM_4;
	conf.scl_io_num = GPIO_NUM_5;
	conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
	conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
	// conf.master.clk_speed = I2C_MASTER_FREQ_HZ;
	// conf.clk_flags = 0;

	i2c_driver_install(I2C_NUM_0, conf.mode);
	i2c_param_config(I2C_NUM_0, &conf);
}

void app_main(void)
{
	ESP_LOGI(TAG, "DST_IP:DATA - %s:%d", BROTE_IP,
	                                     BROTE_DATA_PORT);
	ESP_LOGI(TAG, "DST_IP:LOG  - %s:%d", BROTE_IP,
	                                     BROTE_LOG_PORT);
	ESP_LOGI(TAG, "IP:LISTEN - %s:%d", NODE_IP,
	                                   BROTE_LISTEN_PORT);

	i2c_master_setup();

	event_init();
	netmgr_init();
	sysmgr_init();
	snsmgr_init();

	return;
}


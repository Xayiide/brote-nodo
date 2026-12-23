/* Generated from node_config.toml. Do not edit. */
#ifndef NODE_CFG_H_
#define NODE_CFG_H_

#include <stdint.h>

#define NODE_ID   "0"
#define NODE_NAME "Terraza"
#define NODE_IP "192.168.1.200"
#define NODE_SUBMASK "255.255.255.0"
#define NODE_GW "192.168.1.1"

#define MQTT_IP "192.168.1.138"
#define MQTT_PORT 1883
#define MQTT_ROOT "casa"
#define MQTT_FAMILY "brote"

#define BROTE_IP          "192.168.1.135"
#define BROTE_DATA_PORT   12345
#define BROTE_LOG_PORT    54321
#define BROTE_LISTEN_PORT 12345

struct sensor_cfg {
	uint16_t id;
	uint8_t  addr;
	uint32_t period_ms;
};

#define SENSOR_TYPES 2

#define AM2315C_TYPENAME "AM2315C"
#define AM2315C_COUNT 1
static const struct sensor_cfg am2315c_cfgs[] = {
	{ .id = 20, .addr = 0x38, .period_ms = 4000 },
};

#define VEML7700_TYPENAME "VEML7700"
#define VEML7700_COUNT 1
static const struct sensor_cfg veml7700_cfgs[] = {
	{ .id = 10, .addr = 0x10, .period_ms = 4000 },
};

#define SENSOR_COUNT 2

#endif /* NODE_CFG_H_ */

#include <stdint.h> /* uint */
#include <string.h> /* memcpy */
#include <stddef.h> /* NULL */
#include <lwip/inet.h> /* INET_ADDRSTRLEN */

#include <FreeRTOS.h> /* Es necesario ponerlo primero */
#include <task.h> /* xTaskCreate */
#include <esp_log.h> /* ESP_LOG */
#include <esp_err.h> /* esp_err */
#include <event.h>
#include <sdkconfig.h>

#include "network_mgr.h"
#include "net.h"
#include "node_cfg.h"
#include "msg_deserializer.h"
#include "msg_types.h"
#include "event.h"
#include "wifi.h"
#include "mqtt_node.h"

#define STR_(x) #x
#define STR(x) STR_(x)

#define TAG "NETMGR"

static void netmgr_task(void *p);
static void fill_net_params(struct net_params *params);
static void fill_mqtt_cfg(struct mqtt_node_cfg *cfg);

static struct mqtt_fn fns[SENSOR_TYPES];

void netmgr_init(void)
{
	struct net_params net;
	struct mqtt_node_cfg mqtt;

	fill_net_params(&net);
	net_init(&net);

	wifi_init_sta();

	fill_mqtt_cfg(&mqtt);
	mqtt_init(&mqtt);

	xTaskCreate(&netmgr_task, "netmgr_task", 4096, NULL, 1, NULL);
}

static void netmgr_task(void *p)
{
	uint8_t buf[MSG_MAX_FRAME_LEN];
	int n;
	struct msg_recv msg;
	enum msg_st st;

	while (1) {
		n = net_listen_recv(buf, sizeof(buf));
		if (n <= 0)
			continue;
		st = msg_deserialize(buf, n, &msg);
		if (st != ESP_OK) {
			ESP_LOGE(TAG, "Error deserializing msg.");
			continue;
		}
		switch (msg.hdr.msg_id) {
		case MSG_TYPE_REGISTRATION_REQ:
			event_pub(NET_EVT_CFG_REQ);
			break;
		}
	}
}

static void fill_net_params(struct net_params *params)
{
	/* TODO: no hace falta hacer strncpy */
	strncpy(params->ip, NODE_IP, INET_ADDRSTRLEN);
	params->ip[INET_ADDRSTRLEN - 1] = '\0';

	strncpy(params->gw, NODE_GW, INET_ADDRSTRLEN);
	params->gw[INET_ADDRSTRLEN - 1] = '\0';

	strncpy(params->submask, NODE_SUBMASK, INET_ADDRSTRLEN);
	params->submask[INET_ADDRSTRLEN - 1] = '\0';

	strncpy(params->brote_ip, BROTE_IP, INET_ADDRSTRLEN);
	params->brote_ip[INET_ADDRSTRLEN - 1] = '\0';

	params->data_port   = (uint16_t) BROTE_DATA_PORT;
	params->log_port    = (uint16_t) BROTE_LOG_PORT;
	params->listen_port = (uint16_t) BROTE_LISTEN_PORT;
}

static void fill_mqtt_cfg(struct mqtt_node_cfg *cfg)
{
	cfg->root = MQTT_ROOT;
	cfg->family = MQTT_FAMILY;
	cfg->id = STR(NODE_ID);
	cfg->ip = MQTT_IP;
	cfg->port = MQTT_PORT;
	cfg->fns = fns;
	cfg->num_fns = SENSOR_TYPES;

	fns[0].name = AM2315C_TYPENAME;
	fns[1].name = VEML7700_TYPENAME;
}

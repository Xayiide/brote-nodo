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
#include "msg_deserializer.h"
#include "msg_types.h"
#include "event.h"
#include "wifi.h"
#include "mqtt_node.h"

#define TAG "NETMGR"

static void netmgr_task(void *p);
static void fill_net_params(struct net_params *params);
static void fill_mqtt_cfg(struct mqtt_node_cfg *cfg);

void netmgr_init(void)
{
	struct net_params params;

	fill_net_params(&params);

	net_init(&params);
	wifi_init_sta();
	// mqtt_init();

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
	strncpy(params->ip, CONFIG_NODE_IP, INET_ADDRSTRLEN);
	params->ip[INET_ADDRSTRLEN - 1] = '\0';

	strncpy(params->gw, CONFIG_NODE_GW, INET_ADDRSTRLEN);
	params->gw[INET_ADDRSTRLEN - 1] = '\0';

	strncpy(params->submask, CONFIG_NODE_SUBMASK, INET_ADDRSTRLEN);
	params->submask[INET_ADDRSTRLEN - 1] = '\0';

	strncpy(params->brote_ip, CONFIG_NODE_BROTE_IP, INET_ADDRSTRLEN);
	params->brote_ip[INET_ADDRSTRLEN - 1] = '\0';

	params->data_port   = (uint16_t) CONFIG_NODE_DATA_PORT;
	params->log_port    = (uint16_t) CONFIG_NODE_LOG_PORT;
	params->listen_port = (uint16_t) CONFIG_NODE_LISTEN_PORT;
}

static void fill_mqtt_cfg(struct mqtt_node_cfg *cfg)
{

}

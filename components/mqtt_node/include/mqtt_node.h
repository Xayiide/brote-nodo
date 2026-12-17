#ifndef MQTT_NODE_H_
#define MQTT_NODE_H_

#include <stdint.h> /* uint */

#include <esp_err.h>

#define TOPIC_SIZE 128

struct mqtt_fn {
	const char *name;
	char t_state[TOPIC_SIZE];
	char t_config[TOPIC_SIZE];
	char t_set[TOPIC_SIZE];
};

struct mqtt_node_cfg {
	const char *root, *family, *id;
	const char *ip;
	uint16_t port;
	struct mqtt_fn *fns;
	size_t num_fns;
};

esp_err_t mqtt_init_cfg(struct mqtt_node_cfg *cfg);


#endif /* MQTT_NODE_H_ */

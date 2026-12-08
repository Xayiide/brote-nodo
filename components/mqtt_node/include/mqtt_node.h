#ifndef MQTT_NODE_H_
#define MQTT_NODE_H_

#include <stdint.h> /* uint */

#include <esp_err.h>

esp_err_t mqtt_init(char *ip, uint16_t port);


#endif /* MQTT_NODE_H_ */

#ifndef EVENT_H_
#define EVENT_H_

#include <esp_event.h>

ESP_EVENT_DECLARE_BASE(BROTE_EVENTS);

enum event_id {
	NET_EVT_CFG_REQ,
};

esp_err_t event_init(void);
esp_err_t event_suscribe(enum event_id id, esp_event_handler_t handler, void *args);
esp_err_t event_pub(enum event_id id);



#endif /* EVENT_H_ */

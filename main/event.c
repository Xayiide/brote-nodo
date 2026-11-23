#include <stddef.h> /* NULL */

#include <FreeRTOS.h>
#include <task.h> /* uxTaskPriorityGet */

#include <esp_err.h>
#include <esp_event.h>

#include "event.h"

ESP_EVENT_DEFINE_BASE(BROTE_EVENTS);

static esp_event_loop_handle_t ev_loop;

esp_err_t event_init(void)
{
	esp_err_t ret;

	esp_event_loop_args_t ev_args = {
		.queue_size = 16,
		.task_name  = "net_evt_loop",
		.task_priority = uxTaskPriorityGet(NULL),
		.task_stack_size = 3072,
		.task_core_id = 0,
	};

	ret = esp_event_loop_create(&ev_args, &ev_loop);

	return ret;
}

esp_err_t event_suscribe(enum event_id id,
                         esp_event_handler_t handler,
                         void *args)
{
	esp_err_t ret;

	ret = esp_event_handler_register_with(ev_loop, BROTE_EVENTS, id,
	                                       handler, args);

	return ret;
}

esp_err_t event_pub(enum event_id id)
{
	esp_err_t ret;

	ret = esp_event_post_to(ev_loop, BROTE_EVENTS, id, NULL, 0, 0);

	return ret;
}

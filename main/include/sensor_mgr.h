#ifndef SENSOR_MGR_H_
#define SENSOR_MGR_H_

#include <stdint.h> /* uint */

#include <esp_err.h> /* esp_err_t */
#include "node_cfg.h"

void snsmgr_init(void);
esp_err_t snsmgr_get_veml_items(struct sensor_cfg out[VEML7700_COUNT]);
esp_err_t snsmgr_get_am23_items(struct sensor_cfg out[AM2315C_COUNT]);

#endif /* SENSOR_MGR_H_ */

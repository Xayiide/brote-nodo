#ifndef MSG_TYPES_H_
#define MSG_TYPES_H_

#include <stdint.h> /* uint */

#define MSG_MAX_NODENAME_LEN 20
#define MSG_MAX_MODELNAME_LEN 20
#define MSG_MAX_BODY_LEN 255
#define MSG_MAX_FRAME_LEN (sizeof(struct msg_hdr) + MSG_MAX_BODY_LEN)

#define MSG_REGISTRATION_REQ_LEN 0
#define MSG_CMD_CHANGE_PERIOD_LEN 4

/*
 *   0 - 31:  mensajería sensores
 *  32 - 63:  reservado
 *  64 - 95:  config
 *  96 - 127: reservado
 * 127 - 160: diagnosis
 */
enum msg_type {
	MSG_TYPE_LIGHT_SAMPLE = 0,
	MSG_TYPE_HUM_TEMP = 1,
	MSG_TYPE_NODE_CONFIG = 64,
	MSG_TYPE_REGISTRATION_REQ = 65,
	MSG_TYPE_CMD_CHANGE_PERIOD = 66,
	MSG_TYPE_NODE_START = 128,
};

enum msg_st {
	MSG_OK,
	MSG_ERR,
	MSG_ERR_NULL_PARAM,
	MSG_ERR_CRC_MISMATCH,
	MSG_ERR_UNKNOWN_TYPE,
	MSG_ERR_NODENAME_TOO_LONG,
	MSG_ERR_MODELNAME_TOO_LONG,
};

struct msg_hdr {
	uint8_t  msg_id;
	uint8_t  syn;
	uint16_t node_id;
	uint16_t body_len;
	uint16_t version;
} __attribute__((packed));

struct msg_frame {
	struct msg_hdr hdr;
	uint8_t body[MSG_MAX_BODY_LEN];
};

struct light_sample {
	uint16_t sensor_id;
	float    lx;
	float    wh;
	float    res;
	uint16_t raw_lx;
	uint16_t raw_wh;
	uint16_t it;
	uint8_t  gain;
};

struct hum_temp_sample {
	uint16_t sensor_id;
	float    hum;
	float    temp;
};

/* Node config */
struct sensor_item {
	uint16_t sensor_id;
	uint32_t period_ms;
};

struct sensor_model {
	const char         *name;
	struct sensor_item *items;
	uint8_t             count;
};

struct node_config {
	uint16_t             node_id;
	const char          *node_name;
	struct sensor_model *models;
	uint8_t              num_models;
};


/* Message sending */
struct cmd_change_period {
	uint16_t sensor_id;
	uint16_t period_ms;
};

struct msg_recv {
	struct msg_hdr hdr;
	union {
		struct cmd_change_period cmd_change_period;
	} body;
};

#endif /* MSG_TYPES_H_ */

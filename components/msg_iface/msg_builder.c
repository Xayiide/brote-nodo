#include <stddef.h> /* NULL */
#include <string.h> /* strlen, memcpy */

#include <sdkconfig.h>

#include "msg_builder.h"
#include "msg_types.h"
#include "byte_utils.h"

static uint16_t node_id;

void msg_builder_init(uint16_t nid)
{
	node_id = nid;
}

enum msg_st msg_build_light_sample(struct msg_frame *frame,
                                   struct light_sample *sample)
{
	enum msg_st st = MSG_OK;
	size_t off = 0;

	if (frame == NULL || sample == NULL) {
		st = MSG_ERR_NULL_PARAM;
		goto exit;
	}

	off += pack_be_16(frame->body + off, sample->sensor_id);
	off += pack_be_float(frame->body + off, sample->lx);
	off += pack_be_float(frame->body + off, sample->wh);
	off += pack_be_float(frame->body + off, sample->res);
	off += pack_be_16(frame->body + off, sample->raw_lx);
	off += pack_be_16(frame->body + off, sample->raw_wh);
	off += pack_be_16(frame->body + off, sample->it);
	off += pack_be_8(frame->body + off, sample->gain);

	frame->hdr.msg_id = MSG_TYPE_LIGHT_SAMPLE;
	frame->hdr.syn = 0; /* TODO */
	frame->hdr.node_id = node_id;
	frame->hdr.body_len = off;
	frame->hdr.version = 0;

exit:
	return st;
}

enum msg_st msg_build_hum_temp_sample(struct msg_frame *frame,
                                      struct hum_temp_sample *sample)
{
	enum msg_st st = MSG_OK;
	size_t off = 0;

	if (frame == NULL) {
		st = MSG_ERR_NULL_PARAM;
		goto exit;
	}

	off += pack_be_16(frame->body + off, sample->sensor_id);
	off += pack_be_float(frame->body + off, sample->hum);
	off += pack_be_float(frame->body + off, sample->temp);

	frame->hdr.msg_id = MSG_TYPE_HUM_TEMP;
	frame->hdr.syn = 0;
	frame->hdr.node_id = node_id;
	frame->hdr.body_len = off;
	frame->hdr.version = 0;

exit:
	return st;
}

enum msg_st msg_build_node_started(struct msg_frame *frame)
{
	enum msg_st st = MSG_OK;
	size_t off = 0;

	if (frame == NULL) {
		st = MSG_ERR_NULL_PARAM;
		goto exit;
	}

	frame->hdr.msg_id = MSG_TYPE_NODE_START;
	frame->hdr.syn = 0;
	frame->hdr.node_id = node_id;
	frame->hdr.body_len = off;
	frame->hdr.version = 0;

exit:
	return st;
}

enum msg_st msg_build_node_config(struct msg_frame *frame,
                                  struct node_config *ncfg)
{
	enum msg_st st = MSG_OK;
	size_t off = 0;
	uint8_t i, j;
	size_t nodename_len, modelname_len;

	if (frame == NULL || ncfg == NULL) {
		st = MSG_ERR_NULL_PARAM;
		goto exit;
	}

	/* Empaquetar información del nodo */
	off += pack_be_16(frame->body, ncfg->node_id);
	nodename_len = strlen(ncfg->node_name) + 1;
	if (nodename_len > MSG_MAX_NODENAME_LEN) {
		st = MSG_ERR_NODENAME_TOO_LONG;
		goto exit;
	}
	memcpy(frame->body + off, ncfg->node_name, nodename_len);
	off += nodename_len;

	/* Empaquetar información de los sensores */

	for (i = 0; i < ncfg->num_models; i++) {
		/* Empaquetar nombre del modelo */
		modelname_len = strlen(ncfg->models[i].name) + 1;
		if (modelname_len > MSG_MAX_MODELNAME_LEN) {
			st = MSG_ERR_MODELNAME_TOO_LONG;
			goto exit;
		}
		memcpy(frame->body + off, ncfg->models[i].name, modelname_len);
		off += modelname_len;

		/* Empaquetar número de sensores de este modelo */
		off += pack_be_8(frame->body + off, ncfg->models[i].count);

		for (j = 0; j < ncfg->models[i].count; j++) {
			off += pack_be_16(frame->body + off,
			                  ncfg->models[i].items[j].sensor_id);
			off += pack_be_32(frame->body + off,
			                  ncfg->models[i].items[j].period_ms);
		}
	}

	frame->hdr.msg_id   = MSG_TYPE_NODE_CONFIG;
	frame->hdr.syn      = 0;
	frame->hdr.node_id  = node_id;
	frame->hdr.body_len = off;
	frame->hdr.version  = 0;

exit:
	return st;
}

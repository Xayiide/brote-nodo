#include <stdint.h> /* uint */
#include <stddef.h> /* NULL, size_t */
#include <string.h> /* memcpy */

#include <esp_log.h>

#include "msg_deserializer.h"
#include "msg_types.h"
#include "byte_utils.h"

#define TAG "DESER"

static size_t unpack_header(const uint8_t *frame, struct msg_hdr *hdr);
static enum msg_st des_reg_req(const uint8_t *body, size_t body_len);
static enum msg_st des_cmd_change_period(const uint8_t *body,
                                         size_t body_len,
                                         struct cmd_change_period *msg);

enum msg_st msg_deserialize(const uint8_t *buf, size_t len, struct msg_recv *msg)
{
	enum msg_st ret = MSG_ERR;
	const uint8_t *body;
	uint16_t body_len;
	size_t off = 0;

	if (buf == NULL || msg == NULL) {
		goto exit;
	}

	if (len < sizeof(struct msg_hdr)) {
		goto exit;
	}

	off = unpack_header(buf, &msg->hdr);
	if (off != sizeof(struct msg_hdr)) {
		goto exit;
	}

	if ((msg->hdr.body_len > MSG_MAX_BODY_LEN)
			|| (len != (sizeof(struct msg_hdr) + msg->hdr.body_len))) {
		goto exit;
	}

	body = buf + off;
	body_len = msg->hdr.body_len;
	switch (msg->hdr.msg_id) {
	case MSG_TYPE_REGISTRATION_REQ:
		ret = des_reg_req(body, body_len);
		break;
	case MSG_TYPE_CMD_CHANGE_PERIOD:
		ret = des_cmd_change_period(body, body_len, &msg->body.cmd_change_period);
		break;
	default:
		break;
	}


exit:
	return ret;
}

/* Funciones estáticas */

static size_t unpack_header(const uint8_t *frame, struct msg_hdr *hdr)
{
	size_t off = 0;

	off += unpack_be_8(frame + off, &hdr->msg_id);
	off += unpack_be_8(frame + off, &hdr->syn);
	off += unpack_be_16(frame + off, &hdr->node_id);
	off += unpack_be_16(frame + off, &hdr->body_len);
	off += unpack_be_16(frame + off, &hdr->version);

	return off;
}

static enum msg_st des_reg_req(const uint8_t *body, size_t body_len)
{
	enum msg_st ret = MSG_OK;

	(void) body;

	if (body_len != MSG_REGISTRATION_REQ_LEN)
		ret = MSG_ERR;

	return ret;
}


static enum msg_st des_cmd_change_period(const uint8_t *body,
                                         size_t body_len,
                                         struct cmd_change_period *msg)
{
	enum msg_st ret = MSG_OK;

	if (body_len != MSG_CMD_CHANGE_PERIOD_LEN) {
		ret = MSG_ERR;
		goto exit;
	}

	body += unpack_be_16(body, &msg->sensor_id);
	body += unpack_be_16(body, &msg->period_ms);

exit:
	return ret;
}

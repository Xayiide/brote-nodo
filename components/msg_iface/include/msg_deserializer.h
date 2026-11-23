#ifndef MSG_DESERIALIZER_H_
#define MSG_DESERIALIZER_H_

#include <stdint.h> /* uint */
#include <stddef.h> /* size_t */

#include "msg_types.h"

enum msg_st msg_deserialize(const uint8_t *buf, size_t len, struct msg_recv *msg);

#endif /* MSG_DESERIALIZER_H_ */

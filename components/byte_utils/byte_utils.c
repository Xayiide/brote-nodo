#include <stdint.h> /* uint */
#include <string.h> /* memcpy */

#include "byte_utils.h"

inline uint32_t bswap32(uint32_t n)
{
	return ((n & 0xFF000000U) >> 24)
	     | ((n & 0x00FF0000U) >> 8)
	     | ((n & 0x0000FF00U) << 8)
	     | ((n & 0x000000FFU) << 24);
}

inline size_t pack_le_32(uint8_t buf[4], uint32_t v)
{
	memcpy(buf, &v, sizeof(v));

	return sizeof(v);
}

inline size_t pack_be_32(uint8_t buf[4], uint32_t v)
{
	v = bswap32(v);
	memcpy(buf, &v, sizeof(v));

	return sizeof(v);
}

inline size_t pack_be_16(uint8_t *buf, uint16_t v)
{
	buf[0] = (uint8_t) (v >> 8);
	buf[1] = (uint8_t) (v & 0xFF);

	return sizeof(v);
}

inline size_t pack_be_8(uint8_t *buf, uint8_t v)
{
	buf[0] = v;

	return sizeof(v);
}

inline size_t pack_be_float(uint8_t *buf, float v)
{
	uint32_t bits;

	memcpy(&bits, &v, sizeof(bits));

	pack_be_32(buf, bits);

	return sizeof(v);
}


inline size_t unpack_be_8(const uint8_t *buf, uint8_t *v)
{
	*v = (uint8_t) buf[0];

	return sizeof(*v);
}

inline size_t unpack_be_16(const uint8_t *buf, uint16_t *v)
{
	*v = (uint16_t) ((buf[0] << 8) | buf[1]);

	return sizeof(*v);
}

inline size_t unpack_be_32(const uint8_t *buf, uint32_t *v)
{
	uint32_t t;

	memcpy(&t, buf, sizeof(t));
	*v = bswap32(t);

	return sizeof(*v);
}


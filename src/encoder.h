#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* サンプル positionmsg を nanopbでエンコードして out_buf に書く */
bool encode_positionmsg_sample(uint8_t* out_buf, size_t out_buf_size, size_t* out_len);
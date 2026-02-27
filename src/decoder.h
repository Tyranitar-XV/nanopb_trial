#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* buf を positionmsg として callback デコードして内容を表示する */
bool decode_positionmsg_with_callbacks(const uint8_t* buf, size_t len);
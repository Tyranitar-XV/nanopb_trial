#include <stdio.h>
#include <stdint.h>

#include "encoder.h"
#include "decoder.h"

static void dump_hex(const uint8_t* p, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        printf("%02X%s", p[i], (i + 1 == n) ? "" : " ");
    }
    printf("\n");
}

int main(void)
{
    uint8_t buf[1024];
    size_t len = 0;

    if (!encode_positionmsg_sample(buf, sizeof(buf), &len)) {
        fprintf(stderr, "encode_positionmsg_sample failed\n");
        return 1;
    }

    printf("encoded %zu bytes\n", len);
    dump_hex(buf, len);

    if (!decode_positionmsg_with_callbacks(buf, len)) {
        fprintf(stderr, "decode_positionmsg_with_callbacks failed\n");
        return 1;
    }

    return 0;
}
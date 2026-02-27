#include "decoder.h"

#include <stdio.h>
#include <inttypes.h>

#include "pb_decode.h"
#include "ADASIS_v3.pb.h"  /* 生成ヘッダ名に合わせて変更してね */

/* repeated Waypoint の decode callback */
static bool decode_waypoint(pb_istream_t* stream, const pb_field_t* field, void** arg)
{
    (void)field;
    (void)arg;

    Waypoint wp = Waypoint_init_zero;
    if (!pb_decode(stream, Waypoint_fields, &wp)) return false;

    printf("        waypoint: (%.6f, %.6f)\n", wp.lat, wp.lon);
    return true;
}

//static bool decode_segment_id()

/* repeated position の decode callback */
static bool decode_position(pb_istream_t* stream, const pb_field_t* field, void** arg)
{
    (void)field;
    (void)arg;

    position p = position_init_zero;
    p.waypoints.funcs.decode = &decode_waypoint;
    p.waypoints.arg = NULL;

    //p.segment_id.funcs.decode = &decode_segment_id;

    if (!pb_decode(stream, position_fields, &p)) return false;

    printf("    position_offset=%" PRIu32 "\n", p.position_offset);

    /* segment_id の表示（char配列想定） */
    printf("      segment_id=%s\n", p.segment_id);

    return true;
}

bool decode_positionmsg_with_callbacks(const uint8_t* buf, size_t len)
{
    if (!buf || len == 0) return false;

    positionmsg msg = positionmsg_init_zero;
    msg.positions.funcs.decode = &decode_position;
    msg.positions.arg = NULL;

    pb_istream_t is = pb_istream_from_buffer(buf, len);
    if (!pb_decode(&is, positionmsg_fields, &msg)) {
        fprintf(stderr, "decode failed: %s\n", PB_GET_ERROR(&is));
        return false;
    }

    printf("decoded path_id=%" PRIu32 "\n", msg.path_id);
    return true;
}
#include "encoder.h"

#include <stdio.h>

#include "pb_encode.h"
#include "ADASIS_v3.pb.h"  /* 生成ヘッダ名に合わせて変更してね */

typedef struct { double lat; double lon; } WaypointSample;

typedef struct {
    uint32_t position_offset;
    const WaypointSample* wps;
    size_t wp_count;
    const char* segment_id; /* string */
} PositionSample;

typedef struct {
    uint32_t path_id;
    const PositionSample* positions;
    size_t pos_count;
} PositionMsgSample;

/* ===== encode callback 状態 ===== */
typedef struct {
    const WaypointSample* wps;
    size_t count;
} WaypointsEncState;

typedef struct {
    const PositionSample* pos;
    size_t count;
} PositionsEncState;

/* repeated Waypoint (position.waypoints) の encode callback */
static bool encode_waypoints(pb_ostream_t* stream, const pb_field_t* field, void* const* arg)
{
    const WaypointsEncState* st = (const WaypointsEncState*)(*arg);

    for (size_t i = 0; i < st->count; i++) {
        Waypoint wp = Waypoint_init_zero;
        wp.lat = st->wps[i].lat;
        wp.lon = st->wps[i].lon;

        if (!pb_encode_tag_for_field(stream, field)) return false;
        if (!pb_encode_submessage(stream, Waypoint_fields, &wp)) return false;
    }
    return true;
}

static bool encode_string(pb_ostream_t *stream,
                          const pb_field_t *field,
                          void * const *arg)
{
    const char *str = (const char *)(*arg);

    if (!str) return true;  // NULLなら何も出さない

    size_t len = strlen(str);

    if (!pb_encode_tag_for_field(stream, field))
        return false;

    return pb_encode_string(stream, (const uint8_t*)str, len);
}


/* repeated position (positionmsg.positions) の encode callback */
static bool encode_positions(pb_ostream_t* stream, const pb_field_t* field, void* const* arg)
{
    const PositionsEncState* st = (const PositionsEncState*)(*arg);

    for (size_t i = 0; i < st->count; i++) {
        position p = position_init_zero; /* message名 position */
        p.position_offset = st->pos[i].position_offset;

        /* segment_id (string) */
        if (st->pos[i].segment_id) {
            p.segment_id.funcs.encode = &encode_string;
            p.segment_id.arg = (void*)st->pos[i].segment_id;      
        }
        /* waypoints を callback で吐く */
        WaypointsEncState wpst = {
            .wps = st->pos[i].wps,
            .count = st->pos[i].wp_count
        };
        p.waypoints.funcs.encode = &encode_waypoints;
        p.waypoints.arg = (void*)&wpst;

        if (!pb_encode_tag_for_field(stream, field)) return false;
        if (!pb_encode_submessage(stream, position_fields, &p)) return false;
    }
    return true;
}

bool encode_positionmsg_sample(uint8_t* out_buf, size_t out_buf_size, size_t* out_len)
{
    if (!out_buf || !out_len) return false;

    /* ===== サンプルデータ ===== */
    static const WaypointSample pos0_wps[] = {
        {35.681236, 139.767125},
        {35.689592, 139.691711},
    };
    static const WaypointSample pos1_wps[] = {
        {34.693725, 135.502254},
    };

    static const PositionSample positions[] = {
        {.position_offset = 10, .wps = pos0_wps, .wp_count = 2, .segment_id = "ABCDE"},
        {.position_offset = 20, .wps = pos1_wps, .wp_count = 1, .segment_id = "abcde"},
    };
    static const PositionMsgSample ms = {
        .path_id = 7,
        .positions = positions,
        .pos_count = 2
    };

    positionmsg msg = positionmsg_init_zero;
    msg.path_id = ms.path_id;

    PositionsEncState pst = {.pos = ms.positions, .count = ms.pos_count};
    msg.positions.funcs.encode = &encode_positions;
    msg.positions.arg = (void*)&pst;

    pb_ostream_t os = pb_ostream_from_buffer(out_buf, out_buf_size);
    if (!pb_encode(&os, positionmsg_fields, &msg)) {
        fprintf(stderr, "encode failed: %s\n", PB_GET_ERROR(&os));
        return false;
    }

    *out_len = os.bytes_written;
    return true;
}
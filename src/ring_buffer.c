#include "ring_buffer.h"
#include <stdio.h>

void ring_buffer_init(ring_buffer_t *rb, sensor_frame_t *buf, size_t capacity)
{
    rb->buffer   = buf;
    rb->capacity = capacity;
    rb->head     = 0;
    rb->tail     = 0;
    rb->count    = 0;
}

bool ring_buffer_push(ring_buffer_t *rb, const sensor_frame_t *frame)
{
    bool overwrite = false;
    if (rb->count == rb->capacity) {
        /* 缓冲区满 — 覆盖最旧数据 (tail 前移) */
        rb->tail = (rb->tail + 1) % rb->capacity;
        rb->count--;
        overwrite = true;
    }
    rb->buffer[rb->head] = *frame;
    rb->head = (rb->head + 1) % rb->capacity;
    rb->count++;
    return !overwrite;
}

bool ring_buffer_pop(ring_buffer_t *rb, sensor_frame_t *out)
{
    if (rb->count == 0)
        return false;
    *out = rb->buffer[rb->tail];
    rb->tail = (rb->tail + 1) % rb->capacity;
    rb->count--;
    return true;
}

size_t ring_buffer_pop_batch(ring_buffer_t *rb, sensor_frame_t *out, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        if (!ring_buffer_pop(rb, &out[i]))
            break;
    }
    return i;
}

size_t ring_buffer_count(const ring_buffer_t *rb) { return rb->count; }

float ring_buffer_usage(const ring_buffer_t *rb)
{
    return (float)rb->count / (float)rb->capacity;
}

void ring_buffer_clear(ring_buffer_t *rb)
{
    rb->head  = 0;
    rb->tail  = 0;
    rb->count = 0;
}

void ring_buffer_print_status(const ring_buffer_t *rb)
{
    printf("[RB] cap=%zu  count=%zu  usage=%.1f%%  head=%zu  tail=%zu\n",
           rb->capacity, rb->count, ring_buffer_usage(rb) * 100.0f,
           rb->head, rb->tail);
}

#ifndef EXECUTOR_H
#define EXECUTOR_H

#include <stdbool.h>
#include <stddef.h>

#include "encoder_buffer.h"

// Runs a pipeline on an EncoderBuffer:
// - n_sources source threads,
// - n_workers worker threads,
// - one sink thread.
// The callbacks say what those threads do to frames at each stage.

typedef struct ExecutorConfig {
    size_t frame_size;
    int n_frames_in_buffer;
    int n_sources;
    int n_workers;
} ExecutorConfig;

typedef struct ExecutorCallbacks {
    void* ctx;
    // Source thread, between acquire_for_filling and release_from_filling.
    // `index` is the index of the frame within its source.
    void (*fill)(void* ctx, int source_id, int index, NewFrame new_frame);
    // Source thread, after release_from_filling.
    // Returns whether this source will fill another frame.
    bool (*after_fill)(void* ctx, int source_id, int index);
    // Worker thread, between acquire_for_processing and release_from_processing.
    void (*process)(void* ctx, Frame* frame);
    // Worker thread, after release_from_processing.
    void (*after_process)(void* ctx);
    // Sink thread, between acquire_for_dumping and release_from_dumping.
    void (*dump)(void* ctx, FrameRange range);
    // Sink thread, after release_from_dumping.
    void (*after_dump)(void* ctx, int n_dumped_frames);
} ExecutorCallbacks;

// Creates the buffer, runs all threads, joins them and frees the buffer.
void run_executor(const ExecutorConfig* config, const ExecutorCallbacks* callbacks);

// Example no-op callbacks, for stages that need no work.
static inline void noop_fill(void* ctx, int source_id, int index, NewFrame new_frame) { }
static inline bool noop_after_fill(void* ctx, int source_id, int index) { return false; }
static inline void noop_process(void* ctx, Frame* frame) { }
static inline void noop_after_process(void* ctx) { }
static inline void noop_dump(void* ctx, FrameRange range) { }
static inline void noop_after_dump(void* ctx, int n_dumped_frames) { }

#endif

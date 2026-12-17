#ifndef ENCODER_BUFFER_H
#define ENCODER_BUFFER_H

#include <stddef.h>

typedef struct EncoderBuffer EncoderBuffer;

// Opaque type (of frame_size bytes).
typedef struct Frame Frame;

typedef struct NewFrame {
    Frame* frame;
    int frame_id; // Absolute index of the frame (not mod n_frames).
} NewFrame;

typedef struct FrameRange {
    Frame* first; // NULL when everything is done.
    int n_frames; // >= 1 when first != NULL; frames are contiguous, in dump order.
} FrameRange;

EncoderBuffer* new_encoder_buffer(size_t frame_size, int n_frames, int n_sources);
void delete_encoder_buffer(EncoderBuffer* buffer);

NewFrame acquire_for_filling(EncoderBuffer* buffer, int source_id);
void release_from_filling(EncoderBuffer* buffer, Frame* frame, int source_id);
// Called once per source, after its last release_from_filling.
void source_finished(EncoderBuffer* buffer, int source_id);

// Returns NULL when there will be nothing more to process.
Frame* acquire_for_processing(EncoderBuffer* buffer);
void release_from_processing(EncoderBuffer* buffer, Frame* frame);

// Returnns {.first = NULL, .n_frames = 0} when there will be nothing more to dump.
FrameRange acquire_for_dumping(EncoderBuffer* buffer);
void release_from_dumping(EncoderBuffer* buffer, FrameRange range);

#endif

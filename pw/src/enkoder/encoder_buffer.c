#include "encoder_buffer.h"

#include <pthread.h>
#include <stdlib.h>

#include "err.h"

struct EncoderBuffer {
    int n_frames_in_buffer;
    size_t frame_size;
    Frame* frames;

    // Each frame (i.e. position in the frames array) goes through a cycle of
    // three stages:
    // 0 - filling
    // 1 - processing
    // 2 - dumping
    // Additionally, each stage has two substages, held in a boolean array:
    // false - ready for the next stage (not used)
    // true - currently used by a worker
    // At the beginning all frames are ready for stage 0, so stage 2 - ready.
    // Note that the specification imposes a simple structure of passing between
    // stages. Firstly, all three stages are separate, i.e. the contents of the
    // frames, when plotted by their frame_id, are divided into three continuous
    // segments representing the respective stages (substages can still mix).
    // The reasons for the separation of stages are different. Stage 0 and 1
    // are separated, because frames can be processed only after all previous
    // frames have been filled. Stages 1 and 2 are seperate, because frames
    // have to be dumped in order.
    int 
};

static Frame* frame_at(const EncoderBuffer* b, int slot)
{
    return (Frame*)(b->frames + (ptrdiff_t)slot * b->frame_size);
}

static int frame_to_slot(const EncoderBuffer* b, const Frame* frame)
{
    const char* p = (const char*)frame;
    ptrdiff_t offset = (p - b->frames);
    CHECK(offset >= 0 && offset < (ptrdiff_t)b->n_frames_in_buffer * (ptrdiff_t)b->frame_size,
        "Frame pointer is outside the buffer, offset bytes: %lld.", (long long)offset);
    CHECK(offset % b->frame_size == 0, "Frame offset %lld is not aligned to a frame size %lld.",
        (long long)offset, (long long)b->frame_size);
    return (int)(offset / b->frame_size);
}

EncoderBuffer* new_encoder_buffer(size_t frame_size, int n_frames, int n_sources)
{
    CHECK(frame_size > 0 && n_frames > 0 && n_sources > 0, "Invalid arguments.");

    EncoderBuffer* b = malloc(sizeof(EncoderBuffer));
    CHECK(b != NULL, "Out of memory.");

    *b = (EncoderBuffer) {
        .n_frames_in_buffer = n_frames,
        .frame_size = frame_size,
        .frames = calloc((size_t)n_frames, frame_size),
    };
    CHECK(b->frames != NULL, "Out of memory.");

    return b;
}

void delete_encoder_buffer(EncoderBuffer* b) { }

NewFrame acquire_for_filling(EncoderBuffer* b, int source_id)
{
    return (NewFrame) { .frame = NULL, .frame_id = 0 };
}

void release_from_filling(EncoderBuffer* b, Frame* frame, int source_id) { }

void source_finished(EncoderBuffer* b, int source_id) { }

Frame* acquire_for_processing(EncoderBuffer* b) { return NULL; }

void release_from_processing(EncoderBuffer* b, Frame* frame) { }

FrameRange acquire_for_dumping(EncoderBuffer* b)
{
    return (FrameRange) { .first = NULL, .n_frames = 0 };
}

void release_from_dumping(EncoderBuffer* b, FrameRange range) { }

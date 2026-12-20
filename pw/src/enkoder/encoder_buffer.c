#include "encoder_buffer.h"

#include <pthread.h>
#include <stdlib.h>
#include <stdbool.h>

#include "err.h"

struct EncoderBuffer {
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
    // have to be dumped in order. Also there is only one dumping worker, which
    // means that stage 2 - used may be viewed as a continuous segment, when
    // mapped onto an infinitely long frame array. All of this suggests a simple
    // implementation - a cyclic buffer, in which frame_ids are mapped dirrectly
    // onto array position, so the stages are cycliclly continuous segments of
    // the array and their lengths sum to n_frames_in_buffer. Transistions
    // between stages are also quite simple - either workers from the next stage
    // are waiting, in which case the first frames from the given stage are
    // transfered to the next stage immediately after they are released, or the
    // worker queue for the next stage is empty, in which case frames are marked
    // as ready after they are released. Note the three-fold symmetry; because
    // of this, much of the below code is reused.

    int n_frames_in_buffer;
    size_t frame_size;
    char* frames;
    bool* used;

    // Stage segments are represented by their start (ranges from 0 to
    // n_frames_in_buffer - 1) and length (lengths range from 0 to
    // n_frames_in_buffer and sum up to n_frames_in_buffer).
    int stage_starts[3];
    int stage_lengths[3];

    // Each stage needs to be guarded from simultaneous access to the
    // above data structures. For this each stage has its own mutex. Also each
    // stage has a worker queue and keeps track of its length.
    pthread_mutex_t stage_mutexes[3];
    pthread_cond_t worker_queues[3];
    int worker_queue_lengths[3];

    // The number of source workers, which still will be filling frames, needs
    // to be kept track of, so that workers from later stages may be notified
    // if there will be no more frames. Each stage also has a switch to remember
    // if there will be no more work in a given stage. These are guarded by the
    // respective mutexes.
    int n_active_sources;
    bool no_more_work[3];

    // The number of frame_ids (= the next frame id) needs to be kept track of
    // in order to assign new frame ids. Guarded by the stage 0 mutex.
    int next_frame_id;
};

static Frame* frame_at(const EncoderBuffer* b, int slot) {
    return (Frame*)(b->frames + (ptrdiff_t)slot * b->frame_size);
}

static int frame_to_slot(const EncoderBuffer* b, const Frame* frame) {
    const char* p = (const char*)frame;
    ptrdiff_t offset = (p - b->frames);
    CHECK(offset >= 0 && offset < (ptrdiff_t)b->n_frames_in_buffer * (ptrdiff_t)b->frame_size,
        "Frame pointer is outside the buffer, offset bytes: %lld.", (long long)offset);
    CHECK(offset % b->frame_size == 0, "Frame offset %lld is not aligned to a frame size %lld.",
        (long long)offset, (long long)b->frame_size);
    return (int)(offset / b->frame_size);
}

EncoderBuffer* new_encoder_buffer(size_t frame_size, int n_frames, int n_sources) {
    CHECK(frame_size > 0 && n_frames > 0 && n_sources > 0, "Invalid arguments.");

    EncoderBuffer* b = malloc(sizeof(EncoderBuffer));
    CHECK(b != NULL, "Out of memory.");

    *b = (EncoderBuffer) {
        .n_frames_in_buffer = n_frames,
        .frame_size = frame_size,
        .frames = calloc((size_t)n_frames, frame_size),
        .used = calloc((size_t)n_frames, sizeof(bool)),
        .n_active_sources = n_sources,
        .next_frame_id = 0
    };
    CHECK(b->frames != NULL, "Out of memory.");
    CHECK(b->used != NULL, "Out of memory.");

    for (int i = 0; i < 3; i++) {
        b->stage_starts[i] = 0;
        b->stage_lengths[i] = (i == 2) ? n_frames : 0;

        CHECK(pthread_mutex_init(b->stage_mutexes + i, NULL) == 0, 
            "Creation of mutex for stage %d failed.", i);
        CHECK(pthread_cond_init(b->worker_queues + i, NULL) == 0,
            "Creation of worker queue for stage %d failed.", i);
        b->worker_queue_lengths[i] = 0;

        b->no_more_work[i] = false;
    }

    return b;
}

void delete_encoder_buffer(EncoderBuffer* b) {
    free(b->frames);
    free(b->used);

    for (int i = 0; i < 3; i++) {
        pthread_mutex_destroy(b->stage_mutexes + i);
        pthread_cond_destroy(b->worker_queues + i);
    }

    free(b);
}

typedef struct AcquireData {
    Frame* first;
    int n_frames;
    int frame_id; // Only valid if acquire_for_filling.
} AcquireData;

AcquireData acquire(EncoderBuffer* b, int stage) {
    AcquireData result;

    // First check if stage 

    CHECK(pthread_mutex_lock(b->stage_mutexes + stage) == 0,
        "Failed to lock mutex during acquire for stage %d.", stage);

    if (b->no_more_work[stage]) {
        result.first = NULL;
        return result;
    }

    CHECK(pthread_mutex_unlock(b->stage_mutexes + stage) == 0,
        "Failed to unlock mutex during acquire for stage %d.", stage);
}

NewFrame acquire_for_filling(EncoderBuffer* b, int source_id) {
    AcquireData data = acquire(b, 0);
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

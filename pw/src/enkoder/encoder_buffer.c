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

    // One mutex for all data in the buffer.
    pthread_mutex_t* mutex;

    // Stage segments are represented by their start (ranges from 0 to
    // n_frames_in_buffer - 1) and length (lengths range from 0 to
    // n_frames_in_buffer and sum up to n_frames_in_buffer).
    int stage_starts[3];
    int stage_lengths[3];

    // Each stage has a worker queue and keeps track of its length.
    pthread_cond_t worker_queues[3];
    int queue_sizes[3];

    // The number of source workers, which still will be filling frames, needs
    // to be kept track of, so that workers from later stages may be notified
    // if there will be no more frames.
    int n_active_sources;

    // The number of frame_ids (= the next frame id) needs to be kept track of
    // in order to assign new frame ids. Guarded by the stage 0 mutex.
    int next_frame_id;
};

static const int STAGE_FILL = 0;
static const int STAGE_PROCESS = 1;
static const int STAGE_DUMP = 2;
static const int STAGE_NULL = 3;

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
        .mutex = malloc(sizeof(pthread_mutex_t)),
        .n_active_sources = n_sources,
        .next_frame_id = 0
    };

    CHECK(b->frames != NULL, "Out of memory.");
    CHECK(b->used != NULL, "Out of memory.");
    CHECK(b->mutex != NULL, "Out of memory.");

    CHECK(pthread_mutex_init(b->mutex, NULL) == 0, 
        "Creation of mutex for stage failed.");

    for (int i = 0; i < 3; i++) {
        b->stage_starts[i] = 0;
        b->stage_lengths[i] = (i == STAGE_DUMP) ? n_frames : 0;

        CHECK(pthread_cond_init(b->worker_queues + i, NULL) == 0,
            "Creation of worker queue for stage %d failed.", i);
        b->queue_sizes[i] = 0;
    }

    return b;
}

void delete_encoder_buffer(EncoderBuffer* b) {
    free(b->frames);
    free(b->used);
    pthread_mutex_destroy(b->mutex);

    for (int i = 0; i < 3; i++) {
        CHECK(pthread_cond_destroy(b->worker_queues + i) == 0,
            "Destruction of worker queue for stage %d failed.", i);
    }

    free(b);
}

bool there_will_be_work(EncoderBuffer* b, int stage) {
    // For a given stage, returns true if at some point in the future, frames
    // may be transfered into this stage. If not, then workers in this stage
    // have to be notified about this fact.
    // Assumes that the mutex is locked.

    if (b->n_active_sources > 0) return true;

    for (int i = 0; i < stage; i++) {
        if (b->stage_lengths[i] > 0) return true;
    }

    return false;
}

bool ready_for_next_worker(EncoderBuffer* b, int stage) {
    // Returns false if the a worker of the given stage should wait in the
    // respective queue instead of starting work immediately.
    // Assumes that the mutex is locked.

    int prev_stage = (stage + 2) % 3;
    
    return !there_will_be_work(b, stage) ||
        (!b->used[b->stage_starts[prev_stage]] &&
        b->stage_lengths[prev_stage] > 0);
}

int stage_to_signal_because_no_work(EncoderBuffer* b) {
    // Returns a stage in which a worker should be signaled, because there
    // will be no more work in that stage. If no such stage exists, returns 
    // STAGE_NULL.
    // Assumes that the mutex is locked.

    for (int stage = 0; stage < 3; stage++) {
        if (!there_will_be_work(b, stage) && b->queue_sizes[stage] > 0) {
            return stage;
        }
    }

    return STAGE_NULL;
}

typedef struct AcquireData {
    // Holds everything that require may need to return.

    Frame* first;
    int n_frames;
    int frame_id; // Only valid if acquire_for_filling.
} AcquireData;

AcquireData acquire(EncoderBuffer* b, int stage) {
    // A general function which does each acquire, based on the stage. Because
    // of the high symmetry, only a small part of the below code is conditional
    // on the value of stage (if stage == ...).

    AcquireData result;
    int prev_stage = (stage + 2) % 3;

    CHECK(pthread_mutex_lock(b->mutex) == 0,
        "Failed to lock mutex during acquire for stage %d.", stage);

    while (!ready_for_next_worker(b, stage)) {
        // Wait in the queue while the worker should wait. It should wait if
        // there will potentially be more work in the stage and frames are not
        // yet ready to be worked on in this stage.

        b->queue_sizes[stage]++;

        CHECK(pthread_cond_wait(b->worker_queues + stage, b->mutex) == 0,
            "Failed to wait in the worker queue during acquire for stage %d.",
            stage);
        
        b->queue_sizes[stage]--;
    }

    if (!there_will_be_work(b, stage)) {
        // Since we finished waiting, there are two possibilities. Either a
        // frame is available to be worked on, or there will be no more frames
        // to work on, which is the case handled in this if.

        // If there are more workers which should be notified about there being
        // no more work for them, then notify them.
        int next_to_signal = stage_to_signal_because_no_work(b);

        if (next_to_signal != STAGE_NULL) {
            CHECK(pthread_cond_signal(b->worker_queues + next_to_signal) == 0,
                "Failed to signal the next worker after finding out that there is no more work to be done in stage %d.",
                stage);
        }
        else {
            CHECK(pthread_mutex_unlock(b->mutex) == 0,
                "Failed to unlock mutex after finding out that there is no more work to be done in stage %d.",
                stage);
        }

        // Return the default values for no more frames to acquire.
        result.first = NULL;
        result.n_frames = 0;
        return result;
    }

    // Specific of filling stage - the frame_id needs to be returned..
    if (stage == STAGE_FILL) result.frame_id = b->next_frame_id++;

    // [range_start, range_finish) is the segment of the buffer which we return.
    // Note that range_start < range_finish, i.e. range_finish doesn't wrap
    // around when it reaches n_frames_in_buffer.
    int range_start = b->stage_starts[prev_stage];
    int range_finish = range_start + 1;
    b->used[range_start] = true;

    if (stage == STAGE_DUMP) {
        // Specific of dumping stage - the range should be extended as far as
        // possible, meaning as long as it doesn't extend beyond either the
        // buffer and the stage segment, and as long as the frames are ready.

        while (range_finish < b->n_frames_in_buffer && !b->used[range_finish] &&
            range_finish - range_start < b->stage_lengths[prev_stage]) {
            b->used[range_finish] = true;
            range_finish++;
        }
    }

    // Now move the border between stages by range_finish - range_start slots.
    int range_length = range_finish - range_start;

    // Not just range_finish, because range_finish may be past-the-end.
    b->stage_starts[prev_stage] = range_finish % b->n_frames_in_buffer;
    b->stage_lengths[prev_stage] -= range_length;

    b->stage_lengths[stage] += range_length;

    // Depending on whether another worker can begin work on the given stage,
    // we want to either signal this worker or unlock the mutex.

    if (b->queue_sizes[stage] > 0 && ready_for_next_worker(b, stage)) {
        CHECK(pthread_cond_signal(b->worker_queues + stage) == 0,
            "Failed to signal next worker in queue after acquire in stage %d.",
            stage);
    } else {
        CHECK(pthread_mutex_unlock(b->mutex) == 0,
            "Failed to unlock mutex after successful acquire for stage %d.", 
            stage);
    }

    result.first = frame_at(b, range_start);
    result.n_frames = range_length;

    return result;
}

void release(EncoderBuffer* b, int stage, FrameRange frame_range) {
    // A general function which does each release based on the stage. Because
    // of the high symmetry, the below code is not conditional on the value
    // of stage.

    int released_start = frame_to_slot(b, frame_range.first);
    int released_finish = released_start + frame_range.n_frames;
    int next_stage = (stage + 1) % 3;

    // Start with locking the mutex and marking all slots in the range as not
    // used.

    CHECK(pthread_mutex_lock(b->mutex) == 0,
        "Failed to lock mutex during release for stage %d.", stage);

    for (int slot = released_start; slot < released_finish; slot++) {
        b->used[slot] = false;
    }

    // It's possible that a worker may start working on some part of the range
    // immediately after it's released. If so, signal this worker. Otherwise
    // unlock the mutex.

    if (released_start == b->stage_starts[stage]) {
        CHECK(pthread_cond_signal(b->worker_queues + next_stage) == 0,
            "Failed to signal first worker in queue after release in stage %d.",
            stage);
    } else {
        CHECK(pthread_mutex_unlock(b->mutex) == 0,
            "Failed to unlock mutex after release for stage %d.", stage);
    }
}

NewFrame acquire_for_filling(EncoderBuffer* b, int source_id) {
    AcquireData data = acquire(b, STAGE_FILL);

    // Assume that a frame is always found for filling, meaning that
    // data.frame_id is valid.
    return (NewFrame) { .frame = data.first, .frame_id = data.frame_id };
}

void release_from_filling(EncoderBuffer* b, Frame* frame, int source_id) {
    release(b, STAGE_FILL, (FrameRange) { frame, 1 });
}

void source_finished(EncoderBuffer* b, int source_id) {
    CHECK(pthread_mutex_lock(b->mutex) == 0,
        "Failed to acquire mutex when source %d finished.", source_id);

    b->n_active_sources--;

    // If a worker should be signaled about how there will be no more work, then
    // signal him. Otherwise unlock the mutex.
    int stage_to_signal = stage_to_signal_because_no_work(b);

    if (stage_to_signal != STAGE_NULL) {
        CHECK(pthread_cond_signal(b->worker_queues + stage_to_signal) == 0,
            "Failed to signal first worker when source %d finished.", 
            source_id);
    } else {
        CHECK(pthread_mutex_unlock(b->mutex), 
            "Failed to unlock mutex when source %d finished.", source_id);
    }
}

Frame* acquire_for_processing(EncoderBuffer* b) {
    return acquire(b, STAGE_PROCESS).first;
}

void release_from_processing(EncoderBuffer* b, Frame* frame) {
    release(b, STAGE_PROCESS, (FrameRange) { frame, 1 });
}

FrameRange acquire_for_dumping(EncoderBuffer* b) {
    AcquireData data = acquire(b, STAGE_DUMP);

    return (FrameRange) { data.first, data.n_frames };
}

void release_from_dumping(EncoderBuffer* b, FrameRange range) {
    release(b, STAGE_DUMP, range);
}

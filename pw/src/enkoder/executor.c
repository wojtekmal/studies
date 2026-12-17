#include "executor.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>

#include "encoder_buffer.h"
#include "err.h"

typedef struct Shared {
    EncoderBuffer* buffer;
    const ExecutorConfig* config;
    const ExecutorCallbacks* callbacks;
} Shared;

typedef struct SourceArgs {
    const Shared* shared;
    int source_id;
} SourceArgs;

static void* source_thread(void* arg)
{
    EncoderBuffer* buffer = ((SourceArgs*)arg)->shared->buffer;
    const ExecutorCallbacks* cb = ((SourceArgs*)arg)->shared->callbacks;
    const int source_id = ((SourceArgs*)arg)->source_id;
    free(arg);

    bool one_more_frame = true;
    for (int i = 0; one_more_frame; i++) {
        NewFrame new_frame = acquire_for_filling(buffer, source_id);
        cb->fill(cb->ctx, source_id, i, new_frame);
        release_from_filling(buffer, new_frame.frame, source_id);
        one_more_frame = cb->after_fill(cb->ctx, source_id, i);
    }
    source_finished(buffer, source_id);

    return NULL;
}

static void* worker_thread(void* arg)
{
    const Shared* shared = (const Shared*)arg;
    const ExecutorCallbacks* cb = shared->callbacks;

    while (true) {
        Frame* frame = acquire_for_processing(shared->buffer);
        if (frame == NULL)
            break; // No more frames to process, exit the thread.
        cb->process(cb->ctx, frame);
        release_from_processing(shared->buffer, frame);
        cb->after_process(cb->ctx);
    }

    return NULL;
}

static void* sink_thread(void* arg)
{
    const Shared* shared = (const Shared*)arg;
    const ExecutorCallbacks* cb = shared->callbacks;

    while (true) {
        FrameRange range = acquire_for_dumping(shared->buffer);
        if (range.first == NULL)
            break; // No more frames to dump, exit the thread.
        cb->dump(cb->ctx, range);
        release_from_dumping(shared->buffer, range);
        cb->after_dump(cb->ctx, range.n_frames);
    }

    return NULL;
}

void run_executor(const ExecutorConfig* config, const ExecutorCallbacks* callbacks)
{
    EncoderBuffer* buffer
        = new_encoder_buffer(config->frame_size, config->n_frames_in_buffer, config->n_sources);
    Shared shared = { .buffer = buffer, .config = config, .callbacks = callbacks };

    pthread_t* source_threads = calloc((size_t)config->n_sources, sizeof(pthread_t));
    pthread_t* worker_threads = calloc((size_t)config->n_workers, sizeof(pthread_t));
    pthread_t sink;
    CHECK(source_threads != NULL && worker_threads != NULL, "Out of memory.");

    for (int i = 0; i < config->n_sources; i++) {
        SourceArgs* args = malloc(sizeof(SourceArgs));
        CHECK(args != NULL, "Out of memory.");
        *args = (SourceArgs) { .shared = &shared, .source_id = i };
        ASSERT_ZERO(pthread_create(&source_threads[i], NULL, source_thread, args));
    }
    for (int i = 0; i < config->n_workers; i++)
        ASSERT_ZERO(pthread_create(&worker_threads[i], NULL, worker_thread, &shared));
    ASSERT_ZERO(pthread_create(&sink, NULL, sink_thread, &shared));

    for (int i = 0; i < config->n_sources; i++)
        ASSERT_ZERO(pthread_join(source_threads[i], NULL));
    for (int i = 0; i < config->n_workers; i++)
        ASSERT_ZERO(pthread_join(worker_threads[i], NULL));
    ASSERT_ZERO(pthread_join(sink, NULL));

    free(worker_threads);
    free(source_threads);
    delete_encoder_buffer(shared.buffer);
}

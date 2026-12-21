#include <limits.h>
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>
#include <time.h>
#include <unistd.h>

#include "err.h"
#include "executor.h"

#define N_SOURCES 3
#define N_WORKERS 10

typedef enum frame_state {
    EMPTY = 6,
    FILLING = 10,
    FILLED = 13,
    PROCESSING = 21,
    PROCESSED = 28,
    DUMPING = 37,
} frame_state_t;

typedef struct test_params {
    int n_frames[N_SOURCES];
    int t_fill[N_SOURCES];
    int t_proc;
    int t_dump;
    int bufsize;
} params_t;

// Example concrete frame structure.
struct Frame {
    int source_id;
    int frame_id; // Index of frame (as returned by acquire_for_filling).
    atomic_int state;
    char data[1024]; // Example payload (unused).
};

// Context for the example.
struct ExampleContext {
    int n_sources;
    int next_frame_id; // Expected next dumped frame_id.
    atomic_int next_worker_id;
    int worker_stats[N_WORKERS];
    params_t params;
    int dump_count;
    // frame_id currently being filled + 1
    // value of 0 means that this source is currently idle
    atomic_int filling_state[N_SOURCES];
    int last_frame_id[N_SOURCES];
};
typedef struct ExampleContext ExampleContext;

static inline void change_state(Frame* frame, frame_state_t prev, frame_state_t next)
{
    frame_state_t actual = atomic_exchange(&frame->state, next);
    CHECK(actual == prev, "bad state transition: expected %d -> %d, got %d", prev, next, actual);
}

static inline int get_max_processable(ExampleContext* ctx)
{
    int result = INT_MAX;
    for (int i = 0; i < N_SOURCES; i++) {
        int value = atomic_load(&ctx->filling_state[i]);
        if (value == 0)
            continue;
        if (value - 1 < result)
            result = value - 1;
    }
    return result;
}

static inline void maybe_usleep(useconds_t usec)
{
    if (usec)
        usleep(usec);
}

static void example_fill(void* ctx, int source_id, int index, NewFrame new_frame)
{
    ExampleContext* c = (ExampleContext*)ctx;
    // We don't check that state is empty here, because the buffer is
    // under no obligation to guarantee that. As far as we know, the frame
    // is uninitialized memory right now.
    atomic_store(&new_frame.frame->state, FILLING);
    int prev = atomic_exchange(&c->filling_state[source_id], new_frame.frame_id + 1);
    CHECK(prev == 0, "multiple instances of the same source???");
#ifdef LOGGING
    fprintf(stderr, "[source %d] filling frame %d into buffer %d\n", source_id, index,
        new_frame.frame_id);
#endif
    new_frame.frame->source_id = source_id;
    new_frame.frame->frame_id = new_frame.frame_id;
    maybe_usleep(c->params.t_fill[source_id]);
    change_state(new_frame.frame, FILLING, FILLED);
    c->last_frame_id[source_id] = new_frame.frame_id;
    CHECK(atomic_exchange(&c->filling_state[source_id], 0) == new_frame.frame_id + 1,
        "multiple instances of the same source???");
}

static bool example_after_fill(void* ctx, int source_id, int index)
{
    return index + 1 < ((const ExampleContext*)ctx)->params.n_frames[source_id];
}

thread_local int worker_id = -1;

static void example_process(void* ctx, Frame* frame)
{
    ExampleContext* c = (ExampleContext*)ctx;
    if (worker_id == -1) {
        worker_id = atomic_fetch_add(&c->next_worker_id, 1);
    }

    int max_proc = get_max_processable(c);
    CHECK(frame->frame_id < max_proc,
        "processing frame %d while earlier frames are still being filled"
        " (only frames with id < %d are OK for processing)",
        frame->frame_id, max_proc);

    change_state(frame, FILLED, PROCESSING);
#ifdef LOGGING
    fprintf(stderr, "[process] processing frame %d\n", frame->frame_id);
#endif
    c->worker_stats[worker_id]++;
    frame->frame_id = -frame->frame_id;
    maybe_usleep(c->params.t_proc);
    change_state(frame, PROCESSING, PROCESSED);
}

static void example_dump(void* ctx, FrameRange range)
{
    ExampleContext* c = (ExampleContext*)ctx;
    c->dump_count++;

#ifdef LOGGING
    fprintf(stderr, "[dump] dumping %d consecutive frames\n", range.n_frames);
#endif
    for (int k = 0; k < range.n_frames; k++) {
        Frame* frame = &range.first[k];
        change_state(frame, PROCESSED, DUMPING);
        CHECK(frame->source_id >= 0 && frame->source_id < c->n_sources, "Bad source id %d",
            frame->source_id);
        CHECK(frame->frame_id == -c->next_frame_id, "Expected frame_id %d, got %d",
            c->next_frame_id, frame->frame_id);
        c->next_frame_id++;
    }
    maybe_usleep(c->params.t_dump);
    for (int k = 0; k < range.n_frames; k++) {
        Frame* frame = &range.first[k];
        change_state(frame, DUMPING, EMPTY);
    }
}

void run_test(params_t params)
{
    struct timespec start_time;
    ASSERT_SYS_OK(clock_gettime(CLOCK_MONOTONIC, &start_time));
    const ExecutorConfig config = {
        .frame_size = sizeof(Frame),
        .n_frames_in_buffer = params.bufsize,
        .n_sources = N_SOURCES,
        .n_workers = N_WORKERS,
    };

    ExampleContext ctx = {
        .n_sources = config.n_sources,
        .next_frame_id = 0,
        .next_worker_id = 0,
        .worker_stats = { 0 },
        .params = params,
        .dump_count = 0,
        .filling_state = { 0 },
    };

    const ExecutorCallbacks callbacks = {
        .ctx = &ctx,
        .fill = example_fill,
        .after_fill = example_after_fill,
        .process = example_process,
        .after_process = noop_after_process,
        .dump = example_dump,
        .after_dump = noop_after_dump,
    };

    run_executor(&config, &callbacks);

    int expected_total = 0;
    for (int i = 0; i < N_SOURCES; i++) {
        expected_total += params.n_frames[i];
    }

    CHECK(ctx.next_frame_id == expected_total, "Expected %d frames dumped, got %d", expected_total,
        ctx.next_frame_id);

    struct timespec end_time;
    ASSERT_SYS_OK(clock_gettime(CLOCK_MONOTONIC, &end_time));

    time_t elapsed_sec = end_time.tv_sec - start_time.tv_sec;
    long elapsed_nsec = end_time.tv_nsec - start_time.tv_nsec;
    if (elapsed_nsec < 0) {
        elapsed_nsec += 1000000000;
        elapsed_sec--;
    }
    int elapsed_ms = elapsed_nsec / 1000000;
    printf("OK: %d frames dumped. (%ld.%03d s)\n", ctx.next_frame_id, elapsed_sec, elapsed_ms);

    printf("work spread:");
    for (int i = 0; i < N_WORKERS; i++) {
        printf(" %d", ctx.worker_stats[i]);
    }
    printf("\nlast frame ID per source:");
    for (int i = 0; i < N_SOURCES; i++) {
        printf(" %d", ctx.last_frame_id[i]);
    }
    printf("\ndumped in %d chunks (avg %f per chunk)\n\n", ctx.dump_count,
        (float)ctx.next_frame_id / ctx.dump_count);
}

params_t uniform_params(int bufsize, int n_frames, int t_fill, int t_proc, int t_dump)
{
    printf("uniform_params: bufsize = %d, n_frames = %d, t_fill = %d us, "
           "t_proc = %d us, t_dump = %d us\n",
        bufsize, n_frames, t_fill, t_proc, t_dump);
    params_t p;
    p.bufsize = bufsize;
    for (int i = 0; i < N_SOURCES; i++) {
        p.n_frames[i] = n_frames;
        p.t_fill[i] = t_fill;
    }
    p.t_proc = t_proc;
    p.t_dump = t_dump;
    return p;
}

params_t varying_params(int bufsize, int n_frames, int t_fill, int t_proc, int t_dump, int scale)
{
    printf("varying_params: bufsize = %d, n_frames = %d, t_fill = %d us, "
           "t_proc = %d us, t_dump = %d us, scale = %d\n",
        bufsize, n_frames, t_fill, t_proc, t_dump, scale);
    params_t p;
    p.bufsize = bufsize;
    for (int i = 0; i < N_SOURCES; i++) {
        p.n_frames[i] = n_frames;
        p.t_fill[i] = t_fill;
        printf("  source %d: n_frames = %d, t_fill = %d us\n", i, p.n_frames[i], p.t_fill[i]);
        if (n_frames < scale) {
            scale = 1;
        }
        n_frames /= scale;
        t_fill *= scale;
    }
    p.t_proc = t_proc;
    p.t_dump = t_dump;
    return p;
}

int main(void)
{
    run_test(uniform_params(100, 1000, 500, 50, 5000));
    run_test(uniform_params(100, 1000, 500, 500, 500));
    run_test(uniform_params(100, 1000, 500, 5000, 500));
    run_test(uniform_params(100, 1000, 500, 50, 0));
    run_test(uniform_params(100, 10000, 0, 0, 0));
    run_test(uniform_params(100, 10000, 0, 0, 1000));
    run_test(varying_params(100, 1000, 1000, 500, 5000, 2));
    run_test(varying_params(100, 1000, 1000, 500, 5000, 5));
    run_test(uniform_params(100, 100000, 0, 0, 0));
    run_test(uniform_params(10, 10000, 0, 0, 0));
    run_test(uniform_params(2, 1000, 0, 0, 0));
    run_test(uniform_params(1, 1000, 0, 0, 0));

    puts("pro tip: try compiling with -fsanitize=thread to make sure");
    puts("you didn't forget to lock a mutex somewhere");
    puts("(add it to CMAKE_C_FLAGS in CMakeLists.txt)");
    puts("(-fsanitize=address and -fsanitize=undefined might also be useful)");
    return 0;
}

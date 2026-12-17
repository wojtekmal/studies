#include <stdio.h>

#include "err.h"
#include "executor.h"

// Example concrete frame structure.
struct Frame {
    int source_id;
    int frame_id; // Index of frame (as returned by acquire_for_filling).
    char data[1024]; // Example payload (unused).
};

// Context for the example.
struct ExampleContext {
    int n_sources;
    int n_frames_per_source;
    int next_frame_id; // Expected next dumped frame_id.
};
typedef struct ExampleContext ExampleContext;

static void example_fill(void* ctx, int source_id, int index, NewFrame new_frame)
{
    *new_frame.frame = (Frame) {
        .source_id = source_id,
        .frame_id = new_frame.frame_id,
    };
}

static bool example_after_fill(void* ctx, int source_id, int index)
{
    return index + 1 < ((const ExampleContext*)ctx)->n_frames_per_source;
}

static void example_process(void* ctx, Frame* frame)
{
    frame->frame_id = -frame->frame_id;
}

static void example_dump(void* ctx, FrameRange range)
{
    ExampleContext* c = (ExampleContext*)ctx;

    for (int k = 0; k < range.n_frames; k++) {
        const Frame* frame = &range.first[k];
        CHECK(frame->source_id >= 0 && frame->source_id < c->n_sources, "Bad source id %d",
            frame->source_id);
        CHECK(frame->frame_id == -c->next_frame_id, "Expected frame_id %d, got %d",
            c->next_frame_id, frame->frame_id);
        c->next_frame_id++;
    }
}

int main(void)
{
    const ExecutorConfig config = {
        .frame_size = sizeof(Frame),
        .n_frames_in_buffer = 100,
        .n_sources = 2,
        .n_workers = 10,
    };

    ExampleContext ctx = {
        .n_sources = config.n_sources,
        .n_frames_per_source = 1000,
        .next_frame_id = 0,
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

    CHECK(ctx.next_frame_id == ctx.n_sources * ctx.n_frames_per_source,
        "Expected %d frames dumped, got %d", ctx.n_sources * ctx.n_frames_per_source,
        ctx.next_frame_id);

    printf("OK: %d frames dumped.\n", ctx.next_frame_id);

    return 0;
}

/* Include the generated movie demux to exercise AU boundaries and queue retries. */
#include "psmf_producer.c"
#include <assert.h>

static void expect_block(SrPsmfProducer *producer, int64_t expected) {
    SrPsmfAu block;
    assert(emit_au(producer, SR_PSMF_AU_AUDIO, 16));
    assert(queue_pop(&producer->queue[SR_PSMF_AU_AUDIO], &block));
    assert(block.has_pts == (expected != 0));
    assert(block.raw_pts == expected);
    sr_psmf_au_release(&block);
}

static void check_clock(int movie) {
    SrPsmfProducer *producer = movie ? loa_movie_audio_demux() : sr_psmf_producer_open_stream(0);
    assert(producer);
    Track *track = &producer->track[SR_PSMF_AU_AUDIO];
    unsigned char bytes[32] = {0};
    assert(track_append(track, bytes, 8, 0, 1, 0, 0, 0, 0));
    assert(track_append(track, bytes, 4, 0, 1, 0, 85069, 0, 0));
    assert(track_append(track, bytes, 4, 0, 1, 0, 86000, 0, 0));
    assert(track_append(track, bytes, 32, 0, 1, 0, 97608, 0, 0));
    /* A full queue must leave both the head and its timestamps intact. */
    producer->queue[SR_PSMF_AU_AUDIO].count = SR_PSMF_QUEUE_DEPTH;
    assert(!emit_au(producer, SR_PSMF_AU_AUDIO, 16));
    producer->queue[SR_PSMF_AU_AUDIO].count = 0;
    assert(track->head == 0 && track->mark[1].has_pts);
    if (movie) {
        expect_block(producer, 85069);
    } else {
        SrPsmfAu first;
        assert(emit_au(producer, SR_PSMF_AU_AUDIO, 16));
        assert(queue_pop(&producer->queue[SR_PSMF_AU_AUDIO], &first));
        assert(first.has_pts && first.raw_pts == 0);
        sr_psmf_au_release(&first);
    }
    expect_block(producer, 97608); /* mark at the exclusive end of the first block */
    expect_block(producer, 0);     /* a later block in the same packet */
    sr_psmf_producer_close(producer);
}

int main(void) {
    check_clock(1);
    check_clock(0);
    return 0;
}

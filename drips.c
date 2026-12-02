#include "drips.h"

#include <stddef.h>

enum { DRIP_NS = 1000000000ull };

int drip_init(drip *bucket, uint64_t rate_per_sec, uint64_t burst, uint64_t now_ns) {
    if (bucket == NULL || rate_per_sec == 0 || burst == 0) {
        return -1;
    }
    bucket->tokens = burst;
    bucket->rate = rate_per_sec;
    bucket->burst = burst;
    bucket->last_ns = now_ns;
    return 0;
}

static uint64_t add_capped(uint64_t have, uint64_t add, uint64_t cap) {
    if (add >= cap || have >= cap - add) {
        return cap;
    }
    return have + add;
}

static void refill(drip *bucket, uint64_t now_ns) {
    uint64_t elapsed;
    uint64_t whole;
    uint64_t extra;
    uint64_t rate_whole;
    uint64_t rate_remainder;

    if (now_ns <= bucket->last_ns || bucket->rate == 0 || bucket->burst == 0) {
        return;
    }
    elapsed = now_ns - bucket->last_ns;
    bucket->last_ns = now_ns;

    whole = elapsed / DRIP_NS;
    if (whole != 0 && bucket->rate > bucket->burst / whole) {
        bucket->tokens = bucket->burst;
        return;
    }
    bucket->tokens = add_capped(bucket->tokens, whole * bucket->rate, bucket->burst);

    rate_whole = bucket->rate / DRIP_NS;
    rate_remainder = bucket->rate % DRIP_NS;
    extra = (elapsed % DRIP_NS) * rate_whole
          + ((elapsed % DRIP_NS) * rate_remainder) / DRIP_NS;
    bucket->tokens = add_capped(bucket->tokens, extra, bucket->burst);
}

int drip_take(drip *bucket, uint64_t now_ns, uint64_t n) {
    if (bucket == NULL || bucket->rate == 0 || bucket->burst == 0) {
        return -1;
    }
    refill(bucket, now_ns);
    if (n > bucket->tokens) {
        return -1;
    }
    bucket->tokens -= n;
    return 0;
}

uint64_t drip_tokens(const drip *bucket) {
    return bucket == NULL ? 0 : bucket->tokens;
}

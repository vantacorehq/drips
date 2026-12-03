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
    bucket->fractional = 0;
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
    uint64_t fraction_ns;
    uint64_t whole_add;
    uint64_t fractional_add;
    uint64_t fractional_product;
    uint64_t rate_whole;
    uint64_t rate_remainder;
    uint64_t available;

    if (now_ns <= bucket->last_ns || bucket->rate == 0 || bucket->burst == 0) {
        return;
    }
    elapsed = now_ns - bucket->last_ns;
    bucket->last_ns = now_ns;

    /* Time spent at capacity must not accumulate credit for later spending. */
    if (bucket->tokens >= bucket->burst) {
        bucket->tokens = bucket->burst;
        bucket->fractional = 0;
        return;
    }

    whole = elapsed / DRIP_NS;
    if (whole != 0 && bucket->rate > bucket->burst / whole) {
        bucket->tokens = bucket->burst;
        bucket->fractional = 0;
        return;
    }
    whole_add = whole * bucket->rate;
    available = bucket->burst - bucket->tokens;
    if (whole_add >= available) {
        bucket->tokens = bucket->burst;
        bucket->fractional = 0;
        return;
    }
    bucket->tokens += whole_add;

    fraction_ns = elapsed % DRIP_NS;
    rate_whole = bucket->rate / DRIP_NS;
    rate_remainder = bucket->rate % DRIP_NS;

    /* Carry the sub-token numerator so frequent calls cannot discard time. */
    fractional_add = fraction_ns * rate_whole;
    fractional_product = fraction_ns * rate_remainder + bucket->fractional;
    if (fractional_add > UINT64_MAX - fractional_product / DRIP_NS) {
        fractional_add = UINT64_MAX;
    } else {
        fractional_add += fractional_product / DRIP_NS;
    }

    available = bucket->burst - bucket->tokens;
    if (fractional_add >= available) {
        bucket->tokens = bucket->burst;
        bucket->fractional = 0;
    } else {
        bucket->tokens += fractional_add;
        bucket->fractional = fractional_product % DRIP_NS;
    }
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

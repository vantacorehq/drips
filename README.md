<p align="center"><img src="banner.svg" alt="drips" width="100%"></p>

# drips

Token bucket in C. You pass the time. The bucket does not read a clock and does not allocate.

`drip_init` fills the bucket to `burst`. `drip_take` adds tokens for the elapsed nanoseconds, capped at `burst`, then subtracts `n`. If there are not enough tokens after refill, it returns `-1` without subtracting the requested tokens; the refill itself is retained.

```c
drip bucket;
drip_init(&bucket, 10, 4, now_ns);   /* 10 tokens/sec, burst 4 */
if (drip_take(&bucket, now_ns, 1) != 0) {
    /* refuse the call */
}
```

Fractional refill credit is carried across calls, so frequent sub-token intervals are not lost. Time spent at capacity does not accumulate extra credit. A clock that jumps backwards does not mint tokens. `n == 0` only refills. A take larger than `burst` never succeeds.

```
make test
```

MIT.

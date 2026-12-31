#include "pairs.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Replay s = {0};
    Row r = {{'X',5,22}, {'X',5,10}, {'X',5,13}};
    Decision d = step(&s, r);
    assert(d.verdict == PUBLISH && d.age[V] == 12 && d.age[I] == 9 && d.skew == 3);
    d = step(&s, r);
    assert(d.verdict == REPEATED && d.stream == V);
    r.request.generation = r.voltage.generation = 6;
    r.current.us = 0;
    d = step(&s, r);
    assert(d.verdict == REPEATED && d.stream == I && s.last[0] == 5);
    r.current = (Tag){0};
    assert(step(&s, r).verdict == STALLED && drained(&s));
    r.current = (Tag){'X',7,12};
    assert(step(&s, r).verdict == GENERATION);
    r.current = (Tag){'X',6,14};
    d = step(&s, r);
    assert(d.verdict == SKEW && d.skew == 4);
    r.current.us = 23;
    assert(step(&s, r).verdict == AGE);
    r.current.us = 13;
    r.request.us = 23;
    assert(step(&s, r).verdict == AGE);
    r.request.us = 22;
    assert(step(&s, r).verdict == PUBLISH);

    Replay pending = {0};
    Row hold = {{0}, {'Y',1,90}, {0}};
    assert(step(&pending, hold).verdict == QUEUED);
    Row next = {{'X',1,99}, {'X',1,94}, {'X',1,95}};
    d = step(&pending, next);
    assert(d.verdict == CHANNEL && d.stream == V && !drained(&pending));
    next.voltage = (Tag){0};
    next.current.us = 96;
    d = step(&pending, next);
    assert(d.verdict == PUBLISH && d.age[I] == 3 && drained(&pending));
    assert(step(&pending, hold).verdict == QUEUED);
    assert(step(&pending, hold).verdict == QUEUED);
    assert(step(&pending, hold).verdict == FULL);
    puts("PASS");
}

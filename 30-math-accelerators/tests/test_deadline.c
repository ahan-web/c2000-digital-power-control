#include "deadline.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    Sample rows[4];
    memcpy(rows, normal, sizeof rows);
    Review r = review(rows, 4);
    assert(!r.issues && r.mean_base == 8 && r.mean_trial == 5);
    assert(r.min_slack == 4 && r.max_error == 2);
    rows[1].trial_ticks = 11;
    r = review(rows, 4);
    assert(r.issues == TRIAL_TIME && r.first_bad_tick == 2);
    assert(r.mean_trial == 6.25 && r.min_slack == -1);
    rows[1] = normal[1];
    rows[1].candidate = 8000000;
    r = review(rows, 4);
    assert(r.issues == BRANCH && r.max_error == 2 && r.first_bad_tick == 2);

    Sample s = normal[0];
    s.candidate += 8;
    assert(review(&s, 1).issues == 0);
    ++s.candidate;
    assert(review(&s, 1).issues == ERROR_LIMIT);
    s.reference = s.candidate = 8000000;
    s.base_ticks = s.budget;
    assert(review(&s, 1).issues == BASE_TIME);
    s.base_ticks = 0;
    s.trial_ticks = s.budget;
    assert(review(&s, 1).issues == TRIAL_TIME);
    s.trial_ticks = -1;
    assert(review(&s, 1).issues == TRIAL_TIME);
    s.trial_ticks = 0;
    assert(!review(&s, 1).issues);
    s.reference = INT32_MIN + 1;
    s.candidate = INT32_MAX;
    r = review(&s, 1);
    assert(r.max_error == 4294967294LL && r.issues == (BRANCH | ERROR_LIMIT));
    s.reference = INT32_MIN;
    assert(review(&s, 1).issues == NONFINITE);
    assert(review(normal + 1, 3).issues == ORDER);
    assert(review(NULL, 0).issues == INVALID_INPUT);
    assert(review(NULL, 1).issues == INVALID_INPUT);
    rows[0].base_ticks = 10;
    rows[2].candidate = INT32_MIN;
    r = review(rows, 4);
    assert(r.issues == NONFINITE && r.first_bad_tick == 3);
    puts("PASS");
}

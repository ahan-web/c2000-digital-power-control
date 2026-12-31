#ifndef PATHS_H
#define PATHS_H

enum Layout { SINGLE, SOURCE, DRAIN };
enum State { UNKNOWN, OFF, ON, SHORT, ABSENT };
enum Direction { LR = 1, RL = 2 };
enum Demand { NEITHER = 0, FORWARD = LR, BOTH = LR | RL };

typedef struct {
    enum Layout layout;
    enum State q1, q2;
    enum Demand require;
} Switch;

typedef struct {
    int paths;  /* Direction mask, or -1 for insufficient evidence. */
    unsigned mismatch;
} Result;

extern const Switch normal[5];
Result evaluate(Switch row);

#endif

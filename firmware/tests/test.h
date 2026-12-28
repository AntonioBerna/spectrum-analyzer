#pragma once

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// Minimal test support: the first failed check stops the program
#define CHECK(condition)                                                     \
  do {                                                                       \
    if (!(condition)) {                                                      \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);            \
      exit(EXIT_FAILURE);                                                    \
    }                                                                        \
  } while (0)

#define CHECK_NEAR(actual, expected, tolerance)                              \
  do {                                                                       \
    double a_ = (actual), e_ = (expected);                                   \
    if (!(fabs(a_ - e_) <= (tolerance))) {                                   \
      printf("FAIL %s:%d: %s is %g, not %g\n", __FILE__, __LINE__, #actual, a_, e_); \
      exit(EXIT_FAILURE);                                                    \
    }                                                                        \
  } while (0)

#define RUN(test)               \
  do {                          \
    test();                     \
    printf("  ok %s\n", #test); \
  } while (0)

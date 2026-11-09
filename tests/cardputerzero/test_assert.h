#ifndef M8C_CP0_TEST_ASSERT_H
#define M8C_CP0_TEST_ASSERT_H

#include <stdio.h>
#include <stdlib.h>

#define CHECK_TRUE(expr)                                                     \
  do {                                                                       \
    if (!(expr)) {                                                           \
      fprintf(stderr, "%s:%d: CHECK_TRUE failed: %s\n", __FILE__, __LINE__, \
              #expr);                                                        \
      exit(EXIT_FAILURE);                                                    \
    }                                                                        \
  } while (0)

#define CHECK_FALSE(expr) CHECK_TRUE(!(expr))

#define CHECK_EQ_U32(expected, actual)                                       \
  do {                                                                       \
    const unsigned long check_expected = (unsigned long)(expected);          \
    const unsigned long check_actual = (unsigned long)(actual);              \
    if (check_expected != check_actual) {                                    \
      fprintf(stderr,                                                        \
              "%s:%d: expected %lu, got %lu (%s)\n", __FILE__, __LINE__,     \
              check_expected, check_actual, #actual);                        \
      exit(EXIT_FAILURE);                                                    \
    }                                                                        \
  } while (0)

#endif


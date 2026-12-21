#pragma once
#include "exception.h"

// Runtime validation of parameters passed into the library.
// Enabled by the LEXBOR_HARDENED compile definition (on for Debug builds by
// default, see top-level CMakeLists); compiles away otherwise.
#ifdef LEXBOR_HARDENED

// Null / invalid object pointer.
#define LEXBOR_CHECK(cond)                                                       \
  do {                                                                           \
    if (!(cond)) {                                                               \
      throw lexbor::exception(LXB_STATUS_ERROR_OBJECT_IS_NULL);                  \
    }                                                                            \
  } while (0)

// Invalid argument value (empty string, out-of-range index, ...).
#define LEXBOR_CHECK_ARG(cond)                                                   \
  do {                                                                           \
    if (!(cond)) {                                                               \
      throw lexbor::exception(LXB_STATUS_ERROR_WRONG_ARGS);                      \
    }                                                                            \
  } while (0)

#else

#define LEXBOR_CHECK(cond) ((void)0)
#define LEXBOR_CHECK_ARG(cond) ((void)0)

#endif
#ifndef AMIGA_TEST_H
#define AMIGA_TEST_H

/* All translation units, including the runner, must use the same lengths.
 * Short histories do not limit call_count. Override with compiler flags. */
#ifndef FFF_ARG_HISTORY_LEN
#define FFF_ARG_HISTORY_LEN 4
#endif
#ifndef FFF_CALL_HISTORY_LEN
#define FFF_CALL_HISTORY_LEN 8
#endif
#include "unity_fixture.h"
#include "fff.h"

#endif

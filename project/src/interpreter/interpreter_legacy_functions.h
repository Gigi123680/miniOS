#pragma once
#include "../log/log.h"
#include "../scheduler/scheduler.h"

#ifdef __cplusplus
extern "C" {
#endif

int exec_A2(char **scripts, POLICIES policy, bool background_mode);

int source_A2(char *script);

int old_source(char *script);

#ifdef __cplusplus
}
#endif

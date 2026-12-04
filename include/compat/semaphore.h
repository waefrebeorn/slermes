#ifndef SLERMES_SEMAPHORE_COMPAT_H
#define SLERMES_SEMAPHORE_COMPAT_H

/* The toolchain's <semaphore.h> is winpthreads': sem_t there is a void* and the sem_* signatures
 * describe its DLL. slermes' pthread layer defines sem_t as an opaque initialisable struct, so this
 * shim points <semaphore.h> at the same declarations everything else uses. Without it, any file that
 * includes both gets conflicting types -- which is exactly what happened first. */

#include "pthread.h"

#endif

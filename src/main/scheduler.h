/* scheduler.h - the ~16 ms Handler tick that resumes threads parked in wait() / task.wait(). */
#pragma once
#include <jni.h>

namespace cork {

void scheduleIfNeeded(JNIEnv *env);   /* post a tick if anything is waiting and none is pending */
void schedTick(JNIEnv *env);          /* the tick itself (act(11) from the Tick class) */
void stopAll(JNIEnv *env);            /* Stop button: forget every waiting script */

}  // namespace cork

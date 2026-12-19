/* console.h - copies the VM's pending output into the Console tab. */
#pragma once
#include <jni.h>

namespace cork {

/* push everything the script printed into the console TextView (one append per run) */
void conFlush(JNIEnv *env);

}  // namespace cork

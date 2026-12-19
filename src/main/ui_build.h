/* ui_build.h - builds the floating button and the whole panel (tabs, editor, console). */
#pragma once
#include <jni.h>

namespace cork {

/* returns 1 on success; fills the global references in state.h */
int build(JNIEnv *env, jobject ctx0);

}  // namespace cork

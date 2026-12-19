/* anim.h - panel / tab animations and the "reset to a clean state" helpers. */
#pragma once
#include <jni.h>

namespace cork {

/* snap every page + the selector bar to the current tab (no animation) */
void resetPages(JNIEnv *env);
/* reset panel to its normal, fully visible state */
void panelFinal(JNIEnv *env);
/* animate scale + alpha of a view; endAct (optional Runnable) runs when finished */
void animTo(JNIEnv *env, jobject v, double sx, double sy, double al, jlong dur, jobject endAct);
/* selector bar slides to the new tab, content scrolls from the old page to the new one */
void switchTab(JNIEnv *env, int from, int to);

}  // namespace cork

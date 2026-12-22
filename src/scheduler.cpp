#include <jni.h>
#include <stdio.h>
#include "jni_util.h"
#include "luau_vm.h"
#include "console.h"
#include "config.h"
#include "scheduler.h"

namespace cork {

static int g_tickPending = 0;
static jobject g_handler = nullptr;

/* ---- timer for wait()/task.wait(): a Handler ticks every ~16 ms while anything is waiting ---- */
void scheduleIfNeeded(JNIEnv *env) {
    if (g_tickPending) return;
    if (!vmHasWaiters()) return;

    if (!g_handler) {
        jclass lc = env->FindClass("android/os/Looper");
        jmethodID gm = lc ? env->GetStaticMethodID(lc, "getMainLooper", "()Landroid/os/Looper;") : nullptr;
        jobject looper = gm ? env->CallStaticObjectMethod(lc, gm) : nullptr;
        if (lc) env->DeleteLocalRef(lc);
        if (!looper) { env->ExceptionClear(); return; }
        jobject h = mk(env, "android/os/Handler", "(Landroid/os/Looper;)V", looper);
        if (!h) return;
        g_handler = env->NewGlobalRef(h);
    }
    jobject tick = mk(env, CORK, "(I)V", 11);
    if (!tick) {
        outStr("error: the Tick class is missing, so wait() can't resume\n");
        conFlush(env);
        return;
    }
    jclass hc = env->FindClass("android/os/Handler");
    jmethodID pd = hc ? env->GetMethodID(hc, "postDelayed", "(Ljava/lang/Runnable;J)Z") : nullptr;
    if (hc) env->DeleteLocalRef(hc);
    if (!pd) { env->ExceptionClear(); return; }
    env->CallBooleanMethod(g_handler, pd, tick, (jlong)16);
    if (env->ExceptionCheck()) { env->ExceptionClear(); return; }
    g_tickPending = 1;
}

/* resume every thread whose wait is over */
void schedTick(JNIEnv *env) {
    g_tickPending = 0;
    vmResumeDue();
    conFlush(env);
    scheduleIfNeeded(env);
}

/* Stop button: forget every waiting script (they are never resumed again) */
void stopAll(JNIEnv *env) {
    int n = vmStopWaiters();
    if (n == 0) outStr("[nothing is waiting]\n");
    else {
        char msg[64];
        snprintf(msg, sizeof(msg), "[stopped %d waiting script%s]\n", n, n == 1 ? "" : "s");
        outStr(msg);
    }
    conFlush(env);
}

}  // namespace cork

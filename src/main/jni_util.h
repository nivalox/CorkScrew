/* jni_util.h - thin JNI helpers (each frees its temporary class ref). */
#pragma once
#include <jni.h>
#include <stddef.h>

namespace cork {

int     vcall(JNIEnv *env, jobject o, const char *cls, const char *name, const char *sig, ...);
jobject ocall(JNIEnv *env, jobject o, const char *cls, const char *name, const char *sig, ...);
jint    icall(JNIEnv *env, jobject o, const char *cls, const char *name, const char *sig);
jobject mk(JNIEnv *env, const char *cls, const char *sig, ...);
void    setI(JNIEnv *env, jobject o, const char *cls, const char *f, jint v);
jint    getI(JNIEnv *env, jobject o, const char *cls, const char *f);
int     clampi(int v, int lo, int hi);

/* UTF-8 (any bytes) -> Java String. Invalid bytes become U+FFFD instead of crashing JNI. */
jstring jstr(JNIEnv *env, const char *s, size_t n);

}  // namespace cork

#include <stdarg.h>
#include <stdlib.h>
#include <jni.h>
#include "jni_util.h"

namespace cork {

/* ---------------- JNI helpers (each frees its temporary class ref) ---------------- */

int vcall(JNIEnv *env, jobject o, const char *cls, const char *name, const char *sig, ...) {
    jclass c = env->FindClass(cls);
    jmethodID m = c ? env->GetMethodID(c, name, sig) : nullptr;
    if (c) env->DeleteLocalRef(c);
    if (!m) { env->ExceptionClear(); return 0; }
    va_list a; va_start(a, sig);
    env->CallVoidMethodV(o, m, a);
    va_end(a);
    if (env->ExceptionCheck()) { env->ExceptionClear(); return 0; }
    return 1;
}

jobject ocall(JNIEnv *env, jobject o, const char *cls, const char *name, const char *sig, ...) {
    jclass c = env->FindClass(cls);
    jmethodID m = c ? env->GetMethodID(c, name, sig) : nullptr;
    if (c) env->DeleteLocalRef(c);
    if (!m) { env->ExceptionClear(); return nullptr; }
    va_list a; va_start(a, sig);
    jobject r = env->CallObjectMethodV(o, m, a);
    va_end(a);
    if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
    return r;
}

jint icall(JNIEnv *env, jobject o, const char *cls, const char *name, const char *sig) {
    jclass c = env->FindClass(cls);
    jmethodID m = c ? env->GetMethodID(c, name, sig) : nullptr;
    if (c) env->DeleteLocalRef(c);
    if (!m) { env->ExceptionClear(); return 0; }
    jint r = env->CallIntMethod(o, m);
    if (env->ExceptionCheck()) { env->ExceptionClear(); return 0; }
    return r;
}

jobject mk(JNIEnv *env, const char *cls, const char *sig, ...) {
    jclass c = env->FindClass(cls);
    jmethodID m = c ? env->GetMethodID(c, "<init>", sig) : nullptr;
    if (!m) { if (c) env->DeleteLocalRef(c); env->ExceptionClear(); return nullptr; }
    va_list a; va_start(a, sig);
    jobject o = env->NewObjectV(c, m, a);
    va_end(a);
    env->DeleteLocalRef(c);
    if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
    return o;
}

void setI(JNIEnv *env, jobject o, const char *cls, const char *f, jint v) {
    jclass c = env->FindClass(cls);
    jfieldID id = c ? env->GetFieldID(c, f, "I") : nullptr;
    if (c) env->DeleteLocalRef(c);
    if (id) env->SetIntField(o, id, v); else env->ExceptionClear();
}

jint getI(JNIEnv *env, jobject o, const char *cls, const char *f) {
    jclass c = env->FindClass(cls);
    jfieldID id = c ? env->GetFieldID(c, f, "I") : nullptr;
    if (c) env->DeleteLocalRef(c);
    if (!id) { env->ExceptionClear(); return 0; }
    return env->GetIntField(o, id);
}

int clampi(int v, int lo, int hi) {
    if (hi < lo) hi = lo;
    return v < lo ? lo : (v > hi ? hi : v);
}

/* UTF-8 (any bytes) -> Java String. Invalid bytes become U+FFFD instead of crashing JNI. */
jstring jstr(JNIEnv *env, const char *s, size_t n) {
    jchar *buf = (jchar *)malloc((n + 1) * sizeof(jchar));
    if (!buf) return nullptr;
    size_t o = 0, i = 0;
    while (i < n) {
        unsigned char c = (unsigned char)s[i];
        unsigned cp;
        int len;
        if (c < 0x80)               { cp = c;        len = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; len = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; len = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; len = 4; }
        else { buf[o++] = 0xFFFD; i++; continue; }
        if (i + len > n) { buf[o++] = 0xFFFD; break; }
        int ok = 1;
        for (int k = 1; k < len; k++) {
            unsigned char cc = (unsigned char)s[i + k];
            if ((cc & 0xC0) != 0x80) { ok = 0; break; }
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (!ok) { buf[o++] = 0xFFFD; i++; continue; }
        i += len;
        if (cp >= 0x10000) {
            if (cp > 0x10FFFF) { buf[o++] = 0xFFFD; continue; }
            cp -= 0x10000;
            buf[o++] = (jchar)(0xD800 + (cp >> 10));
            buf[o++] = (jchar)(0xDC00 + (cp & 0x3FF));
        } else {
            buf[o++] = (jchar)cp;
        }
    }
    jstring r = env->NewString(buf, (jsize)o);
    free(buf);
    return r;
}

}  // namespace cork

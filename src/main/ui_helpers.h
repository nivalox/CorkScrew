/* ui_helpers.h - small Android view/widget helpers used by the UI builder and handlers. */
#pragma once
#include <jni.h>

namespace cork {

void    vis(JNIEnv *env, jobject v, int on);                     /* visible / INVISIBLE */
void    addw(JNIEnv *env, jobject parent, jobject child, int w, int h, double wt);  /* LinearLayout child */
void    addf(JNIEnv *env, jobject parent, jobject child, int w, int h);             /* FrameLayout / ScrollView child */
void    addfg(JNIEnv *env, jobject parent, jobject child, int w, int h, int gravity); /* FrameLayout child with a gravity */
jobject label(JNIEnv *env, jobject ctx, const char *cls, const char *text, double size);
jobject clicker(JNIEnv *env, int id);                            /* OnClickListener that calls act(id) */
void    rounded(JNIEnv *env, jobject v, jint argb, double radius);
void    mono(JNIEnv *env, jobject tv);                           /* monospace font */
void    pressFx(JNIEnv *env, jobject view);                      /* shrink-while-pressed effect */
jobject button(JNIEnv *env, jobject ctx, const char *text, jint color, int id);
jobject icon(JNIEnv *env, jobject ctx, const unsigned char *data, int len, int size);
void    leftIcon(JNIEnv *env, jobject tv, jobject ctx, const unsigned char *png, int len, int size);
void    toast(JNIEnv *env, const char *msg);
jobject clipText(JNIEnv *env);                                   /* clipboard text, or null */

}  // namespace cork

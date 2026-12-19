/* window.h - adding / removing the overlay views from the WindowManager. */
#pragma once
#include <jni.h>

namespace cork {

int  addv(JNIEnv *env, jobject v, jobject lp);
void remv(JNIEnv *env, jobject v);
void detach(JNIEnv *env);       /* removes whichever view is on screen (panel if g_open, else button) */
void applyFocus(JNIEnv *env);   /* Editor tab = focusable window, other tabs = not focusable */
void attach(JNIEnv *env);       /* put the panel or the button on screen */
void screen(JNIEnv *env, int *w, int *h);
void finishClose(JNIEnv *env);  /* swap the panel for the button where the panel collapsed to */
void fadeOut(JNIEnv *env);      /* fade the overlay out, then remove it (act(16) finishes the job) */
void cancelHide(JNIEnv *env);   /* the app came back while fading out: keep the overlay */
void hideDone(JNIEnv *env);     /* the fade-out ended: remove the overlay unless the app is back */

}  // namespace cork

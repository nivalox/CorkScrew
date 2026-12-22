#include <jni.h>
#include "config.h"
#include "state.h"
#include "jni_util.h"
#include "anim.h"
#include "window.h"

namespace cork {

double btnAlpha() { return 1.0 - g_iconTp / 100.0; }

int addv(JNIEnv *env, jobject v, jobject lp) {
    return vcall(env, g_wm, "android/view/ViewManager", "addView",
        "(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V", v, lp);
}
void remv(JNIEnv *env, jobject v) {
    vcall(env, g_wm, "android/view/ViewManager", "removeView", "(Landroid/view/View;)V", v);
}

/* removes whichever view is currently on screen (panel if g_open, else button) */
void detach(JNIEnv *env) {
    if (!g_attached) return;
    remv(env, g_open ? g_panel : g_btn);
    g_attached = 0;
}

/* The Editor tab needs a focusable window (keyboard + clipboard access).
   Other tabs stay NOT_FOCUSABLE so the game keeps input.
   32 = NOT_TOUCH_MODAL, 40 = NOT_TOUCH_MODAL | NOT_FOCUSABLE */
void applyFocus(JNIEnv *env) {
    setI(env, g_plp, LP, "flags", g_tab == 2 ? 32 : 40);
    if (g_attached && g_open)
        vcall(env, g_wm, "android/view/ViewManager", "updateViewLayout",
            "(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V", g_panel, g_plp);
}

void attach(JNIEnv *env) {
    if (g_open) { panelFinal(env); g_attached = addv(env, g_panel, g_plp); return; }

    int fade = g_fade;                                      /* first appearance: fade in */
    vcall(env, g_btn, VW, "setAlpha", "(F)V", fade ? 0.0 : btnAlpha());
    g_attached = addv(env, g_btn, g_blp);
    if (fade) {
        if (g_attached) {
            g_fade = 0;
            animTo(env, g_btn, 1.0, 1.0, btnAlpha(), (jlong)BOOT_FADE, nullptr);
        } else {
            vcall(env, g_btn, VW, "setAlpha", "(F)V", btnAlpha()); /* couldn't show it (no overlay permission yet): try again next time */
        }
    }
}

void screen(JNIEnv *env, int *w, int *h) {
    *w = 1080; *h = 1920;
    jobject res = ocall(env, g_ctx, CTXC, "getResources", "()Landroid/content/res/Resources;");
    jobject dm = res ? ocall(env, res, "android/content/res/Resources",
        "getDisplayMetrics", "()Landroid/util/DisplayMetrics;") : nullptr;
    if (!dm) return;
    int ww = getI(env, dm, "android/util/DisplayMetrics", "widthPixels");
    int hh = getI(env, dm, "android/util/DisplayMetrics", "heightPixels");
    if (ww > 0 && hh > 0) { *w = ww; *h = hh; }
}

/* swap the panel for the button, placing the button where the panel collapsed to */
void finishClose(JNIEnv *env) {
    int sw, sh;
    screen(env, &sw, &sh);
    int bx = clampi(getI(env, g_plp, LP, "x") + g_pivx, 0, sw - BS);
    int by = clampi(getI(env, g_plp, LP, "y") + g_pivy, 0, sh - BS);
    setI(env, g_blp, LP, "x", bx);
    setI(env, g_blp, LP, "y", by);
    g_closing = 0;
    detach(env);
    g_open = 0;
}

/* fade the visible view out, then remove it. Cork(16) calls act(16) -> hideDone() when the fade ends. */
void fadeOut(JNIEnv *env) {
    if (!g_attached || g_hiding) return;
    jobject end = mk(env, CORK, "(I)V", 16);
    if (!end) { detach(env); return; }                      /* no helper class: remove instantly */
    g_hiding = 1;
    animTo(env, g_open ? g_panel : g_btn, 1.0, 1.0, 0.0, (jlong)HIDE_FADE, end);
}

/* the app came back while the fade was running: stop it and make the overlay fully visible again */
void cancelHide(JNIEnv *env) {
    g_hiding = 0;
    jobject v = g_open ? g_panel : g_btn;
    jobject a = ocall(env, v, VW, "animate", "()L" VPA ";");
    if (a) vcall(env, a, VPA, "cancel", "()V");
    vcall(env, v, VW, "setAlpha", "(F)V", g_open ? 1.0 : btnAlpha());
}

/* the fade-out finished */
void hideDone(JNIEnv *env) {
    if (!g_hiding) return;                                  /* cancelled meanwhile */
    g_hiding = 0;
    if (g_started > 0) {                                    /* the app is back: show it again */
        cancelHide(env);
        return;
    }
    detach(env);
}

}  // namespace cork

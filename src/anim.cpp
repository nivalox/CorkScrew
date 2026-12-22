#include <jni.h>
#include "config.h"
#include "state.h"
#include "jni_util.h"
#include "ui_helpers.h"
#include "anim.h"

namespace cork {

/* the gear button gets the same dark "selected" background as a tab while Settings is open */
static void markSettings(JNIEnv *env, int on) {
    if (g_set) rounded(env, g_set, on ? (jint)0xFF111111u : (jint)0, 22.0);
}

/* snap every page + the selector bar to the current tab (no animation) */
void resetPages(JNIEnv *env) {
    for (int i = 0; i < NPAGES; i++) {
        jobject p = g_pages[i];
        if (!p) continue;
        jobject a = ocall(env, p, VW, "animate", "()L" VPA ";");
        if (a) vcall(env, a, VPA, "cancel", "()V");
        vcall(env, p, VW, "setTranslationY", "(F)V", 0.0);
        vcall(env, p, VW, "setAlpha", "(F)V", 1.0);
        vis(env, p, i + 1 == g_tab);
    }
    if (g_hl) {
        jobject a = ocall(env, g_hl, VW, "animate", "()L" VPA ";");
        if (a) vcall(env, a, VPA, "cancel", "()V");
        /* the selector bar belongs to the three list tabs; it is hidden while Settings is open */
        vcall(env, g_hl, VW, "setAlpha", "(F)V", g_tab == SET_TAB ? 0.0 : 1.0);
        if (g_tab != SET_TAB)
            vcall(env, g_hl, VW, "setTranslationY", "(F)V", (double)((g_tab - 1) * TAB_H));
    }
    markSettings(env, g_tab == SET_TAB);
}

/* reset panel to its normal, fully visible state */
void panelFinal(JNIEnv *env) {
    jobject a = ocall(env, g_panel, VW, "animate", "()L" VPA ";");
    if (a) vcall(env, a, VPA, "cancel", "()V");
    vcall(env, g_panel, VW, "setScaleX", "(F)V", 1.0);
    vcall(env, g_panel, VW, "setScaleY", "(F)V", 1.0);
    vcall(env, g_panel, VW, "setAlpha", "(F)V", 1.0);
    resetPages(env);
}

/* animate scale + alpha of a view; endAct (optional Runnable) runs when finished */
void animTo(JNIEnv *env, jobject v, double sx, double sy, double al, jlong dur, jobject endAct) {
    jobject a = ocall(env, v, VW, "animate", "()L" VPA ";");
    if (a) a = ocall(env, a, VPA, "scaleX", "(F)L" VPA ";", sx);
    if (a) a = ocall(env, a, VPA, "scaleY", "(F)L" VPA ";", sy);
    if (a) a = ocall(env, a, VPA, "alpha", "(F)L" VPA ";", al);
    if (a) a = ocall(env, a, VPA, "setDuration", "(J)L" VPA ";", dur);
    jobject ip = mk(env, "android/view/animation/DecelerateInterpolator", "()V");
    if (a && ip) a = ocall(env, a, VPA, "setInterpolator", "(Landroid/animation/TimeInterpolator;)L" VPA ";", ip);
    if (a && endAct) ocall(env, a, VPA, "withEndAction", "(Ljava/lang/Runnable;)L" VPA ";", endAct);
}

/* animate vertical offset + alpha of a view */
static void animSlide(JNIEnv *env, jobject v, double ty, double al, jlong dur) {
    jobject a = ocall(env, v, VW, "animate", "()L" VPA ";");
    if (a) a = ocall(env, a, VPA, "translationY", "(F)L" VPA ";", ty);
    if (a) a = ocall(env, a, VPA, "alpha", "(F)L" VPA ";", al);
    if (a) a = ocall(env, a, VPA, "setDuration", "(J)L" VPA ";", dur);
    jobject ip = mk(env, "android/view/animation/DecelerateInterpolator", "()V");
    if (a && ip) ocall(env, a, VPA, "setInterpolator", "(Landroid/animation/TimeInterpolator;)L" VPA ";", ip);
}

/* selector bar slides to the new tab, content scrolls from the old page to the new one */
void switchTab(JNIEnv *env, int from, int to) {
    int dir = to > from ? 1 : -1;           /* +1 = going down the list */
    int H = icall(env, g_area, VW, "getHeight", "()I");
    if (H <= 0) H = g_ph;

    for (int i = 0; i < NPAGES; i++)        /* any page that isn't involved: hide it */
        if (i + 1 != from && i + 1 != to) vis(env, g_pages[i], 0);

    jobject in = g_pages[to - 1];
    jobject out = g_pages[from - 1];
    vcall(env, in, VW, "setTranslationY", "(F)V", (double)(dir * H));
    vcall(env, in, VW, "setAlpha", "(F)V", 0.0);
    vis(env, in, 1);

    animSlide(env, in, 0.0, 1.0, (jlong)TAB_ANIM);
    animSlide(env, out, (double)(-dir * H), 0.0, (jlong)TAB_ANIM);
    if (to == SET_TAB) {
        /* selector bar stays where it is and fades out while Settings is open */
        animSlide(env, g_hl, (double)((from - 1) * TAB_H), 0.0, (jlong)TAB_ANIM);
    } else {
        if (from == SET_TAB)                /* coming back: jump to the new tab while invisible, then fade in */
            vcall(env, g_hl, VW, "setTranslationY", "(F)V", (double)((to - 1) * TAB_H));
        animSlide(env, g_hl, (double)((to - 1) * TAB_H), 1.0, (jlong)TAB_ANIM);
    }
    markSettings(env, to == SET_TAB);
}

}  // namespace cork

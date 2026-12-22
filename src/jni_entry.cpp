/* jni_entry.cpp - the functions the patched smali calls (ActivityNativeMain.show / hide /
   toggle / closed / act). These must stay outside the cork namespace with C linkage. */
#include <jni.h>
#include "http.h"
#include "config.h"
#include "state.h"
#include "jni_util.h"
#include "ui_build.h"
#include "window.h"
#include "anim.h"
#include "actions.h"
#include "scheduler.h"

using namespace cork;

extern "C" {

JNIEXPORT void JNICALL
Java_com_roblox_client_ActivityNativeMain_show(JNIEnv *env, jclass cls, jobject ctx) {
    g_started++;
    httpInit(env);                                    /* lets game:HttpGet download from a worker thread */
    if (!g_btn && !build(env, ctx)) { g_started--; return; }
    if (g_hiding) { cancelHide(env); return; }        /* still on screen, just stop fading it out */
    if (!g_attached) attach(env);
}

JNIEXPORT void JNICALL
Java_com_roblox_client_ActivityNativeMain_hide(JNIEnv *env, jclass cls, jobject ctx) {
    if (--g_started > 0 || !g_wm) return;
    g_started = 0;
    if (g_closing) { finishClose(env); return; }
    fadeOut(env);                                     /* fades the overlay out, then removes it */
}

/* tap on the floating button: panel grows out of the button */
JNIEXPORT void JNICALL
Java_com_roblox_client_ActivityNativeMain_toggle(JNIEnv *env, jclass cls) {
    if (!g_panel || !g_attached || g_open || g_closing || g_hiding) return;
    int sw, sh;
    screen(env, &sw, &sh);
    if (sw > sh) { g_pw = sw * LAND_W / 100; g_ph = sh * LAND_H / 100; }
    else         { g_pw = sw * PORT_W / 100; g_ph = sh * PORT_H / 100; }
    setI(env, g_plp, LP, "width", g_pw);
    setI(env, g_plp, LP, "height", g_ph);

    int bx = getI(env, g_blp, LP, "x");
    int by = getI(env, g_blp, LP, "y");
    int px = clampi(bx, 0, sw - g_pw);
    int py = clampi(by, 0, sh - g_ph);
    g_pivx = bx - px;
    g_pivy = by - py;
    setI(env, g_plp, LP, "x", px);
    setI(env, g_plp, LP, "y", py);

    detach(env);
    g_open = 1;
    applyFocus(env);
    resetPages(env);
    vcall(env, g_panel, VW, "setPivotX", "(F)V", (double)g_pivx);
    vcall(env, g_panel, VW, "setPivotY", "(F)V", (double)g_pivy);
    vcall(env, g_panel, VW, "setScaleX", "(F)V", (double)BS / g_pw);
    vcall(env, g_panel, VW, "setScaleY", "(F)V", (double)BS / g_ph);
    vcall(env, g_panel, VW, "setAlpha", "(F)V", 0.0);
    g_attached = addv(env, g_panel, g_plp);
    if (g_attached) animTo(env, g_panel, 1.0, 1.0, 1.0, (jlong)220, nullptr);
}

/* the panel's collapse-into-the-button animation finished */
static void collapseDone(JNIEnv *env) {
    if (!g_closing) return;
    finishClose(env);
    if (g_started > 0) attach(env);
}

/* old entry point (the Run class used to call it); act(15) does the same now */
JNIEXPORT void JNICALL
Java_com_roblox_client_ActivityNativeMain_closed(JNIEnv *env, jclass cls) {
    collapseDone(env);
}

/* 0 = X, 1 = Home, 2 = Editor, 3 = Console, 4 = Clear editor, 5 = Run, 6 = Clear console,
   7 = editor text changed, 8 = Paste, 9 = Run Clipboard, 10 = Copy console,
   11 = timer tick, 12 = Stop waiting scripts, 13 = gear (open Settings),
   14 = "Bring to console on run" switch tapped, 15 = panel collapse finished,
   16 = hide fade-out finished, 17 = toggle icon transparency slider moved, 18 = Settings title tapped */
JNIEXPORT void JNICALL
Java_com_roblox_client_ActivityNativeMain_act(JNIEnv *env, jclass cls, jint id) {
    if (!g_panel) return;
    if (id == 0) {
        if (!g_open || g_closing || !g_attached || g_hiding) return;
        jobject run = mk(env, CORK, "(I)V", 15);           /* runs act(15) when the animation ends */
        if (!run) { finishClose(env); attach(env); return; }   /* no Run class: close instantly */
        g_closing = 1;
        animTo(env, g_panel, (double)BS / g_pw, (double)BS / g_ph, 0.0, (jlong)180, run);
        return;
    }
    if (id == 4) {
        vcall(env, g_edit, TV, "setText", "(Ljava/lang/CharSequence;)V", env->NewStringUTF(""));
        return;
    }
    if (id == 6) {
        vcall(env, g_con, TV, "setText", "(Ljava/lang/CharSequence;)V", env->NewStringUTF(""));
        return;
    }
    if (id == 7) { updateGutter(env); return; }
    if (id == 8) { pasteClip(env); return; }
    if (id == 9) { runClip(env); return; }
    if (id == 10) { copyConsole(env); return; }
    if (id == 11) { schedTick(env); return; }    /* timer tick from the Tick class */
    if (id == 12) { stopAll(env); return; }
    if (id == 14) { toggleAutoConsole(env); return; }
    if (id == 17) { setIconTransparency(env); return; }   /* Settings: transparency slider */
    if (id == 18) { easterTap(env); return; }             /* Settings title tapped (Easter egg) */
    if (id == 15) { collapseDone(env); return; }         /* panel collapse animation finished (was the Run class) */
    if (id == 16) { hideDone(env); return; }             /* hide fade-out finished */   /* Settings: "Bring to console on run" switch */
    if (id == 5) {   /* Run: execute the editor text */
        jobject cs = ocall(env, g_edit, TV, "getText", "()Ljava/lang/CharSequence;");
        jstring js = cs ? (jstring)ocall(env, cs, "java/lang/Object", "toString", "()Ljava/lang/String;") : nullptr;
        runString(env, js, "=editor");
        return;
    }
    int tab = (id == 13) ? SET_TAB : id;                   /* 13 = the gear button opens Settings */
    if (tab < 1 || (tab > 3 && tab != SET_TAB) || tab == g_tab) return;
    int old = g_tab;
    g_tab = tab;
    switchTab(env, old, tab);
    applyFocus(env);
}

}  /* extern "C" */

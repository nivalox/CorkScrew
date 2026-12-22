#include <jni.h>
#include <stdio.h>
#include "config.h"
#include "state.h"
#include "assets.h"
#include "jni_util.h"
#include "ui_helpers.h"
#include "ui_build.h"

namespace cork {

/* soft glow: stacked translucent rounded rects, each inset a bit more than the last */
static jobject glowBg(JNIEnv *env) {
    jclass dc = env->FindClass("android/graphics/drawable/Drawable");
    if (!dc) { env->ExceptionClear(); return nullptr; }
    jobjectArray arr = env->NewObjectArray(GLOW_K, dc, nullptr);
    if (!arr) { env->ExceptionClear(); return nullptr; }
    for (int k = 0; k < GLOW_K; k++) {
        jobject g = mk(env, GD, "()V");
        if (!g) return nullptr;
        vcall(env, g, GD, "setColor", "(I)V", (jint)((GLOW_ALPHA << 24) | ACCENT));
        vcall(env, g, GD, "setCornerRadius", "(F)V", (double)(28 + (GLOW_K - k) * GLOW_STEP));
        env->SetObjectArrayElement(arr, k, g);
    }
    jobject ld = mk(env, "android/graphics/drawable/LayerDrawable",
        "([Landroid/graphics/drawable/Drawable;)V", arr);
    if (!ld) return nullptr;
    for (int k = 0; k < GLOW_K; k++)
        vcall(env, ld, "android/graphics/drawable/LayerDrawable", "setLayerInset", "(IIIII)V",
            k, k * GLOW_STEP, k * GLOW_STEP, k * GLOW_STEP, k * GLOW_STEP);
    return ld;
}

int build(JNIEnv *env, jobject ctx0) {
    jobject ctx = ocall(env, ctx0, CTXC, "getApplicationContext", "()Landroid/content/Context;");
    if (!ctx) ctx = ctx0;
    jobject wm = ocall(env, ctx, CTXC, "getSystemService",
        "(Ljava/lang/String;)Ljava/lang/Object;", env->NewStringUTF("window"));
    if (!wm) return 0;

    /* ---- floating round button: corkscrew icon (falls back to a plain "C") ---- */
    jobject btn = nullptr;
    jobject bic = icon(env, ctx, CORKSCREW_PNG, CORKSCREW_PNG_LEN, BS);
    if (bic) {
        btn = mk(env, "android/widget/ImageView", CTX, ctx);
        if (btn) {
            vcall(env, btn, "android/widget/ImageView", "setImageDrawable",
                "(Landroid/graphics/drawable/Drawable;)V", bic);
            vcall(env, btn, VW, "setPadding", "(IIII)V", BTN_PAD, BTN_PAD, BTN_PAD, BTN_PAD);
        }
    }
    if (!btn) {
        btn = label(env, ctx, TV, "C", 18.0);
        if (!btn) return 0;
        vcall(env, btn, TV, "setGravity", "(I)V", 17);
        vcall(env, btn, TV, "setTypeface", "(Landroid/graphics/Typeface;I)V", (jobject)nullptr, 1);
    }
    jobject gd = mk(env, GD, "()V");
    if (gd) {
        vcall(env, gd, GD, "setShape", "(I)V", 1);
        vcall(env, gd, GD, "setColor", "(I)V", (jint)(0xFF000000u | ACCENT));
        vcall(env, btn, VW, "setBackground", "(Landroid/graphics/drawable/Drawable;)V", gd);
    }
    jobject blp = mk(env, LP, "(IIIII)V", BS, BS, 2038, 8, -3);
    if (!blp) return 0;
    setI(env, blp, LP, "gravity", 51);
    setI(env, blp, LP, "x", 100);
    setI(env, blp, LP, "y", 300);
    jobject drag = mk(env, CORK, DRAGSIG, wm, blp, btn);
    if (drag) vcall(env, btn, VW, "setOnTouchListener", "(Landroid/view/View$OnTouchListener;)V", drag);

    /* ---- panel: root = glow frame, inner = the dark panel ---- */
    jobject root = mk(env, LL, CTX, ctx);
    if (!root) return 0;
    vcall(env, root, LL, "setOrientation", "(I)V", 1);
    jobject glow = glowBg(env);
    if (glow) vcall(env, root, VW, "setBackground", "(Landroid/graphics/drawable/Drawable;)V", glow);
    vcall(env, root, VW, "setPadding", "(IIII)V",
        GLOW_K * GLOW_STEP, GLOW_K * GLOW_STEP, GLOW_K * GLOW_STEP, GLOW_K * GLOW_STEP);

    jobject inner = mk(env, LL, CTX, ctx);
    if (!inner) return 0;
    vcall(env, inner, LL, "setOrientation", "(I)V", 1);
    rounded(env, inner, (jint)0xFF202020u, 28.0);
    vcall(env, inner, VW, "setClipToOutline", "(Z)V", 1);   /* keep children inside the rounded corners */
    addw(env, root, inner, -1, 0, 1.0);

    /* header: corkscrew icon + title, and the X */
    jobject head = mk(env, LL, CTX, ctx);
    if (!head) return 0;
    vcall(env, head, LL, "setOrientation", "(I)V", 0);
    vcall(env, head, VW, "setPadding", "(IIII)V", 36, 14, 18, 6);
    jobject title = label(env, ctx, TV, "CorkScrew", 18.0);
    if (title) {
        vcall(env, title, TV, "setGravity", "(I)V", 16);
        vcall(env, title, TV, "setTypeface", "(Landroid/graphics/Typeface;I)V", (jobject)nullptr, 1);
        leftIcon(env, title, ctx, CORKSCREW_PNG, CORKSCREW_PNG_LEN, TITLE_ICON);
        addw(env, head, title, 0, -2, 1.0);
    }
    jobject x = label(env, ctx, TV, "X", 18.0);
    if (x) {
        vcall(env, x, TV, "setGravity", "(I)V", 17);
        vcall(env, x, VW, "setPadding", "(IIII)V", 40, 14, 40, 14);
        rounded(env, x, (jint)0xFF343434u, 22.0);
        jobject cl = clicker(env, 0);
        if (cl) vcall(env, x, VW, "setOnClickListener", "(Landroid/view/View$OnClickListener;)V", cl);
        pressFx(env, x);
        addw(env, head, x, -2, -2, 0.0);
    }
    addw(env, inner, head, -1, -2, 0.0);

    /* body: sidebar + content area */
    jobject body = mk(env, LL, CTX, ctx);
    if (!body) return 0;
    vcall(env, body, LL, "setOrientation", "(I)V", 0);

    /* sidebar = FrameLayout: sliding rounded selector bar behind the tab buttons */
    jobject sideF = mk(env, FL, CTX, ctx);
    if (!sideF) return 0;
    vcall(env, sideF, VW, "setBackgroundColor", "(I)V", (jint)0xFF2B2B2Bu);
    vcall(env, sideF, VW, "setPadding", "(IIII)V", 12, 12, 12, 12);

    jobject hl = mk(env, VW, CTX, ctx);
    if (!hl) return 0;
    rounded(env, hl, (jint)0xFF111111u, 22.0);
    addf(env, sideF, hl, -1, TAB_H);

    jobject side = mk(env, LL, CTX, ctx);
    if (!side) return 0;
    vcall(env, side, LL, "setOrientation", "(I)V", 1);
    const char *tabs[3] = { "Home", "Editor", "Console" };
    for (int i = 0; i < 3; i++) {
        jobject b = label(env, ctx, "android/widget/Button", tabs[i], 14.0);
        if (!b) continue;
        vcall(env, b, TV, "setTransformationMethod", "(Landroid/text/method/TransformationMethod;)V", (jobject)nullptr);
        vcall(env, b, VW, "setBackgroundColor", "(I)V", (jint)0);   /* transparent: the selector bar shows through */

        /* tab icons: Home, Editor, Console */
        if (i == 0) leftIcon(env, b, ctx, HOME_PNG, HOME_PNG_LEN, TAB_ICON);
        if (i == 1) leftIcon(env, b, ctx, NOTEPAD_PNG, NOTEPAD_PNG_LEN, TAB_ICON);
        if (i == 2) leftIcon(env, b, ctx, CONSOLE_PNG, CONSOLE_PNG_LEN, TAB_ICON);

        jobject cl = clicker(env, i + 1);
        if (cl) vcall(env, b, VW, "setOnClickListener", "(Landroid/view/View$OnClickListener;)V", cl);
        addw(env, side, b, -1, TAB_H, 0.0);
    }
    addf(env, sideF, side, -1, -1);

    /* gear button, bottom-left of the sidebar: opens the Settings page */
    jobject gear = mk(env, "android/widget/ImageView", CTX, ctx);
    if (gear) {
        jobject gic = icon(env, ctx, SETTINGS_PNG, SETTINGS_PNG_LEN, SET_BTN);
        if (gic) vcall(env, gear, "android/widget/ImageView", "setImageDrawable",
            "(Landroid/graphics/drawable/Drawable;)V", gic);
        vcall(env, gear, VW, "setPadding", "(IIII)V", SET_PAD, SET_PAD, SET_PAD, SET_PAD);
        rounded(env, gear, (jint)0, 22.0);                 /* transparent until Settings is open */
        jobject gcl = clicker(env, 13);                    /* 13 = open Settings */
        if (gcl) vcall(env, gear, VW, "setOnClickListener", "(Landroid/view/View$OnClickListener;)V", gcl);
        pressFx(env, gear);
        addfg(env, sideF, gear, SET_BTN, SET_BTN, 83);     /* gravity: bottom | left */
    }
    addw(env, body, sideF, SIDE_W, -1, 0.0);

    /* content area = FrameLayout holding the pages (it also clips the sliding) */
    jobject area = mk(env, FL, CTX, ctx);
    if (!area) return 0;
    vcall(env, area, VW, "setBackgroundColor", "(I)V", (jint)0xFF1A1A1Au);

    jobject pHome = label(env, ctx, TV, "Welcome to CorkScrew", 20.0);
    if (!pHome) return 0;
    vcall(env, pHome, TV, "setGravity", "(I)V", 17);
    vcall(env, pHome, VW, "setBackgroundColor", "(I)V", (jint)0xFF1A1A1Au);

    /* Editor page: scrollable [line numbers | code], then Paste / Clear / Run Clipboard / Run */
    jobject pEdit = mk(env, LL, CTX, ctx);
    if (!pEdit) return 0;
    vcall(env, pEdit, LL, "setOrientation", "(I)V", 1);
    vcall(env, pEdit, VW, "setBackgroundColor", "(I)V", (jint)0xFF1A1A1Au);
    vcall(env, pEdit, VW, "setPadding", "(IIII)V", 14, 14, 14, 14);

    jobject sv = mk(env, "android/widget/ScrollView", CTX, ctx);
    if (!sv) return 0;
    rounded(env, sv, (jint)0xFF111111u, 20.0);
    vcall(env, sv, VW, "setClipToOutline", "(Z)V", 1);
    vcall(env, sv, "android/widget/ScrollView", "setFillViewport", "(Z)V", 1);

    jobject row = mk(env, LL, CTX, ctx);
    if (!row) return 0;
    vcall(env, row, LL, "setOrientation", "(I)V", 0);

    /* gutter: 1 2 3 ... , same font/size as the editor so the lines match up */
    jobject gut = label(env, ctx, TV, "1", 15.0);
    if (!gut) return 0;
    mono(env, gut);
    vcall(env, gut, TV, "setTextColor", "(I)V", (jint)0xFF6A6A6Au);
    vcall(env, gut, TV, "setGravity", "(I)V", 53);                  /* right + top */
    vcall(env, gut, TV, "setIncludeFontPadding", "(Z)V", 0);
    vcall(env, gut, TV, "setMinWidth", "(I)V", 84);
    vcall(env, gut, VW, "setBackgroundColor", "(I)V", (jint)0xFF161616u);
    vcall(env, gut, VW, "setPadding", "(IIII)V", 12, 24, 16, 24);
    addw(env, row, gut, -2, -1, 0.0);

    jobject edit = label(env, ctx, "android/widget/EditText", "", 15.0);
    if (!edit) return 0;
    mono(env, edit);
    /* ghost text (hint): shows only while the editor is empty.
       "\xE2\x9D\xA4\xEF\xB8\x8F" is the red heart emoji */
    vcall(env, edit, TV, "setHint", "(Ljava/lang/CharSequence;)V",
        env->NewStringUTF("-- CorkScrew made by Nivalos with \xE2\x9D\xA4\xEF\xB8\x8F"));
    vcall(env, edit, TV, "setHintTextColor", "(I)V", (jint)0xFF777777u);
    vcall(env, edit, TV, "setGravity", "(I)V", 51);                 /* top-left */
    vcall(env, edit, TV, "setInputType", "(I)V", 0x20001);          /* text + multi-line */
    vcall(env, edit, TV, "setImeOptions", "(I)V", 0x12000000);      /* no fullscreen keyboard UI */
    vcall(env, edit, TV, "setHorizontallyScrolling", "(Z)V", 1);    /* no wrapping, so line numbers stay 1:1 */
    vcall(env, edit, TV, "setIncludeFontPadding", "(Z)V", 0);
    vcall(env, edit, VW, "setBackgroundColor", "(I)V", (jint)0);
    vcall(env, edit, VW, "setPadding", "(IIII)V", 16, 24, 24, 24);
    jobject watch = mk(env, CORK, "(I)V", 7);      /* tells us when the text changes */
    if (watch) vcall(env, edit, TV, "addTextChangedListener", "(Landroid/text/TextWatcher;)V", watch);
    addw(env, row, edit, 0, -1, 1.0);

    addf(env, sv, row, -1, -2);
    addw(env, pEdit, sv, -1, 0, 1.0);

    jobject bar = mk(env, LL, CTX, ctx);
    if (bar) {
        vcall(env, bar, LL, "setOrientation", "(I)V", 0);
        vcall(env, bar, VW, "setPadding", "(IIII)V", 0, 14, 0, 0);
        const char *bn[4] = { "Paste", "Clear", "Run Clipboard", "Run" };
        jint bcol[4] = { (jint)0xFF3A3A3Au, (jint)0xFF3A3A3Au, (jint)0xFF3949ABu, (jint)(0xFF000000u | ACCENT) };
        int bid[4] = { 8, 4, 9, 5 };       /* 8 = paste, 4 = clear, 9 = run clipboard, 5 = run */
        for (int i = 0; i < 4; i++) {
            if (i) {
                jobject gap = mk(env, VW, CTX, ctx);
                if (gap) addw(env, bar, gap, 12, 1, 0.0);
            }
            jobject b = button(env, ctx, bn[i], bcol[i], bid[i]);
            if (b) addw(env, bar, b, 0, -2, 1.0);
        }
        addw(env, pEdit, bar, -1, -2, 0.0);
    }

    /* Console page: Luau output + Clear button */
    jobject pCon = mk(env, LL, CTX, ctx);
    if (!pCon) return 0;
    vcall(env, pCon, LL, "setOrientation", "(I)V", 1);
    vcall(env, pCon, VW, "setBackgroundColor", "(I)V", (jint)0xFF1A1A1Au);
    vcall(env, pCon, VW, "setPadding", "(IIII)V", 14, 14, 14, 14);

    /* starting text (the newline makes the first print() start on its own line) */
    jobject con = label(env, ctx, TV, "Welcome to CorkScrew\n", 13.0);
    if (!con) return 0;
    mono(env, con);
    vcall(env, con, TV, "setTextColor", "(I)V", (jint)0xFFCFCFCFu);
    vcall(env, con, TV, "setGravity", "(I)V", 51);
    rounded(env, con, (jint)0xFF111111u, 20.0);
    vcall(env, con, VW, "setPadding", "(IIII)V", 24, 24, 24, 24);
    jclass smc = env->FindClass("android/text/method/ScrollingMovementMethod");   /* finger scrolling */
    jmethodID gi = smc ? env->GetStaticMethodID(smc, "getInstance", "()Landroid/text/method/MovementMethod;") : nullptr;
    if (gi) {
        jobject mm = env->CallStaticObjectMethod(smc, gi);
        if (mm && !env->ExceptionCheck())
            vcall(env, con, TV, "setMovementMethod", "(Landroid/text/method/MovementMethod;)V", mm);
    }
    env->ExceptionClear();
    addw(env, pCon, con, -1, 0, 1.0);

    jobject cbar = mk(env, LL, CTX, ctx);
    if (cbar) {
        vcall(env, cbar, LL, "setOrientation", "(I)V", 0);
        vcall(env, cbar, VW, "setPadding", "(IIII)V", 0, 14, 0, 0);
        const char *cn[3] = { "Copy", "Clear", "Stop" };
        jint ccol[3] = { (jint)0xFF3A3A3Au, (jint)0xFF3A3A3Au, (jint)0xFF8E2B2Bu };
        int cid[3] = { 10, 6, 12 };       /* 10 = copy, 6 = clear, 12 = stop waiting scripts */
        for (int i = 0; i < 3; i++) {
            if (i) {
                jobject cgap = mk(env, VW, CTX, ctx);
                if (cgap) addw(env, cbar, cgap, 12, 1, 0.0);
            }
            jobject cb = button(env, ctx, cn[i], ccol[i], cid[i]);
            if (cb) addw(env, cbar, cb, 0, -2, 1.0);
        }
        addw(env, pCon, cbar, -1, -2, 0.0);
    }

    /* Settings page: title, the "Bring to console on run" switch, the toggle icon transparency slider */
    jobject pSet = mk(env, LL, CTX, ctx);
    if (!pSet) return 0;
    vcall(env, pSet, LL, "setOrientation", "(I)V", 1);
    vcall(env, pSet, VW, "setBackgroundColor", "(I)V", (jint)0xFF1A1A1Au);
    vcall(env, pSet, VW, "setPadding", "(IIII)V", 14, 14, 14, 14);

    jobject sTitle = label(env, ctx, TV, "Settings", 20.0);
    if (sTitle) {
        vcall(env, sTitle, TV, "setTypeface", "(Landroid/graphics/Typeface;I)V", (jobject)nullptr, 1);
        vcall(env, sTitle, VW, "setPadding", "(IIII)V", 10, 6, 10, 18);
        jobject tcl = clicker(env, 18);                    /* 18 = Settings title tapped (Easter egg) */
        if (tcl) vcall(env, sTitle, VW, "setOnClickListener", "(Landroid/view/View$OnClickListener;)V", tcl);
        addw(env, pSet, sTitle, -1, -2, 0.0);
    }
    jobject sw = label(env, ctx, "android/widget/Switch", "Bring to console on run", 15.0);
    if (sw) {
        vcall(env, sw, "android/widget/CompoundButton", "setChecked", "(Z)V", g_autoConsole ? 1 : 0);
        rounded(env, sw, (jint)0xFF111111u, 20.0);
        vcall(env, sw, VW, "setPadding", "(IIII)V", 32, 28, 32, 28);
        jobject scl = clicker(env, 14);                    /* 14 = switch tapped */
        if (scl) vcall(env, sw, VW, "setOnClickListener", "(Landroid/view/View$OnClickListener;)V", scl);
        addw(env, pSet, sw, -1, -2, 0.0);
    }

    /* "Toggle icon transparency": button preview + label, and the slider under them */
    jobject sbTxt = nullptr, prev = nullptr, sb = nullptr;
    jobject gapS = mk(env, VW, CTX, ctx);
    if (gapS) addw(env, pSet, gapS, 1, 14, 0.0);
    jobject card = mk(env, LL, CTX, ctx);
    if (card) {
        vcall(env, card, LL, "setOrientation", "(I)V", 1);
        rounded(env, card, (jint)0xFF111111u, 20.0);
        vcall(env, card, VW, "setPadding", "(IIII)V", 32, 24, 32, 24);

        jobject crow = mk(env, LL, CTX, ctx);
        if (crow) {
            vcall(env, crow, LL, "setOrientation", "(I)V", 0);
            vcall(env, crow, LL, "setGravity", "(I)V", 16);              /* centre vertically */
            jobject pic = icon(env, ctx, CORKSCREW_PNG, CORKSCREW_PNG_LEN, BS);
            if (pic) {
                prev = mk(env, "android/widget/ImageView", CTX, ctx);
                if (prev) {
                    vcall(env, prev, "android/widget/ImageView", "setImageDrawable",
                        "(Landroid/graphics/drawable/Drawable;)V", pic);
                    vcall(env, prev, VW, "setPadding", "(IIII)V", 18, 18, 18, 18);
                    jobject pgd = mk(env, GD, "()V");
                    if (pgd) {
                        vcall(env, pgd, GD, "setShape", "(I)V", 1);
                        vcall(env, pgd, GD, "setColor", "(I)V", (jint)(0xFF000000u | ACCENT));
                        vcall(env, prev, VW, "setBackground", "(Landroid/graphics/drawable/Drawable;)V", pgd);
                    }
                    vcall(env, prev, VW, "setAlpha", "(F)V", 1.0 - g_iconTp / 100.0);
                    addw(env, crow, prev, PREV_SZ, PREV_SZ, 0.0);
                }
            }
            char tp[48];
            snprintf(tp, sizeof tp, "Toggle icon transparency: %d%%", g_iconTp);
            sbTxt = label(env, ctx, TV, tp, 15.0);
            if (sbTxt) {
                vcall(env, sbTxt, VW, "setPadding", "(IIII)V", 28, 0, 0, 0);
                addw(env, crow, sbTxt, 0, -2, 1.0);
            }
            addw(env, card, crow, -1, -2, 0.0);
        }

        jobject gapC = mk(env, VW, CTX, ctx);
        if (gapC) addw(env, card, gapC, 1, 14, 0.0);
        sb = mk(env, "android/widget/SeekBar", CTX, ctx);
        if (sb) {
            vcall(env, sb, "android/widget/ProgressBar", "setMax", "(I)V", ICON_TP_MAX);
            vcall(env, sb, "android/widget/ProgressBar", "setProgress", "(I)V", g_iconTp);
            jclass csc = env->FindClass("android/content/res/ColorStateList");   /* accent-coloured track + thumb */
            jmethodID vo = csc ? env->GetStaticMethodID(csc, "valueOf", "(I)Landroid/content/res/ColorStateList;") : nullptr;
            if (vo) {
                jobject csl = env->CallStaticObjectMethod(csc, vo, (jint)(0xFF000000u | ACCENT));
                if (env->ExceptionCheck() || !csl) env->ExceptionClear();
                else {
                    vcall(env, sb, "android/widget/ProgressBar", "setProgressTintList",
                        "(Landroid/content/res/ColorStateList;)V", csl);
                    vcall(env, sb, "android/widget/AbsSeekBar", "setThumbTintList",
                        "(Landroid/content/res/ColorStateList;)V", csl);
                }
            } else env->ExceptionClear();
            if (csc) env->DeleteLocalRef(csc);
            jobject sl = mk(env, CORK, "(I)V", 17);                 /* 17 = slider moved (set after setProgress) */
            if (sl) vcall(env, sb, "android/widget/SeekBar", "setOnSeekBarChangeListener",
                "(Landroid/widget/SeekBar$OnSeekBarChangeListener;)V", sl);
            addw(env, card, sb, -1, -2, 0.0);
        }
        addw(env, pSet, card, -1, -2, 0.0);
    }

    addf(env, area, pHome, -1, -1);
    addf(env, area, pEdit, -1, -1);
    addf(env, area, pCon, -1, -1);
    addf(env, area, pSet, -1, -1);
    vis(env, pEdit, 0);   /* only Home shows at first */
    vis(env, pCon, 0);
    vis(env, pSet, 0);
    addw(env, body, area, 0, -1, 1.0);

    addw(env, inner, body, -1, 0, 1.0);

    /* starts NOT_FOCUSABLE | NOT_TOUCH_MODAL (40); size is set on every open */
    jobject plp = mk(env, LP, "(IIIII)V", DEF_PW, DEF_PH, 2038, 40, -3);
    if (!plp) return 0;
    setI(env, plp, LP, "gravity", 51);
    setI(env, plp, LP, "x", 60);
    setI(env, plp, LP, "y", 150);
    setI(env, plp, LP, "softInputMode", 32);   /* pan the window when the keyboard opens */

    /* drag the whole panel by the top bar */
    jobject pdrag = mk(env, CORK, DRAGSIG, wm, plp, root);
    if (pdrag) vcall(env, head, VW, "setOnTouchListener", "(Landroid/view/View$OnTouchListener;)V", pdrag);

    g_ctx = env->NewGlobalRef(ctx);
    g_wm = env->NewGlobalRef(wm);
    g_btn = env->NewGlobalRef(btn);
    g_blp = env->NewGlobalRef(blp);
    g_panel = env->NewGlobalRef(root);
    g_plp = env->NewGlobalRef(plp);
    g_area = env->NewGlobalRef(area);
    g_hl = env->NewGlobalRef(hl);
    g_edit = env->NewGlobalRef(edit);
    g_gut = env->NewGlobalRef(gut);
    g_con = env->NewGlobalRef(con);
    g_pages[0] = env->NewGlobalRef(pHome);
    g_pages[1] = env->NewGlobalRef(pEdit);
    g_pages[2] = env->NewGlobalRef(pCon);
    g_pages[3] = env->NewGlobalRef(pSet);
    g_set = gear ? env->NewGlobalRef(gear) : nullptr;
    g_sw = sw ? env->NewGlobalRef(sw) : nullptr;
    g_sb = sb ? env->NewGlobalRef(sb) : nullptr;
    g_inner = env->NewGlobalRef(inner);
    g_side = env->NewGlobalRef(sideF);
    g_sbTxt = sbTxt ? env->NewGlobalRef(sbTxt) : nullptr;
    g_prev = prev ? env->NewGlobalRef(prev) : nullptr;
    return 1;
}

}  // namespace cork

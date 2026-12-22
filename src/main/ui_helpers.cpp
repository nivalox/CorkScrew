#include <jni.h>
#include "config.h"
#include "state.h"
#include "jni_util.h"
#include "ui_helpers.h"

namespace cork {

/* hidden pages are INVISIBLE (4), not GONE, so they stay laid out */
void vis(JNIEnv *env, jobject v, int on) {
    vcall(env, v, VW, "setVisibility", "(I)V", on ? 0 : 4);
}

/* add child to a LinearLayout with width/height/weight */
void addw(JNIEnv *env, jobject parent, jobject child, int w, int h, double wt) {
    jobject lp = mk(env, "android/widget/LinearLayout$LayoutParams", "(IIF)V", w, h, wt);
    if (lp) vcall(env, parent, VG, "addView",
        "(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V", child, lp);
}

/* add child to a FrameLayout / ScrollView with width/height */
void addf(JNIEnv *env, jobject parent, jobject child, int w, int h) {
    jobject lp = mk(env, "android/view/ViewGroup$LayoutParams", "(II)V", w, h);
    if (lp) vcall(env, parent, VG, "addView",
        "(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V", child, lp);
}

void addfg(JNIEnv *env, jobject parent, jobject child, int w, int h, int gravity) {
    jobject lp = mk(env, "android/widget/FrameLayout$LayoutParams", "(III)V", w, h, gravity);
    if (lp) vcall(env, parent, VG, "addView",
        "(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V", child, lp);
}
jobject label(JNIEnv *env, jobject ctx, const char *cls, const char *text, double size) {
    jobject t = mk(env, cls, CTX, ctx);
    if (!t) return nullptr;
    vcall(env, t, TV, "setText", "(Ljava/lang/CharSequence;)V", env->NewStringUTF(text));
    vcall(env, t, TV, "setTextColor", "(I)V", (jint)-1);
    vcall(env, t, TV, "setTextSize", "(F)V", size);
    return t;
}

jobject clicker(JNIEnv *env, int id) {
    return mk(env, CORK, "(I)V", id);
}

/* rounded-rectangle background */
void rounded(JNIEnv *env, jobject v, jint argb, double radius) {
    jobject g = mk(env, GD, "()V");
    if (!g) return;
    vcall(env, g, GD, "setColor", "(I)V", argb);
    vcall(env, g, GD, "setCornerRadius", "(F)V", radius);
    vcall(env, v, VW, "setBackground", "(Landroid/graphics/drawable/Drawable;)V", g);
}

/* monospace font */
void mono(JNIEnv *env, jobject tv) {
    jclass tfc = env->FindClass("android/graphics/Typeface");
    jfieldID mf = tfc ? env->GetStaticFieldID(tfc, "MONOSPACE", "Landroid/graphics/Typeface;") : nullptr;
    if (mf) {
        jobject m = env->GetStaticObjectField(tfc, mf);
        if (m) vcall(env, tv, TV, "setTypeface", "(Landroid/graphics/Typeface;)V", m);
    }
    env->ExceptionClear();
    if (tfc) env->DeleteLocalRef(tfc);
}

/* press-down effect: the view shrinks while pressed and springs back on release.
   Built from a StateListAnimator (pressed state -> small, default state -> normal). */
void pressFx(JNIEnv *env, jobject view) {
    jclass pc = env->FindClass("android/animation/PropertyValuesHolder");
    jclass oc = env->FindClass("android/animation/ObjectAnimator");
    if (!pc || !oc) { env->ExceptionClear(); return; }
    jmethodID ofF = env->GetStaticMethodID(pc, "ofFloat",
        "(Ljava/lang/String;[F)Landroid/animation/PropertyValuesHolder;");
    jmethodID ofP = env->GetStaticMethodID(oc, "ofPropertyValuesHolder",
        "(Ljava/lang/Object;[Landroid/animation/PropertyValuesHolder;)Landroid/animation/ObjectAnimator;");
    if (!ofF || !ofP) { env->ExceptionClear(); return; }
    jobject sla = mk(env, "android/animation/StateListAnimator", "()V");
    if (!sla) return;

    const char *props[2] = { "scaleX", "scaleY" };
    for (int s = 0; s < 2; s++) {           /* s = 0: pressed, s = 1: default */
        jfloat to = (s == 0) ? PRESS_SCALE : 1.0f;
        jfloatArray fa = env->NewFloatArray(1);
        if (!fa) return;
        env->SetFloatArrayRegion(fa, 0, 1, &to);

        jobjectArray hs = env->NewObjectArray(2, pc, nullptr);
        if (!hs) return;
        for (int p = 0; p < 2; p++) {
            jobject h = env->CallStaticObjectMethod(pc, ofF, env->NewStringUTF(props[p]), fa);
            if (env->ExceptionCheck() || !h) { env->ExceptionClear(); return; }
            env->SetObjectArrayElement(hs, p, h);
        }
        jobject anim = env->CallStaticObjectMethod(oc, ofP, view, hs);
        if (env->ExceptionCheck() || !anim) { env->ExceptionClear(); return; }
        ocall(env, anim, "android/animation/ObjectAnimator", "setDuration",
            "(J)Landroid/animation/ObjectAnimator;", (jlong)(s == 0 ? 90 : 140));

        jintArray st = env->NewIntArray(s == 0 ? 1 : 0);
        if (!st) return;
        if (s == 0) {
            jint pressed = 0x010100a7;      /* android.R.attr.state_pressed */
            env->SetIntArrayRegion(st, 0, 1, &pressed);
        }
        vcall(env, sla, "android/animation/StateListAnimator", "addState",
            "([ILandroid/animation/Animator;)V", st, anim);
    }
    vcall(env, view, VW, "setStateListAnimator", "(Landroid/animation/StateListAnimator;)V", sla);
}

/* a rounded button with press effect; id is sent to act() when clicked */
jobject button(JNIEnv *env, jobject ctx, const char *text, jint color, int id) {
    jobject b = label(env, ctx, "android/widget/Button", text, 14.0);
    if (!b) return nullptr;
    vcall(env, b, TV, "setTransformationMethod", "(Landroid/text/method/TransformationMethod;)V", (jobject)nullptr);
    vcall(env, b, TV, "setMinWidth", "(I)V", 0);
    vcall(env, b, TV, "setMinHeight", "(I)V", 0);
    vcall(env, b, TV, "setMaxLines", "(I)V", 1);                    /* never wrap onto a second line */
    vcall(env, b, TV, "setAutoSizeTextTypeUniformWithConfiguration", "(IIII)V",
          9, 14, 1, 2);                                             /* shrink text to fit: 9sp to 14sp, 2 = sp */
    rounded(env, b, color, 18.0);
    vcall(env, b, VW, "setPadding", "(IIII)V", 24, 24, 24, 24);
    jobject cl = clicker(env, id);
    if (cl) vcall(env, b, VW, "setOnClickListener", "(Landroid/view/View$OnClickListener;)V", cl);
    pressFx(env, b);
    return b;
}

/* decode an embedded PNG (data, len) into a drawable of size x size px */
jobject icon(JNIEnv *env, jobject ctx, const unsigned char *data, int len, int size) {
    jsize n = (jsize)len;
    jbyteArray arr = env->NewByteArray(n);
    if (!arr) return nullptr;
    env->SetByteArrayRegion(arr, 0, n, (const jbyte *)data);

    jclass bf = env->FindClass("android/graphics/BitmapFactory");
    jmethodID dm = bf ? env->GetStaticMethodID(bf, "decodeByteArray",
        "([BII)Landroid/graphics/Bitmap;") : nullptr;
    if (!dm) { env->ExceptionClear(); return nullptr; }
    jobject bmp = env->CallStaticObjectMethod(bf, dm, arr, 0, (jint)n);
    if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
    if (!bmp) return nullptr;

    jobject res = ocall(env, ctx, CTXC, "getResources", "()Landroid/content/res/Resources;");
    jobject d = res ? mk(env, "android/graphics/drawable/BitmapDrawable",
        "(Landroid/content/res/Resources;Landroid/graphics/Bitmap;)V", res, bmp) : nullptr;
    if (d) vcall(env, d, "android/graphics/drawable/Drawable", "setBounds", "(IIII)V", 0, 0, size, size);
    return d;
}

/* decode an embedded PNG into a full-size drawable (no fixed bounds; the view sets them) */
jobject photo(JNIEnv *env, jobject ctx, const unsigned char *data, int len) {
    jsize n = (jsize)len;
    jbyteArray arr = env->NewByteArray(n);
    if (!arr) return nullptr;
    env->SetByteArrayRegion(arr, 0, n, (const jbyte *)data);
    jclass bf = env->FindClass("android/graphics/BitmapFactory");
    jmethodID dm = bf ? env->GetStaticMethodID(bf, "decodeByteArray", "([BII)Landroid/graphics/Bitmap;") : nullptr;
    if (!dm) { env->ExceptionClear(); return nullptr; }
    jobject bmp = env->CallStaticObjectMethod(bf, dm, arr, 0, (jint)n);
    if (env->ExceptionCheck() || !bmp) { env->ExceptionClear(); return nullptr; }
    jobject res = ocall(env, ctx, CTXC, "getResources", "()Landroid/content/res/Resources;");
    return res ? mk(env, "android/graphics/drawable/BitmapDrawable",
        "(Landroid/content/res/Resources;Landroid/graphics/Bitmap;)V", res, bmp) : nullptr;
}

/* put an embedded icon to the left of a TextView's text */
void leftIcon(JNIEnv *env, jobject tv, jobject ctx, const unsigned char *png, int len, int size) {
    jobject ic = icon(env, ctx, png, len, size);
    if (!ic) return;
    vcall(env, tv, TV, "setCompoundDrawables",
        "(Landroid/graphics/drawable/Drawable;Landroid/graphics/drawable/Drawable;Landroid/graphics/drawable/Drawable;Landroid/graphics/drawable/Drawable;)V",
        ic, (jobject)nullptr, (jobject)nullptr, (jobject)nullptr);
    vcall(env, tv, TV, "setCompoundDrawablePadding", "(I)V", 16);
}

/* short pop-up message */
void toast(JNIEnv *env, const char *msg) {
    jclass tc = env->FindClass("android/widget/Toast");
    jmethodID mt = tc ? env->GetStaticMethodID(tc, "makeText",
        "(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;") : nullptr;
    if (!mt) { env->ExceptionClear(); return; }
    jobject t = env->CallStaticObjectMethod(tc, mt, g_ctx, env->NewStringUTF(msg), 0);
    if (env->ExceptionCheck() || !t) { env->ExceptionClear(); return; }
    vcall(env, t, "android/widget/Toast", "show", "()V");
    env->DeleteLocalRef(tc);
}

/* clipboard text as a CharSequence, or null (empty clipboard, or Android won't let us read it) */
jobject clipText(JNIEnv *env) {
    jobject cm = ocall(env, g_ctx, CTXC, "getSystemService",
        "(Ljava/lang/String;)Ljava/lang/Object;", env->NewStringUTF("clipboard"));
    if (!cm) return nullptr;
    jobject cd = ocall(env, cm, "android/content/ClipboardManager", "getPrimaryClip",
        "()Landroid/content/ClipData;");
    if (!cd) return nullptr;
    if (icall(env, cd, "android/content/ClipData", "getItemCount", "()I") < 1) return nullptr;
    jobject item = ocall(env, cd, "android/content/ClipData", "getItemAt",
        "(I)Landroid/content/ClipData$Item;", 0);
    if (!item) return nullptr;
    jobject cs = ocall(env, item, "android/content/ClipData$Item", "coerceToText",
        "(Landroid/content/Context;)Ljava/lang/CharSequence;", g_ctx);
    if (!cs) return nullptr;
    if (icall(env, cs, "java/lang/CharSequence", "length", "()I") == 0) return nullptr;
    return cs;
}

}  // namespace cork

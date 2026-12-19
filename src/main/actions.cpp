#include <jni.h>
#include <stdio.h>
#include "config.h"
#include "state.h"
#include "jni_util.h"
#include "ui_helpers.h"
#include "anim.h"
#include "window.h"
#include "luau_vm.h"
#include "console.h"
#include "scheduler.h"
#include "actions.h"

namespace cork {

/* run Java string `js` as a script, show the result in the Console tab */
void runString(JNIEnv *env, jstring js, const char *chunk) {
    if (js) {
        const char *code = env->GetStringUTFChars(js, nullptr);
        jsize clen = env->GetStringUTFLength(js);
        if (code) {
            if (clen == 0) outStr("(nothing to run)\n");
            else runLua(code, (size_t)clen, chunk);
            env->ReleaseStringUTFChars(js, code);
        }
    }
    conFlush(env);
    scheduleIfNeeded(env);
    if (g_autoConsole && g_tab != 3) {   /* setting: "Bring to console on run" */
        int old = g_tab;
        g_tab = 3;
        switchTab(env, old, 3);
        applyFocus(env);
    }
}

/* keep the line-number gutter in step with the editor (called when the text changes) */
static char g_gbuf[GUT_MAX * 6 + 16];

void updateGutter(JNIEnv *env) {
    if (!g_edit || !g_gut) return;
    jobject cs = ocall(env, g_edit, TV, "getText", "()Ljava/lang/CharSequence;");
    if (!cs) return;
    jstring js = (jstring)ocall(env, cs, "java/lang/Object", "toString", "()Ljava/lang/String;");
    if (!js) return;
    jsize n = env->GetStringLength(js);
    const jchar *c = env->GetStringChars(js, nullptr);
    int lines = 1;
    if (c) {
        for (jsize i = 0; i < n; i++) if (c[i] == '\n') lines++;
        env->ReleaseStringChars(js, c);
    }
    if (lines == g_lines) return;
    g_lines = lines;

    int shown = lines > GUT_MAX ? GUT_MAX : lines;
    size_t o = 0;
    for (int i = 1; i <= shown; i++)
        o += (size_t)snprintf(g_gbuf + o, sizeof(g_gbuf) - o, i < shown ? "%d\n" : "%d", i);
    jstring gs = jstr(env, g_gbuf, o);
    if (gs) vcall(env, g_gut, TV, "setText", "(Ljava/lang/CharSequence;)V", gs);
}

/* Paste button: insert the clipboard at the cursor (replacing any selection) */
void pasteClip(JNIEnv *env) {
    jobject cs = clipText(env);
    if (!cs) { toast(env, "Clipboard is empty or unavailable"); return; }
    jobject ed = ocall(env, g_edit, TV, "getEditableText", "()Landroid/text/Editable;");
    if (!ed) return;
    int len = icall(env, ed, "java/lang/CharSequence", "length", "()I");
    int s = icall(env, g_edit, TV, "getSelectionStart", "()I");
    int e = icall(env, g_edit, TV, "getSelectionEnd", "()I");
    if (s < 0) s = len;
    if (e < 0) e = len;
    int a = s < e ? s : e;
    int b = s < e ? e : s;
    ocall(env, ed, "android/text/Editable", "replace", "(IILjava/lang/CharSequence;)Landroid/text/Editable;",
          a, b, cs);
    int n = icall(env, cs, "java/lang/CharSequence", "length", "()I");
    vcall(env, g_edit, "android/widget/EditText", "setSelection", "(I)V", a + n);
}

/* Copy button (Console): put everything in the console on the clipboard */
void copyConsole(JNIEnv *env) {
    jobject cs = ocall(env, g_con, TV, "getText", "()Ljava/lang/CharSequence;");
    if (!cs || icall(env, cs, "java/lang/CharSequence", "length", "()I") == 0) {
        toast(env, "Console is empty");
        return;
    }
    jobject cm = ocall(env, g_ctx, CTXC, "getSystemService",
        "(Ljava/lang/String;)Ljava/lang/Object;", env->NewStringUTF("clipboard"));
    if (!cm) return;
    jclass cc = env->FindClass("android/content/ClipData");
    jmethodID np = cc ? env->GetStaticMethodID(cc, "newPlainText",
        "(Ljava/lang/CharSequence;Ljava/lang/CharSequence;)Landroid/content/ClipData;") : nullptr;
    if (!np) { env->ExceptionClear(); return; }
    jobject clip = env->CallStaticObjectMethod(cc, np, env->NewStringUTF("CorkScrew console"), cs);
    env->DeleteLocalRef(cc);
    if (env->ExceptionCheck() || !clip) { env->ExceptionClear(); return; }
    if (vcall(env, cm, "android/content/ClipboardManager", "setPrimaryClip",
              "(Landroid/content/ClipData;)V", clip))
        toast(env, "Console copied");
}

/* Run Clipboard button: run the clipboard text directly, without touching the editor */
void runClip(JNIEnv *env) {
    jobject cs = clipText(env);
    if (!cs) { toast(env, "Clipboard is empty or unavailable"); return; }
    jstring js = (jstring)ocall(env, cs, "java/lang/Object", "toString", "()Ljava/lang/String;");
    runString(env, js, "=clipboard");
}

/* the "Bring to console on run" switch was tapped (it has already flipped itself): remember its state */
void toggleAutoConsole(JNIEnv *env) {
    if (!g_sw) return;
    jclass c = env->FindClass("android/widget/CompoundButton");
    jmethodID m = c ? env->GetMethodID(c, "isChecked", "()Z") : nullptr;
    if (!m) { env->ExceptionClear(); return; }
    jboolean on = env->CallBooleanMethod(g_sw, m);
    if (env->ExceptionCheck()) { env->ExceptionClear(); return; }
    g_autoConsole = on ? 1 : 0;
}

}  // namespace cork

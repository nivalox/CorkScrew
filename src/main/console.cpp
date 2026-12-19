#include <jni.h>
#include "config.h"
#include "state.h"
#include "jni_util.h"
#include "luau_vm.h"
#include "console.h"

namespace cork {

/* scroll a TextView to its last line */
static void scrollEnd(JNIEnv *env, jobject tv) {
    jobject lay = ocall(env, tv, TV, "getLayout", "()Landroid/text/Layout;");
    if (!lay) return;
    int lines = icall(env, tv, TV, "getLineCount", "()I");
    jclass lc = env->FindClass("android/text/Layout");
    jmethodID lt = lc ? env->GetMethodID(lc, "getLineTop", "(I)I") : nullptr;
    if (lc) env->DeleteLocalRef(lc);
    if (!lt) { env->ExceptionClear(); return; }
    int top = env->CallIntMethod(lay, lt, lines);
    if (env->ExceptionCheck()) { env->ExceptionClear(); return; }
    int pad = icall(env, tv, TV, "getTotalPaddingTop", "()I")
            + icall(env, tv, TV, "getTotalPaddingBottom", "()I");
    int h = icall(env, tv, VW, "getHeight", "()I");
    int amt = top + pad - h;
    vcall(env, tv, VW, "scrollTo", "(II)V", 0, amt > 0 ? amt : 0);
}

/* push everything the script printed into the console TextView (one append per run) */
void conFlush(JNIEnv *env) {
    if (!g_con) return;
    const char *data = nullptr;
    size_t n = outPeek(&data);
    if (n == 0) return;
    env->PushLocalFrame(32);
    jstring js = jstr(env, data, n);
    if (js) vcall(env, g_con, TV, "append", "(Ljava/lang/CharSequence;)V", js);
    int len = icall(env, g_con, TV, "length", "()I");
    if (len > CON_MAX) {                                  /* keep the console from growing forever */
        jobject ed = ocall(env, g_con, TV, "getEditableText", "()Landroid/text/Editable;");
        if (ed) ocall(env, ed, "android/text/Editable", "delete", "(II)Landroid/text/Editable;",
                      0, len - CON_KEEP);
    }
    scrollEnd(env, g_con);
    env->PopLocalFrame(nullptr);
    outClear();
}

}  // namespace cork

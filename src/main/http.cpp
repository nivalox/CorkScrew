#include <jni.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "http.h"

namespace cork {

#define MAX_REQ 16
#define MAX_BODY (8 * 1024 * 1024)
#define CONNECT_MS 10000
#define READ_MS 15000

struct Req {
    bool used = false;
    bool done = false;
    bool ok = false;
    bool cancelled = false;
    int id = 0;
    std::string data;   /* the URL while running, then the body (ok) or the error text */
};

static Req g_req[MAX_REQ];
static int g_nextId = 1;
static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static JavaVM *g_vm = nullptr;

void httpInit(JNIEnv *env) {
    if (!g_vm && env) env->GetJavaVM(&g_vm);
}

/* ---------------- the actual download (runs on a worker thread) ---------------- */

/* clears the pending Java exception and returns its toString() */
static std::string excText(JNIEnv *env) {
    std::string s = "request failed";
    jthrowable ex = env->ExceptionOccurred();
    env->ExceptionClear();
    if (!ex) return s;
    jclass co = env->FindClass("java/lang/Object");
    jmethodID ts = co ? env->GetMethodID(co, "toString", "()Ljava/lang/String;") : nullptr;
    if (ts) {
        jstring js = (jstring)env->CallObjectMethod(ex, ts);
        if (env->ExceptionCheck()) env->ExceptionClear();
        else if (js) {
            const char *u = env->GetStringUTFChars(js, nullptr);
            if (u) { s = u; env->ReleaseStringUTFChars(js, u); }
        }
    } else if (env->ExceptionCheck()) env->ExceptionClear();
    return s;
}

/* returns true with the body in *out, or false (error text in *out, or a pending exception) */
static bool doFetch(JNIEnv *env, const std::string &url, std::string *out) {
    jstring jurl = env->NewStringUTF(url.c_str());
    if (!jurl) return false;
    jclass cURL = env->FindClass("java/net/URL");
    jclass cUC = env->FindClass("java/net/URLConnection");
    jclass cHC = env->FindClass("java/net/HttpURLConnection");
    jclass cIS = env->FindClass("java/io/InputStream");
    if (!cURL || !cUC || !cHC || !cIS) return false;

    jmethodID mNew = env->GetMethodID(cURL, "<init>", "(Ljava/lang/String;)V");
    jmethodID mOpen = env->GetMethodID(cURL, "openConnection", "()Ljava/net/URLConnection;");
    jmethodID mCT = env->GetMethodID(cUC, "setConnectTimeout", "(I)V");
    jmethodID mRT = env->GetMethodID(cUC, "setReadTimeout", "(I)V");
    jmethodID mRP = env->GetMethodID(cUC, "setRequestProperty", "(Ljava/lang/String;Ljava/lang/String;)V");
    jmethodID mGI = env->GetMethodID(cUC, "getInputStream", "()Ljava/io/InputStream;");
    jmethodID mCode = env->GetMethodID(cHC, "getResponseCode", "()I");
    jmethodID mDis = env->GetMethodID(cHC, "disconnect", "()V");
    jmethodID mRead = env->GetMethodID(cIS, "read", "([B)I");
    jmethodID mClose = env->GetMethodID(cIS, "close", "()V");
    if (!mNew || !mOpen || !mCT || !mRT || !mRP || !mGI || !mCode || !mDis || !mRead || !mClose) return false;

    jobject u = env->NewObject(cURL, mNew, jurl);
    if (!u) return false;
    jobject conn = env->CallObjectMethod(u, mOpen);
    if (env->ExceptionCheck() || !conn) return false;
    if (!env->IsInstanceOf(conn, cHC)) { *out = "unsupported URL"; return false; }

    env->CallVoidMethod(conn, mCT, (jint)CONNECT_MS);
    env->CallVoidMethod(conn, mRT, (jint)READ_MS);
    jstring k = env->NewStringUTF("User-Agent");
    jstring v = env->NewStringUTF("CorkScrew");
    env->CallVoidMethod(conn, mRP, k, v);
    if (env->ExceptionCheck()) return false;

    jint code = env->CallIntMethod(conn, mCode);
    if (env->ExceptionCheck()) return false;
    if (code < 200 || code >= 300) {
        char b[48];
        snprintf(b, sizeof(b), "HTTP %d", (int)code);
        *out = b;
        env->CallVoidMethod(conn, mDis);
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }

    jobject is = env->CallObjectMethod(conn, mGI);
    if (env->ExceptionCheck() || !is) return false;
    jbyteArray buf = env->NewByteArray(16384);
    if (!buf) return false;

    char tmp[16384];
    std::string body;
    bool ok = true;
    for (;;) {
        jint n = env->CallIntMethod(is, mRead, buf);
        if (env->ExceptionCheck()) { body = excText(env); ok = false; break; }
        if (n <= 0) break;                                   /* -1 = end of stream */
        env->GetByteArrayRegion(buf, 0, n, (jbyte *)tmp);
        body.append(tmp, (size_t)n);
        if (body.size() > MAX_BODY) { body = "response too large"; ok = false; break; }
    }
    env->CallVoidMethod(is, mClose);
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->CallVoidMethod(conn, mDis);
    if (env->ExceptionCheck()) env->ExceptionClear();
    out->swap(body);
    return ok;
}

/* JavaVM::AttachCurrentThread takes (void **) with the JDK headers and (JNIEnv **) with Android's;
   deducing the parameter type here makes this compile with either. */
template <class P>
static jint attachWith(JavaVM *vm, JNIEnv **env, jint (JavaVM::*)(P, void *)) {
    return vm->AttachCurrentThread((P)env, nullptr);
}

static bool fetch(const std::string &url, std::string *out) {
    if (!g_vm) { *out = "http is not available"; return false; }
    JNIEnv *env = nullptr;
    bool attached = false;
    if (g_vm->GetEnv((void **)&env, JNI_VERSION_1_6) != JNI_OK) {
        if (attachWith(g_vm, &env, &JavaVM::AttachCurrentThread) != JNI_OK || !env) {
            *out = "could not attach the download thread";
            return false;
        }
        attached = true;
    }
    env->PushLocalFrame(64);
    out->clear();
    bool ok = doFetch(env, url, out);
    if (env->ExceptionCheck()) { *out = excText(env); ok = false; }
    else if (!ok && out->empty()) *out = "request failed";
    env->PopLocalFrame(nullptr);
    if (attached) g_vm->DetachCurrentThread();
    return ok;
}

static void *worker(void *arg) {
    int slot = (int)(intptr_t)arg;
    std::string url;
    pthread_mutex_lock(&g_mu);
    url = g_req[slot].data;
    pthread_mutex_unlock(&g_mu);

    std::string result;
    bool ok = fetch(url, &result);

    pthread_mutex_lock(&g_mu);
    Req &r = g_req[slot];
    if (r.cancelled) {
        r = Req();                      /* nobody wants it any more: free the slot */
    } else {
        r.data.swap(result);
        r.ok = ok;
        r.done = true;
    }
    pthread_mutex_unlock(&g_mu);
    return nullptr;
}

/* ---------------- API (UI thread) ---------------- */

/* only plain ASCII "http://host..." / "https://host..." (anything else must be percent-encoded) */
static bool validUrl(const char *s, size_t n) {
    if (n < 9 || n > 2048) return false;
    size_t p;
    if (strncmp(s, "https://", 8) == 0) p = 8;
    else if (strncmp(s, "http://", 7) == 0) p = 7;
    else return false;
    if (p >= n) return false;
    for (size_t i = 0; i < n; i++)
        if ((unsigned char)s[i] < 0x21 || (unsigned char)s[i] > 0x7E) return false;
    return true;
}

int httpStart(const char *url, size_t n) {
    if (!validUrl(url, n)) return -1;
    pthread_mutex_lock(&g_mu);
    int slot = -1;
    for (int i = 0; i < MAX_REQ; i++)
        if (!g_req[i].used) { slot = i; break; }
    if (slot < 0) { pthread_mutex_unlock(&g_mu); return -2; }
    Req &r = g_req[slot];
    r = Req();
    r.used = true;
    r.id = g_nextId++;
    if (g_nextId < 1) g_nextId = 1;
    r.data.assign(url, n);
    int id = r.id;
    pthread_mutex_unlock(&g_mu);

    pthread_t th;
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    int rc = pthread_create(&th, &at, worker, (void *)(intptr_t)slot);
    pthread_attr_destroy(&at);
    if (rc != 0) {
        pthread_mutex_lock(&g_mu);
        g_req[slot] = Req();
        pthread_mutex_unlock(&g_mu);
        return -3;
    }
    return id;
}

static Req *find(int id) {   /* call with g_mu held */
    for (int i = 0; i < MAX_REQ; i++)
        if (g_req[i].used && g_req[i].id == id) return &g_req[i];
    return nullptr;
}

int httpDone(int id) {
    pthread_mutex_lock(&g_mu);
    Req *r = find(id);
    int d = r ? (r->done ? 1 : 0) : 1;
    pthread_mutex_unlock(&g_mu);
    return d;
}

int httpTake(int id, char **data, size_t *n) {
    std::string s;
    int ok = 0;
    pthread_mutex_lock(&g_mu);
    Req *r = find(id);
    if (r) {
        ok = r->ok ? 1 : 0;
        s.swap(r->data);
        *r = Req();
    } else {
        s = "request lost";
    }
    pthread_mutex_unlock(&g_mu);
    char *p = (char *)malloc(s.size() + 1);
    if (!p) { *data = nullptr; *n = 0; return 0; }
    memcpy(p, s.data(), s.size());
    p[s.size()] = 0;
    *data = p;
    *n = s.size();
    return ok;
}

void httpCancel(int id) {
    pthread_mutex_lock(&g_mu);
    Req *r = find(id);
    if (r) {
        if (r->done) *r = Req();
        else r->cancelled = true;
    }
    pthread_mutex_unlock(&g_mu);
}

}  // namespace cork

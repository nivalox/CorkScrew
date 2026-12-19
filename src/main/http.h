/* http.h - background HTTP GET (used by game:HttpGet and loadstring("https://...")).
   The request runs on its own thread through Java's HttpURLConnection, so the UI thread
   never blocks; the scheduler polls httpDone() and collects the result with httpTake(). */
#pragma once
#include <jni.h>
#include <stddef.h>

namespace cork {

/* remember the JavaVM (call once from a JNI entry point) */
void httpInit(JNIEnv *env);

/* start a GET. Returns a request id (>= 0), or -1 = not a valid http(s) URL,
   -2 = too many downloads at once, -3 = could not start the thread */
int  httpStart(const char *url, size_t n);

/* 1 once the request has finished (or is unknown), else 0 */
int  httpDone(int id);

/* collect a finished request and free it. Returns 1 and the body, or 0 and an error message.
   *data is malloc'ed (always NUL-terminated); the caller must free() it. */
int  httpTake(int id, char **data, size_t *n);

/* forget a request; its result is thrown away */
void httpCancel(int id);

}  // namespace cork

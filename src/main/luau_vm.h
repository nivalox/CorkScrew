/* luau_vm.h - the embedded Luau VM. No JNI in here: output goes to a buffer that
   console.cpp copies into the Console tab, and wait()/task.wait() and downloads
   (game:HttpGet, loadstring("https://...") via http.h) are driven by scheduler.cpp
   through the vm* functions below. */
#pragma once
#include <stddef.h>

namespace cork {

/* ---- output buffer (print() and error messages) ---- */
void   outAdd(const char *s, size_t n);
void   outStr(const char *s);
/* pending output (adds the "[output truncated]" notice if needed), or 0 if there is none */
size_t outPeek(const char **data);
void   outClear(void);

/* compile + start a chunk of Luau source as a new coroutine; output / errors go into the output buffer */
void runLua(const char *code, size_t len, const char *chunk);

/* ---- wait() / task.wait() / download support ---- */
int  vmHasWaiters(void);   /* is any thread parked in wait() or waiting for a download? */
void vmResumeDue(void);    /* resume every thread whose wait or download is over */
int  vmStopWaiters(void);  /* forget every waiting thread; returns how many there were */

}  // namespace cork

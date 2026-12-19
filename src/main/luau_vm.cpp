#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <string>
#include "lua.h"
#include "lualib.h"
#include "luacode.h"
#include "http.h"
#include "config.h"
#include "luau_vm.h"

namespace cork {

/* ---------------- Luau VM ---------------- */

static lua_State *g_L = nullptr;   /* the Luau state */
static lua_State *g_T = nullptr;   /* long-lived thread that owns the script globals; every run is a coroutine of it */
static size_t g_mem = 0;
static clock_t g_t0;
static unsigned g_tick = 0;
static int g_timedout = 0;
static char g_out[OUT_CAP];
static size_t g_outn = 0;
static int g_trunc = 0;

/* threads parked inside wait() / task.wait(), or waiting for a download (game:HttpGet / loadstring(url)) */
#define MAX_WAIT 256
enum { W_TIMER = 0, W_GET = 1, W_LOAD = 2 };
struct Waiter { lua_State *co; int ref; double wake; double start; int used; int kind; int req; };
static Waiter g_wait[MAX_WAIT];

static double nowSec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* allocator with a memory cap, so a runaway script can't eat all the RAM */
static void *l_alloc(void *ud, void *ptr, size_t osize, size_t nsize) {
    (void)ud;
    size_t old = ptr ? osize : 0;
    if (nsize == 0) {
        if (ptr) { g_mem -= old; free(ptr); }
        return nullptr;
    }
    if (g_mem - old + nsize > MEM_LIMIT) return nullptr;
    void *p = realloc(ptr, nsize);
    if (p) g_mem = g_mem - old + nsize;
    return p;
}

void outAdd(const char *s, size_t n) {
    size_t room = OUT_LIMIT - g_outn;
    if (n > room) { n = room; g_trunc = 1; }
    memcpy(g_out + g_outn, s, n);
    g_outn += n;
}
void outStr(const char *s) { outAdd(s, strlen(s)); }

/* print(...): tab-separated, newline at the end, goes to the console buffer */
static int l_print(lua_State *L) {
    int n = lua_gettop(L);
    for (int i = 1; i <= n; i++) {
        size_t len = 0;
        const char *s = luaL_tolstring(L, i, &len);
        if (i > 1) outStr("\t");
        if (s) outAdd(s, len);
        lua_pop(L, 1);
    }
    outStr("\n");
    return 0;
}

/* called by Luau at safepoints: stops a script slice that runs too long (the UI thread would freeze otherwise) */
static void l_interrupt(lua_State *L, int gc) {
    if (gc >= 0) return;                               /* a GC event, not a safepoint */
    if (!g_timedout) {
        if ((++g_tick & 0xFFF) != 0) return;           /* only look at the clock every 4096 safepoints */
        if ((clock() - g_t0) <= (clock_t)(RUN_SECS * CLOCKS_PER_SEC)) return;
        g_timedout = 1;
    }
    lua_rawcheckstack(L, 1);                           /* room for the error message */
    luaL_error(L, "script timed out (%d s)", RUN_SECS);
}

/* wait(n) / task.wait(n): park this thread; the scheduler resumes it later and wait returns the time waited */
static int doWait(lua_State *L, double dflt) {
    double secs = luaL_optnumber(L, 1, dflt);
    if (!(secs > 0.0)) secs = 0.0;                     /* negative or NaN */
    if (secs > 86400.0) secs = 86400.0;
    if (!lua_isyieldable(L)) luaL_error(L, "cannot wait here");
    int slot = -1;
    for (int i = 0; i < MAX_WAIT; i++)
        if (!g_wait[i].used) { slot = i; break; }
    if (slot < 0) luaL_error(L, "too many threads are waiting");
    lua_pushthread(L);
    int ref = lua_ref(L, -1);                          /* keep the thread alive while it waits */
    lua_pop(L, 1);
    double t = nowSec();
    g_wait[slot].co = L;
    g_wait[slot].ref = ref;
    g_wait[slot].start = t;
    g_wait[slot].wake = t + secs;
    g_wait[slot].kind = W_TIMER;
    g_wait[slot].req = -1;
    g_wait[slot].used = 1;
    return lua_yield(L, 0);
}
static int l_taskwait(lua_State *L) { return doWait(L, 0.0); }    /* task.wait(): next tick */
static int l_wait(lua_State *L)     { return doWait(L, 0.03); }   /* wait(): about 1/30 s */

static int l_identify(lua_State *L) {
    lua_pushstring(L, "CorkScrew");
    return 1;
}

/* compile `src` and push it as a function; on a syntax error push nil + the message instead.
   Returns how many values were pushed (1 or 2). */
static int compileOnto(lua_State *L, const char *src, size_t len, const char *chunk) {
    size_t bsz = 0;
    char *bc = luau_compile(src, len, nullptr, &bsz);
    if (!bc) {
        lua_pushnil(L);
        lua_pushstring(L, "out of memory while compiling");
        return 2;
    }
    int rc = luau_load(L, chunk, bc, bsz, 0);          /* 0 = use this thread's globals */
    free(bc);
    if (rc != 0) {                                     /* the error message is on top */
        lua_pushnil(L);
        lua_insert(L, -2);                             /* nil, message */
        return 2;
    }
    return 1;
}

/* start a download and park this thread until it is finished. The scheduler resumes it with:
   W_GET  -> the body (or raises an error), W_LOAD -> the compiled function (or nil, error) */
static int httpPark(lua_State *L, const char *url, size_t n, int kind) {
    if (!lua_isyieldable(L)) luaL_error(L, "cannot wait for a download here");
    int slot = -1;
    for (int i = 0; i < MAX_WAIT; i++)
        if (!g_wait[i].used) { slot = i; break; }
    if (slot < 0) luaL_error(L, "too many threads are waiting");
    int id = httpStart(url, n);
    if (id == -1) luaL_error(L, "invalid URL (it must be a full http:// or https:// address)");
    if (id == -2) luaL_error(L, "too many downloads at once");
    if (id < 0) luaL_error(L, "could not start the download");
    lua_pushthread(L);
    int ref = lua_ref(L, -1);                          /* keep the thread alive while it waits */
    lua_pop(L, 1);
    double t = nowSec();
    g_wait[slot].co = L;
    g_wait[slot].ref = ref;
    g_wait[slot].start = t;
    g_wait[slot].wake = t;
    g_wait[slot].kind = kind;
    g_wait[slot].req = id;
    g_wait[slot].used = 1;
    return lua_yield(L, 0);
}

/* game:HttpGet(url) / game.HttpGet(url) / game:HttpGetAsync(url): returns the page text */
static int l_httpget(lua_State *L) {
    int ai = lua_istable(L, 1) ? 2 : 1;                /* with ':' the first argument is `game` itself */
    size_t n = 0;
    const char *url = luaL_checklstring(L, ai, &n);
    return httpPark(L, url, n, W_GET);
}

/* is the whole string just one http(s) URL? (surrounding whitespace is ignored) */
static bool isUrl(const char *&s, size_t &n) {
    while (n > 0 && (unsigned char)s[0] <= 0x20) { s++; n--; }
    while (n > 0 && (unsigned char)s[n - 1] <= 0x20) n--;
    if (n < 9 || n > 2048) return false;
    if (strncmp(s, "https://", 8) != 0 && strncmp(s, "http://", 7) != 0) return false;
    for (size_t i = 0; i < n; i++)
        if ((unsigned char)s[i] <= 0x20) return false;
    return true;
}

/* loadstring(source [, chunkname]) -> function, or nil + error message.
   loadstring("https://...") downloads the URL first and compiles what it gets. */
static int l_loadstring(lua_State *L) {
    size_t n = 0;
    const char *s = luaL_checklstring(L, 1, &n);
    const char *chunk = luaL_optstring(L, 2, "=loadstring");
    const char *u = s;
    size_t un = n;
    if (isUrl(u, un)) return httpPark(L, u, un, W_LOAD);
    return compileOnto(L, s, n, chunk);
}

static int initVM() {
    g_L = lua_newstate(l_alloc, nullptr);
    if (!g_L) return 0;
    luaL_openlibs(g_L);

    lua_pushcfunction(g_L, l_print, "print");                       /* print -> console */
    lua_setglobal(g_L, "print");
    lua_pushcfunction(g_L, l_wait, "wait");
    lua_setglobal(g_L, "wait");
    lua_pushcfunction(g_L, l_identify, "identifyexecutor");
    lua_setglobal(g_L, "identifyexecutor");
    lua_newtable(g_L);                                              /* task = { wait = ... } */
    lua_pushcfunction(g_L, l_taskwait, "wait");
    lua_setfield(g_L, -2, "wait");
    lua_setglobal(g_L, "task");
    lua_pushcfunction(g_L, l_loadstring, "loadstring");
    lua_setglobal(g_L, "loadstring");
    lua_newtable(g_L);                                              /* game = { HttpGet = ..., HttpGetAsync = ... } */
    lua_pushcfunction(g_L, l_httpget, "HttpGet");
    lua_setfield(g_L, -2, "HttpGet");
    lua_pushcfunction(g_L, l_httpget, "HttpGetAsync");
    lua_setfield(g_L, -2, "HttpGetAsync");
    lua_setglobal(g_L, "game");

    lua_callbacks(g_L)->interrupt = l_interrupt;
    luaL_sandbox(g_L);                                              /* built-in libraries become read-only */
    g_T = lua_newthread(g_L);
    lua_ref(g_L, -1);                                               /* keep the thread alive forever */
    lua_pop(g_L, 1);
    luaL_sandboxthread(g_T);                                        /* its own globals table */
    return 1;
}

/* run `co` until it finishes or waits; prints the error if it fails.
   asError = raise the error message on top of the stack inside the thread instead of returning values */
static void resumeThread(lua_State *co, int nargs, bool asError = false) {
    g_t0 = clock();
    g_tick = 0;
    g_timedout = 0;
    int st = asError ? lua_resumeerror(co, nullptr)    /* error message is on top of co's stack */
                     : lua_resume(co, nullptr, nargs);
    if (st != LUA_OK && st != LUA_YIELD) {
        size_t n = 0;
        const char *m = lua_tolstring(co, -1, &n);
        outStr("error: ");
        if (m) outAdd(m, n); else outStr("(error object is not a string)");
        outStr("\n");
    }
    g_timedout = 0;
}

/* compile + start a chunk of Luau source as a new coroutine; output / errors go into the console buffer */
void runLua(const char *code, size_t len, const char *chunk) {
    if (!g_L && !initVM()) {
        g_L = nullptr;
        outStr("error: could not start the Luau VM\n");
        return;
    }
    size_t bsz = 0;
    char *bc = luau_compile(code, len, nullptr, &bsz);
    if (!bc) { outStr("error: out of memory while compiling\n"); return; }

    lua_State *co = lua_newthread(g_T);        /* shares g_T's globals, so variables survive between runs */
    int ref = lua_ref(g_T, -1);
    lua_pop(g_T, 1);
    int rc = luau_load(co, chunk, bc, bsz, 0);
    free(bc);
    if (rc != 0) {
        size_t n = 0;
        const char *m = lua_tolstring(co, -1, &n);
        outStr("error: ");
        if (m) outAdd(m, n); else outStr("(error object is not a string)");
        outStr("\n");
    } else {
        resumeThread(co, 0);
    }
    lua_unref(g_T, ref);
}

/* pending output (adds the "[output truncated]" notice if needed), or 0 if there is none */
size_t outPeek(const char **data) {
    if (g_outn == 0 && !g_trunc) return 0;
    if (g_trunc) {
        const char *t = "\n[output truncated]\n";
        size_t tl = strlen(t);
        memcpy(g_out + g_outn, t, tl);
        g_outn += tl;
    }
    *data = g_out;
    return g_outn;
}

void outClear(void) {
    g_outn = 0;
    g_trunc = 0;
}

/* is any thread parked in wait()? */
int vmHasWaiters(void) {
    for (int i = 0; i < MAX_WAIT; i++)
        if (g_wait[i].used) return 1;
    return 0;
}

/* resume every thread whose wait or download is over */
void vmResumeDue(void) {
    double t = nowSec();
    Waiter due[MAX_WAIT];
    int nd = 0;
    for (int i = 0; i < MAX_WAIT; i++) {
        if (!g_wait[i].used) continue;
        int ready = (g_wait[i].kind == W_TIMER) ? (g_wait[i].wake <= t) : httpDone(g_wait[i].req);
        if (ready) {
            due[nd++] = g_wait[i];
            g_wait[i].used = 0;
        }
    }
    for (int i = 0; i < nd; i++) {
        lua_State *co = due[i].co;
        lua_checkstack(co, 4);
        if (due[i].kind == W_TIMER) {
            lua_pushnumber(co, t - due[i].start);      /* becomes the return value of wait() */
            resumeThread(co, 1);
        } else {
            char *data = nullptr;
            size_t dn = 0;
            int ok = httpTake(due[i].req, &data, &dn);
            const char *body = data ? data : "";
            if (due[i].kind == W_GET) {
                if (ok) {
                    lua_pushlstring(co, body, dn);     /* becomes the return value of HttpGet */
                    resumeThread(co, 1);
                } else {
                    std::string m = std::string("HttpGet failed: ") + body;
                    lua_pushlstring(co, m.data(), m.size());
                    resumeThread(co, 0, true);         /* HttpGet raises an error */
                }
            } else {                                   /* W_LOAD: loadstring("https://...") */
                int nres;
                if (ok) {
                    nres = compileOnto(co, body, dn, "=loadstring");
                } else {
                    std::string m = std::string("download failed: ") + body;
                    lua_pushnil(co);
                    lua_pushlstring(co, m.data(), m.size());
                    nres = 2;
                }
                resumeThread(co, nres);
            }
            free(data);
        }
        lua_unref(g_L, due[i].ref);
    }
}

/* forget every waiting thread (they are never resumed again); returns how many there were */
int vmStopWaiters(void) {
    int n = 0;
    for (int i = 0; i < MAX_WAIT; i++)
        if (g_wait[i].used) {
            if (g_wait[i].kind != W_TIMER) httpCancel(g_wait[i].req);
            lua_unref(g_L, g_wait[i].ref);
            g_wait[i].used = 0;
            n++;
        }
    return n;
}

}  // namespace cork

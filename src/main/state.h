/* state.h - the overlay's shared state: Java object references and UI flags.
   Defined in state.cpp. */
#pragma once
#include <jni.h>

namespace cork {

extern jobject g_wm, g_ctx, g_btn, g_panel, g_blp, g_plp, g_area, g_hl, g_edit, g_con, g_gut;
extern jobject g_set;        /* the gear button */
extern jobject g_sw;         /* the "Bring to console on run" switch */
extern jobject g_pages[4];   /* 0 = Home, 1 = Editor, 2 = Console, 3 = Settings (size must match NPAGES) */
extern int g_started, g_open, g_attached, g_closing;
extern int g_hiding;         /* 1 = fading out before the overlay is removed */
extern int g_pivx, g_pivy, g_pw, g_ph, g_tab;
extern int g_lines;
extern int g_autoConsole;    /* setting: 1 = switch to the Console tab after a run */
extern int g_fade;           /* 1 = the floating button hasn't faded in yet */

}  // namespace cork

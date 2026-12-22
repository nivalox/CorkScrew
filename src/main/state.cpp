#include <jni.h>
#include "config.h"
#include "state.h"

namespace cork {

jobject g_wm, g_ctx, g_btn, g_panel, g_blp, g_plp, g_area, g_hl, g_edit, g_con, g_gut;
jobject g_set;        /* the gear button */
jobject g_sw;         /* the "Bring to console on run" switch */
jobject g_sb, g_sbTxt, g_prev;   /* Settings: transparency slider, its label, and the button preview */
jobject g_pages[NPAGES];   /* 0 = Home, 1 = Editor, 2 = Console, 3 = Settings */
int g_started = 0, g_open = 0, g_attached = 0, g_closing = 0;
int g_hiding = 0;     /* 1 = fading out before the overlay is removed */
int g_pivx = 0, g_pivy = 0, g_pw = DEF_PW, g_ph = DEF_PH, g_tab = 1;
int g_lines = 1;
int g_autoConsole = 1;   /* setting: 1 = switch to the Console tab after a run */
int g_iconTp = 0;     /* setting: floating button transparency, 0-ICON_TP_MAX percent */
jobject g_inner, g_side;
int g_easter = 0, g_easterOn = 0;
int g_fade = 1;   /* 1 = the floating button hasn't faded in yet */

}  // namespace cork

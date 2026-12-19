/* config.h - sizes, colours, limits and the short JNI name macros used everywhere.
   Only .cpp files include this (after any Luau headers) so the short macro names
   (LP, LL, FL, TV, VW ...) can never clash with a library header. */
#pragma once

#define DEF_PW 900   /* default panel size (replaced on every open) */
#define DEF_PH 600
#define LAND_W 64    /* landscape: panel is 64% of screen width, 84% of height */
#define LAND_H 84
#define PORT_W 92    /* portrait: 92% of width, 45% of height */
#define PORT_H 45
#define SIDE_W 300   /* sidebar width (px) */
#define TAB_H 130    /* height of each tab button (px) */
#define TAB_ANIM 250 /* tab switch animation (ms) */
#define BS 110       /* floating button size (px) */
#define BTN_PAD 20   /* padding around the icon inside the floating button (px) */
#define PRESS_SCALE 0.92f   /* how small a button gets while pressed */
#define TAB_ICON 56         /* tab icon size (px) */
#define TITLE_ICON 48       /* icon size next to the CorkScrew title (px) */
#define NPAGES 4            /* Home, Editor, Console, Settings */
#define SET_TAB 4           /* the Settings page (opened by the gear at the bottom of the sidebar) */
#define HIDE_FADE 220       /* fade-out time when the overlay is hidden (ms) */
#define SET_BTN 110         /* gear button size (px) */
#define SET_PAD 22          /* padding around the gear icon (px) */

#define ACCENT 0x2196F3u   /* glow color (same blue as the button) */
#define GLOW_K 7           /* number of glow layers */
#define GLOW_STEP 2        /* px per layer, so the glow is 14px wide */
#define GLOW_ALPHA 0x1E    /* strength of each layer (0-255) */

#define RUN_SECS 3                       /* a script may use this many seconds of CPU time */
#define MEM_LIMIT (64u * 1024u * 1024u)  /* Luau memory cap (bytes) */
#define OUT_CAP 65536                    /* max output captured per run */
#define OUT_LIMIT (OUT_CAP - 64)
#define CON_MAX 30000                    /* console is trimmed above this many chars... */
#define CON_KEEP 20000                   /* ...down to this many */
#define GUT_MAX 9999                     /* highest line number shown in the gutter */
#define BOOT_FADE 600                    /* fade-in time of the floating button at boot (ms) */

#define LP  "android/view/WindowManager$LayoutParams"
#define LL  "android/widget/LinearLayout"
#define FL  "android/widget/FrameLayout"
#define TV  "android/widget/TextView"
#define VW  "android/view/View"
#define VG  "android/view/ViewGroup"
#define GD  "android/graphics/drawable/GradientDrawable"
#define VPA "android/view/ViewPropertyAnimator"
#define CTXC "android/content/Context"
#define CTX "(Landroid/content/Context;)V"
#define DRAGSIG "(Landroid/view/WindowManager;Landroid/view/WindowManager$LayoutParams;Landroid/view/View;)V"
#define CORK "com/rokori/client/Cork"   /* the one smali helper class (click / drag / run / tick / watch) */

/* actions.h - what the editor / console buttons do. */
#pragma once
#include <jni.h>

namespace cork {

/* run Java string `js` as a script, show the result in the Console tab */
void runString(JNIEnv *env, jstring js, const char *chunk);
/* keep the line-number gutter in step with the editor (called when the text changes) */
void updateGutter(JNIEnv *env);
/* Paste button: insert the clipboard at the cursor (replacing any selection) */
void pasteClip(JNIEnv *env);
/* Copy button (Console): put everything in the console on the clipboard */
void copyConsole(JNIEnv *env);
/* Run Clipboard button: run the clipboard text directly, without touching the editor */
void runClip(JNIEnv *env);
/* Settings: read the "Bring to console on run" switch after it was tapped */
void toggleAutoConsole(JNIEnv *env);

}  // namespace cork

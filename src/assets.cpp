/* assets.cpp - the *_png.inc files must sit next to this file (or be on the -I path). */
#include "assets.h"

namespace cork {

const unsigned char HOME_PNG[] = {
#include "home_png.inc"
};
const int HOME_PNG_LEN = (int)sizeof(HOME_PNG);

const unsigned char NOTEPAD_PNG[] = {
#include "notepad_png.inc"
};
const int NOTEPAD_PNG_LEN = (int)sizeof(NOTEPAD_PNG);

const unsigned char CORKSCREW_PNG[] = {
#include "corkscrew_png.inc"
};
const int CORKSCREW_PNG_LEN = (int)sizeof(CORKSCREW_PNG);

const unsigned char CONSOLE_PNG[] = {
#include "console_png.inc"
};
const int CONSOLE_PNG_LEN = (int)sizeof(CONSOLE_PNG);

const unsigned char SETTINGS_PNG[] = {
#include "settings_png.inc"
};
const int SETTINGS_PNG_LEN = (int)sizeof(SETTINGS_PNG);

const unsigned char AWESOMEITEM_PNG[] = {
#include "awesomeitem_png.inc"
};
const int AWESOMEITEM_PNG_LEN = (int)sizeof(AWESOMEITEM_PNG);

}  // namespace cork

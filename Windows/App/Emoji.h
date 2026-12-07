// Emoji picker: Direct2D + DirectWrite popup drawn borderless with WS_EX_NOACTIVATE.
// Modified for HKey by nghoang1288, 2026-11-01 - 2026-12-07:
//   - Export HKey emoji picker API.
#pragma once
#include <windows.h>

namespace vikey { namespace emoji {
void install(HINSTANCE inst);   // sets instance and preloads emoji index in the background
void toggle();                  // opens the picker, or closes it if open
void languageChanged(int lang); // updates the picker's language segment if open
void settingsChanged();         // after EmojiPicker / EmojiHotkey prefs change
}}

namespace hkey { namespace emoji {
    using namespace vikey::emoji;
}}

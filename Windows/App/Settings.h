// Modified for HKey by nghoang1288, 2026-11-01 - 2026-12-07:
//   - Declare HKey Settings, About, Acknowledgements, and Typing Log windows.
#pragma once
#include <windows.h>
namespace vikey { namespace ui {
void showSettings(HINSTANCE inst, bool firstRun);
void showOnboarding(HINSTANCE inst);
void showAbout(HINSTANCE inst);
void showAcknowledgements(HINSTANCE inst);
void showTypingLog(HINSTANCE inst);
void languageChanged(int lang);
}}

namespace hkey { namespace ui {
    using namespace vikey::ui;
}}

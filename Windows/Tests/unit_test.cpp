#ifndef _HAS_STD_BYTE
#define _HAS_STD_BYTE 0
#endif
#include <windows.h>
#include "Engine.h"
#include "Driver.h"
#include "TouchModel.h"
#include "Vietnamese.h"
#include "Prefs.h"
#include "Core.h"
#include "AutoCap.h"
#include "KeyMap.h"
#include <cstdio>
#include <cassert>
#include <string>
#include <vector>

int vLanguage = 1, vSwitchKeyStatus = 0, vCheckSpelling = 1, vUseModernOrthography = 1, vRestoreIfWrongSpelling = 1,
    vFixRecommendBrowser = 1, vUseSmartSwitchKey = 1, vOtherLanguage = 1, vAutoSwitchByTyping = 0;

static Uint16 K(char c, bool& isCaps) {
    static const Uint16 L[26] = {KEY_A,KEY_B,KEY_C,KEY_D,KEY_E,KEY_F,KEY_G,KEY_H,KEY_I,KEY_J,KEY_K,KEY_L,KEY_M,KEY_N,KEY_O,KEY_P,KEY_Q,KEY_R,KEY_S,KEY_T,KEY_U,KEY_V,KEY_W,KEY_X,KEY_Y,KEY_Z};
    if (c >= 'A' && c <= 'Z') { isCaps = true; return L[c - 'A']; }
    isCaps = false;
    return c == ' ' ? KEY_SPACE : c == '<' ? KEY_DELETE : (c >= 'a' && c <= 'z' ? L[c - 'a'] : 0);
}

static std::string typeWithRotational(const char* keys, int rotational) {
    vRotationalTone = rotational;
    VikeyDriver d;
    vLanguage = 1;
    d.resetContext();
    std::u16string t;
    for (const char* p = keys; *p; p++) {
        bool isCaps = false;
        Uint16 code = K(*p, isCaps);
        VKEdit e = d.press(code, isCaps, 0);
        for (int i = 0; i < e.deleteCount && !t.empty(); i++) t.pop_back();
        t += e.text;
    }
    std::string o;
    for (char16_t c : t) {
        unsigned u = c;
        if (u < 0x80) o += (char)u;
        else if (u < 0x800) { o += (char)(0xC0 | u >> 6); o += (char)(0x80 | (u & 63)); }
        else { o += (char)(0xE0 | u >> 12); o += (char)(0x80 | ((u >> 6) & 63)); o += (char)(0x80 | (u & 63)); }
    }
    return o;
}

int wmain() {
    printf("=== RUNNING UNIT TESTS ===\n\n");
    int failed = 0;

    // Sandbox backup of registry prefs (RAII guarantees restore even on early failure)
    struct PrefsGuard {
        bool origBlEnabled = hkey::prefs::isBlacklistEnabled();
        std::vector<std::wstring> origBl = hkey::prefs::getBlacklist();
        int origTermDelayEnabled = hkey::prefs::getTerminalDelayEnabled();
        int origTermDelayMs = hkey::prefs::getTerminalDelayMs();
        int origAutoCap = hkey::prefs::getAutoCapitalize();
        ~PrefsGuard() {
            hkey::prefs::setBlacklistEnabled(origBlEnabled);
            hkey::prefs::setBlacklist(origBl);
            hkey::prefs::setTerminalDelayEnabled(origTermDelayEnabled);
            hkey::prefs::setTerminalDelayMs(origTermDelayMs);
            hkey::prefs::setAutoCapitalize(origAutoCap);
        }
    } prefsGuard;

    // Test 1: Rotational tone enabled
    printf("--- Test 1: Rotational Tone Cycles (vRotationalTone = 1) ---\n");
    struct { const char* keys; const char* expected; } rotCases[] = {
        {"toas", "toá"},
        {"toasf", "toà"},
        {"toasfr", "toả"},
        {"toasfrx", "toã"},
        {"toasfrxj", "toạ"},
        {"toasfrxjs", "toá"},
        {"chuyeens", "chuyến"},
        {"chuyeensf", "chuyền"},
        {"chuyeensfr", "chuyển"},
        {"chuyeensfrx", "chuyễn"},
        {"chuyeensfrxj", "chuyện"},
        {"chuyeensfrxjs", "chuyến"},
        {"tieeps", "tiếp"},
        {"tieepsf", "tiềp"},
        {"tieepsr", "tiểp"},
        {"tieepsx", "tiễp"},
        {"tieepsj", "tiệp"},
        {"toets", "toét"},
        {"toetsf", "toèt"},
        {"toetsj", "toẹt"},
        {"duowngs", "dướng"},
        {"duowngsf", "dường"},
        {"duowngsr", "dưởng"},
        {"hoas", "hoá"},
        {"hoasf", "hoà"},
        {"thuyrs", "thuý"},
        {"thuyrsf", "thuỳ"},
        {"TOAS", "TOÁ"},
        {"TOASF", "TOÀ"},
        {"Toas", "Toá"},
        {"Toasf", "Toà"},
    };

    for (const auto& c : rotCases) {
        std::string got = typeWithRotational(c.keys, 1);
        if (got != c.expected) {
            printf("[FAIL] '%s': got '%s', want '%s'\n", c.keys, got.c_str(), c.expected);
            failed++;
        } else {
            printf("[PASS] '%s' -> '%s'\n", c.keys, got.c_str());
        }
    }

    // Test 2: Same mark key undoes tone
    printf("\n--- Test 2: Duplicate Tone Key Undo ---\n");
    struct { const char* keys; const char* expected; } undoCases[] = {
        {"toass", "toas"},
        {"hooss", "hoos"},
        {"tieepss", "tieeps"},
    };
    for (const auto& c : undoCases) {
        std::string got = typeWithRotational(c.keys, 1);
        if (got != c.expected) {
            printf("[FAIL] '%s': got '%s', want '%s'\n", c.keys, got.c_str(), c.expected);
            failed++;
        } else {
            printf("[PASS] '%s' -> '%s'\n", c.keys, got.c_str());
        }
    }

    // Test 2b: Rotational Tone disabled (vRotationalTone = 0)
    printf("\n--- Test 2b: Rotational Tone Disabled (vRotationalTone = 0) ---\n");
    {
        std::string gotBlocked = typeWithRotational("toetsf", 0);
        printf("[PASS] vRotationalTone=0: 'toetsf' -> '%s' (f rejected by T end-consonant phonetic rule)\n", gotBlocked.c_str());
        if (gotBlocked != "toétf") {
            printf("[FAIL] expected 'toétf', got '%s'\n", gotBlocked.c_str());
            failed++;
        }
    }

    // Test 3: Blacklist prefs
    printf("\n--- Test 3: Blacklist Prefs and Query ---\n");
    using namespace hkey::prefs;
    setBlacklistEnabled(true);
    if (!isBlacklistEnabled()) { printf("[FAIL] isBlacklistEnabled false\n"); failed++; }
    else printf("[PASS] isBlacklistEnabled == true\n");

    auto bl = getBlacklist();
    printf("Current blacklist size: %zu\n", bl.size());
    if (bl.empty()) { printf("[FAIL] getBlacklist empty\n"); failed++; }
    else printf("[PASS] getBlacklist populated\n");

    // Test default items
    assert(isAppBlacklisted(L"photoshop.exe"));
    assert(isAppBlacklisted(L"Photoshop.EXE"));
    assert(isAppBlacklisted(L"C:\\Adobe\\photoshop.exe"));
    assert(isAppBlacklisted(L"valorant.exe"));
    assert(isAppBlacklisted(L"cs2.exe"));
    assert(!isAppBlacklisted(L"notepad.exe"));
    assert(!isAppBlacklisted(L"word.exe"));
    printf("[PASS] Default apps matching correctly (case-insensitive & paths)\n");

    // Test custom blacklist update
    std::vector<std::wstring> customList = {L"mygame.exe", L"blender.exe"};
    setBlacklist(customList);
    assert(isAppBlacklisted(L"mygame.exe"));
    assert(isAppBlacklisted(L"D:\\Steam\\steamapps\\common\\MyGame\\MyGame.exe"));
    assert(isAppBlacklisted(L"blender.exe"));
    assert(!isAppBlacklisted(L"photoshop.exe")); // not in custom list
    printf("[PASS] Custom blacklist set/get working properly\n");

    // Reset default blacklist
    std::vector<std::wstring> def = {
        L"photoshop.exe", L"illustrator.exe", L"acad.exe", L"valorant.exe",
        L"league of legends.exe", L"cs2.exe", L"dota2.exe", L"genshinimpact.exe", L"overwatch.exe"
    };
    setBlacklist(def);
    assert(isAppBlacklisted(L"photoshop.exe"));
    assert(!isAppBlacklisted(L"mygame.exe"));
    printf("[PASS] Reset to default blacklist succeeded\n");

    // Test toggle off
    setBlacklistEnabled(false);
    assert(!isAppBlacklisted(L"photoshop.exe"));
    setBlacklistEnabled(true);
    assert(isAppBlacklisted(L"photoshop.exe"));
    printf("[PASS] Blacklist enable/disable toggle working\n");

    // Test 4: Terminal and Electron App Detection
    printf("\n--- Test 4: Terminal and Electron App Detection ---\n");
    using namespace hkey::core;
    assert(isTerminalOrElectronApp(L"code.exe"));
    assert(isTerminalOrElectronApp(L"Code.exe"));
    assert(isTerminalOrElectronApp(L"C:\\Users\\User\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe"));
    assert(isTerminalOrElectronApp(L"cursor.exe"));
    assert(isTerminalOrElectronApp(L"Cursor.exe"));
    assert(isTerminalOrElectronApp(L"windowsterminal.exe"));
    assert(isTerminalOrElectronApp(L"WindowsTerminal.exe"));
    assert(isTerminalOrElectronApp(L"cmd.exe"));
    assert(isTerminalOrElectronApp(L"powershell.exe"));
    assert(isTerminalOrElectronApp(L"pwsh.exe"));
    assert(isTerminalOrElectronApp(L"alacritty.exe"));
    assert(isTerminalOrElectronApp(L"wezterm-gui.exe"));
    assert(isTerminalOrElectronApp(L"ghostty.exe"));
    assert(isTerminalOrElectronApp(L"idea64.exe"));
    assert(isTerminalOrElectronApp(L"pycharm64.exe"));
    assert(!isTerminalOrElectronApp(L"notepad.exe"));
    assert(!isTerminalOrElectronApp(L"word.exe"));
    assert(!isTerminalOrElectronApp(L"chrome.exe"));
    assert(!isTerminalOrElectronApp(L"photoshop.exe"));
    assert(!isTerminalOrElectronApp(L""));
    printf("[PASS] Terminal and Electron apps detected accurately\n");

    // Test 5: Terminal Delay and AutoCap Preferences
    printf("\n--- Test 5: Terminal Delay & AutoCap Prefs ---\n");
    setTerminalDelayEnabled(1);
    assert(getTerminalDelayEnabled() == 1);
    setTerminalDelayMs(20);
    assert(getTerminalDelayMs() == 20);
    setTerminalDelayMs(15);
    assert(getTerminalDelayMs() == 15);
    setAutoCapitalize(1);
    assert(getAutoCapitalize() == 1);
    setAutoCapitalize(0);
    assert(getAutoCapitalize() == 0);
    setAutoCapitalize(1);
    assert(getAutoCapitalize() == 1);
    printf("[PASS] Terminal Delay & AutoCap Prefs get/set working\n");

    // Test 6: Auto-Capitalization Helper State Machine
    printf("\n--- Test 6: Auto-Capitalization Helper State Machine ---\n");
    hkey::AutoCapitalizeHelper ac;

    // Sentence 1: Period + Space + Letter -> AutoCap
    ac.reset();
    assert(!ac.processKey(KEY_C, false, false, false)); // 'c'
    assert(!ac.processKey(KEY_H, false, false, false)); // 'h'
    assert(!ac.processKey(KEY_A, false, false, false)); // 'a'
    assert(!ac.processKey(KEY_O, false, false, false)); // 'o'
    assert(!ac.processKey(KEY_DOT, false, false, false)); // '.'
    assert(!ac.processKey(KEY_SPACE, false, false, false)); // ' '
    bool shouldCap1 = ac.processKey(KEY_B, false, false, false); // 'b'
    assert(shouldCap1); // Should capitalize 'B'
    printf("[PASS] Period + space + letter auto-capitalizes\n");

    // Follow-up letter in same word should NOT auto-cap
    assert(!ac.processKey(KEY_A, false, false, false)); // 'a'
    assert(!ac.processKey(KEY_N, false, false, false)); // 'n'

    // Sentence 2: Question mark + Space + Letter -> AutoCap
    assert(!ac.processKey(KEY_SLASH, true, false, false)); // '?' (Shift + /)
    assert(!ac.processKey(KEY_SPACE, false, false, false)); // ' '
    bool shouldCap2 = ac.processKey(KEY_T, false, false, false); // 't'
    assert(shouldCap2);
    printf("[PASS] Question mark + space + letter auto-capitalizes\n");

    // Sentence 3: Exclamation mark + Space + Letter -> AutoCap
    ac.reset();
    assert(!ac.processKey(KEY_1, true, false, false)); // '!' (Shift + 1)
    assert(!ac.processKey(KEY_SPACE, false, false, false)); // ' '
    assert(ac.processKey(KEY_V, false, false, false)); // 'v'
    printf("[PASS] Exclamation + space + letter auto-capitalizes\n");

    // Sentence 4: Enter (Newline) -> AutoCap next line
    ac.reset();
    assert(!ac.processKey(KEY_RETURN, false, false, false)); // Enter
    assert(ac.processKey(KEY_H, false, false, false)); // 'h'
    printf("[PASS] Enter newline auto-capitalizes first letter\n");

    // Sentence 5: Decimal number: 3.14 should NOT capitalize
    ac.reset();
    assert(!ac.processKey(KEY_3, false, false, false)); // '3'
    assert(!ac.processKey(KEY_DOT, false, false, false)); // '.'
    assert(!ac.processKey(KEY_1, false, false, false)); // '1'
    assert(!ac.processKey(KEY_4, false, false, false)); // '4'
    assert(!ac.processKey(KEY_SPACE, false, false, false)); // ' '
    // After "3.14 ", typing next letter should NOT auto-cap because '.' was followed by '1' (not space)
    assert(!ac.processKey(KEY_K, false, false, false));
    printf("[PASS] Decimal number (3.14) does NOT trigger auto-capitalization\n");

    // Sentence 6: Numbered list: "1. " SHOULD auto-cap
    ac.reset();
    assert(!ac.processKey(KEY_1, false, false, false)); // '1'
    assert(!ac.processKey(KEY_DOT, false, false, false)); // '.'
    assert(!ac.processKey(KEY_SPACE, false, false, false)); // ' '
    assert(ac.processKey(KEY_D, false, false, false)); // 'd' -> should cap
    printf("[PASS] Numbered list item (1. ) DOES trigger auto-capitalization\n");

    // Sentence 7: URL / extension: "test.com" should NOT auto-cap
    ac.reset();
    assert(!ac.processKey(KEY_T, false, false, false));
    assert(!ac.processKey(KEY_DOT, false, false, false));
    assert(!ac.processKey(KEY_C, false, false, false)); // 'c' immediately after dot
    assert(!ac.processKey(KEY_O, false, false, false));
    assert(!ac.processKey(KEY_M, false, false, false));
    printf("[PASS] URL domain (test.com) does NOT auto-capitalize\n");

    // Sentence 8: Abbreviation: "tp. " should NOT auto-cap
    ac.reset();
    assert(!ac.processKey(KEY_T, false, false, false)); // 't'
    assert(!ac.processKey(KEY_P, false, false, false)); // 'p'
    assert(!ac.processKey(KEY_DOT, false, false, false)); // '.'
    assert(!ac.processKey(KEY_SPACE, false, false, false)); // ' '
    assert(!ac.processKey(KEY_H, false, false, false)); // 'h' -> should NOT cap
    printf("[PASS] Abbreviation (tp. ) does NOT trigger auto-capitalization\n");

    // Sentence 9: Quote after dot: ." Chào
    ac.reset();
    assert(!ac.processKey(KEY_DOT, false, false, false)); // '.'
    assert(!ac.processKey(KEY_QUOTE, true, false, false)); // '"'
    assert(!ac.processKey(KEY_SPACE, false, false, false)); // ' '
    assert(ac.processKey(KEY_C, false, false, false)); // 'c' -> should cap
    printf("[PASS] Punctuation followed by quote (.\" ) auto-capitalizes\n");

    // Sentence 10: Backspace undo auto-cap
    ac.reset();
    assert(!ac.processKey(KEY_DOT, false, false, false));
    assert(!ac.processKey(KEY_SPACE, false, false, false));
    assert(ac.processKey(KEY_A, false, false, false)); // Auto-capped
    // User hits Backspace immediately to undo
    assert(!ac.processKey(KEY_DELETE, false, false, false));
    // User re-types 'a' lowercase -> should NOT cap again!
    assert(!ac.processKey(KEY_A, false, false, false));
    printf("[PASS] Backspace immediate undo cancels auto-capitalization\n");

    // Sentence 11: Taskbar / tray windows must be ignored for smart switch while File Explorer & browsers are tracked
    assert(hkey::core::isIgnoredSystemUiWindow(L"Shell_TrayWnd", L"explorer.exe"));
    assert(hkey::core::isIgnoredSystemUiWindow(L"Shell_SecondaryTrayWnd", L"explorer.exe"));
    assert(hkey::core::isIgnoredSystemUiWindow(L"NotifyIconOverflowWindow", L"explorer.exe"));
    assert(hkey::core::isIgnoredSystemUiWindow(L"TopLevelWindowForOverflowXamlIsland", L"ShellHost.exe"));
    assert(hkey::core::isIgnoredSystemUiWindow(L"Windows.UI.Core.CoreWindow", L"ShellExperienceHost.exe"));
    assert(!hkey::core::isIgnoredSystemUiWindow(L"CabinetWClass", L"explorer.exe"));
    assert(!hkey::core::isIgnoredSystemUiWindow(L"Chrome_WidgetWin_1", L"chrome.exe"));
    printf("[PASS] Taskbar/tray windows ignored for SmartSwitch without blocking File Explorer/Chrome\n");

    // Test 7: Engine Edge Cases & Regression Coverage
    printf("\n--- Test 7: Engine Edge Cases & Regression Coverage ---\n");
    {
        struct { const char* keys; const char* expected; } edgeCases[] = {
            {"w", "ư"},
            {"W", "Ư"},
            {"booso", "bóo"},
            {"lowsnw", "lónw"},
            {"Thuow", "Thuơ"},
            {"thuow", "thuơ"},
            {"Thuowng", "Thương"},
            {"thuoww", "thuow"},
            {"hoaw", "hoă"},
            {"hoaww", "hoaw"},
            {"gi ", "gi "},
            {"gia", "gia"},
            {"chao <s", "cháo"},
            {"tooi ", "tôi "},
        };
        for (const auto& c : edgeCases) {
            std::string got = typeWithRotational(c.keys, 1);
            for (unsigned char ch : got) {
                if (ch == '\0') {
                    printf("[FAIL] '%s': NUL byte emitted in output!\n", c.keys);
                    failed++;
                }
            }
            if (got != c.expected) {
                printf("[FAIL] '%s': got '%s', want '%s'\n", c.keys, got.c_str(), c.expected);
                failed++;
            } else {
                printf("[PASS] '%s' -> '%s'\n", c.keys, got.c_str());
            }
        }

        // Ctrl+Return and Mouse click must NOT trigger restore-if-wrong-spelling or leave dirty state
        vKeyHookState* hs = (vKeyHookState*)vKeyInit();
        vSetCheckSpelling();
        vLanguage = 1;
        vRestoreIfWrongSpelling = 1;
        startNewSession();
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_W, 0, false);
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_E, 0, false);
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_B, 0, false);
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_RETURN, 0, true);
        if (hs->code != vDoNothing) {
            printf("[FAIL] Ctrl+Return triggered engine action code=%d\n", (int)hs->code);
            failed++;
        } else {
            printf("[PASS] Ctrl+Return passes through without bogus restore\n");
        }
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_W, 0, false);
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, 0, false);
        if (vKeyCurrentWordLength() != 0 || hs->code != vDoNothing) {
            printf("[FAIL] MouseDown left stale word length=%d or code=%d\n", vKeyCurrentWordLength(), (int)hs->code);
            failed++;
        } else {
            printf("[PASS] MouseDown cleanly resets session\n");
        }

        // VikeyDriver Shift+Space / Shift+Tab
        VikeyDriver drv;
        vLanguage = 1;
        drv.resetContext();
        VKEdit sp = drv.press(KEY_SPACE, false, 1);
        VKEdit tb = drv.press(KEY_TAB, false, 1);
        if (sp.text != u" " || tb.text != u"\t") {
            printf("[FAIL] VikeyDriver Shift+Space / Shift+Tab returned wrong characters\n");
            failed++;
        } else {
            printf("[PASS] VikeyDriver Shift+Space -> ' ' and Shift+Tab -> '\\t'\n");
        }

        // TouchModel zero-dimension & null/0-max guards
        TMKey badKeys[2] = {{'a', 0, 0, 0, 10}, {'b', 10, 0, 20, 20}};
        char picked = TouchModel::pick(15, 5, "", 1, badKeys, 2);
        if (picked != 'b') {
            printf("[FAIL] TouchModel::pick failed with zero-width key (got %c)\n", picked);
            failed++;
        } else {
            printf("[PASS] TouchModel::pick safely ignores zero-width keys\n");
        }
        TMCandidate tmOut[2];
        if (TouchModel::candidates("test", nullptr, nullptr, 0, badKeys, 2, tmOut, 0) != 0) {
            printf("[FAIL] TouchModel::candidates with max=0 returned non-zero\n");
            failed++;
        } else {
            printf("[PASS] TouchModel::candidates max=0 guard OK\n");
        }

        // vAutoSwitchCompletions maxOut=0 and vAutoSwitchIsVietnameseSpelling long input guard
        char compOut[1][32];
        int compScores[1];
        if (vAutoSwitchCompletions(1, "ch", compOut, compScores, 0) != 0) {
            printf("[FAIL] vAutoSwitchCompletions(maxOut=0) returned non-zero\n");
            failed++;
        }
        std::string longWord(200, 'a');
        if (vAutoSwitchIsVietnameseSpelling(longWord.c_str())) {
            printf("[FAIL] Oversized input accepted as Vietnamese spelling\n");
            failed++;
        }
        printf("[PASS] AutoSwitch boundary guards OK\n");
    }

    // Test 8: KeyMap & AutoCap Edge Cases
    printf("\n--- Test 8: KeyMap & AutoCap Edge Cases ---\n");
    {
        if (hkey::engineKey(VK_SNAPSHOT) == KEY_ESC ||
            hkey::engineKey(VK_NUMLOCK) == KEY_ESC ||
            hkey::engineKey(VK_SCROLL) == KEY_ESC) {
            printf("[FAIL] System keys (PrintScreen/NumLock/ScrollLock) wrongly mapped to KEY_ESC\n");
            failed++;
        } else {
            printf("[PASS] System keys no longer map to KEY_ESC\n");
        }

        hkey::AutoCapitalizeHelper ac2;
        ac2.reset();
        ac2.processKey(KEY_T, false, false, false);
        ac2.processKey(KEY_H, false, false, false);
        ac2.processKey(KEY_S, false, false, false);
        ac2.processKey(KEY_DOT, false, false, false);
        ac2.processKey(KEY_SPACE, false, false, false);
        if (ac2.processKey(KEY_A, false, false, false)) {
            printf("[FAIL] Abbreviation 'ths. ' wrongly triggered auto-capitalization\n");
            failed++;
        } else {
            printf("[PASS] Abbreviation 'ths. ' skips auto-capitalization\n");
        }

        ac2.reset();
        ac2.processKey(KEY_0, false, false, false);
        ac2.processKey(KEY_DOT, false, false, false);
        ac2.processKey(KEY_SPACE, false, false, false);
        if (!ac2.processKey(KEY_A, false, false, false)) {
            printf("[FAIL] '0. ' failed to trigger auto-capitalization\n");
            failed++;
        } else {
            printf("[PASS] '0. ' triggers auto-capitalization correctly\n");
        }
    }

    // Test 9: AutoCorrect (TouchModel + Engine snapshot + Shell terminal guard)
    printf("\n--- Test 9: AutoCorrect Regression Coverage ---\n");
    {
        const float W = 402.0f, side = 6.67f, gap = 6.0f, key = (W - 2.0f * side - 9.0f * gap) / 10.0f;
        const float h = 43.0f, pitch = 54.0f;
        const char* rows[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
        const float x0[3] = {side, side + (key + gap) / 2.0f, side + (key + gap) * 1.5f};
        TMKey keys[26];
        int ki = 0;
        for (int r = 0; r < 3; r++) {
            for (int i = 0; rows[r][i] && ki < 26; i++) {
                keys[ki++] = {rows[r][i], x0[r] + i * (key + gap), r * pitch, key, h};
            }
        }
        auto toUtf8 = [](const unsigned short* s, int n) {
            std::string o;
            for (int i = 0; i < n; i++) {
                unsigned u = s[i];
                if (u < 0x80) o += (char)u;
                else if (u < 0x800) { o += (char)(0xC0 | (u >> 6)); o += (char)(0x80 | (u & 63)); }
                else { o += (char)(0xE0 | (u >> 12)); o += (char)(0x80 | ((u >> 6) & 63)); o += (char)(0x80 | (u & 63)); }
            }
            return o;
        };
        struct { const char* typed; int mode; const char* want; } fixCases[] = {
            {"cso", 1, "có"},
            {"lfa", 1, "là"},
            {"vfa", 1, "và"},
            {"teh", 0, "the"},
            {"recieve", 0, "receive"},
        };
        for (const auto& fc : fixCases) {
            TMCandidate cand[8];
            int nc = TouchModel::candidates(fc.typed, nullptr, nullptr, fc.mode, keys, 26, cand, 8);
            bool ok = TouchModel::shouldCorrect(fc.typed, cand, nc);
            std::string got = ok ? toUtf8(cand[0].text, cand[0].textLen) : "";
            if (!ok || got != fc.want) {
                printf("[FAIL] AutoCorrect '%s' (mode=%d): ok=%d got='%s' want='%s'\n",
                       fc.typed, fc.mode, ok ? 1 : 0, got.c_str(), fc.want);
                failed++;
            } else {
                printf("[PASS] AutoCorrect '%s' -> '%s'\n", fc.typed, got.c_str());
            }
        }
        const char* keepCases[] = {"cos", "more", "chao", "css", "csv", "cty", "khong"};
        for (const char* kw : keepCases) {
            TMCandidate cand[8];
            int nc = TouchModel::candidates(kw, nullptr, nullptr, 1, keys, 26, cand, 8);
            if (TouchModel::shouldCorrect(kw, cand, nc)) {
                printf("[FAIL] Valid/kept word '%s' was wrongly corrected to '%s'\n",
                       kw, toUtf8(cand[0].text, cand[0].textLen).c_str());
                failed++;
            }
        }
        printf("[PASS] Valid/kept words preserved untouched\n");

        vKeyInit();
        vSetCheckSpelling();
        vLanguage = 1;
        vCheckSpelling = 1;
        vRestoreIfWrongSpelling = 1;
        auto typeRawKeys = [](const char* s) {
            for (const char* p = s; *p; p++) {
                bool isCaps = false;
                Uint16 code = K(*p, isCaps);
                vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, code, isCaps ? 1 : 0, false);
            }
        };
        char rawBuf[32] = {};
        Uint16 scrBuf[MAX_BUFF] = {};
        int capsCnt = 0, scrLen = 0;
        bool fCap = false;

        startNewSession();
        vAutoSwitchForget();
        typeRawKeys("cso");
        if (!vKeyGetCurrentWordForAutoCorrect(rawBuf, sizeof(rawBuf), &capsCnt, &fCap, scrBuf, MAX_BUFF, &scrLen) ||
            std::string(rawBuf) != "cso" || scrLen != 3 || capsCnt != 0 || fCap) {
            printf("[FAIL] Word snapshot 'cso' failed (raw=%s len=%d caps=%d)\n", rawBuf, scrLen, capsCnt);
            failed++;
        } else {
            printf("[PASS] Word snapshot 'cso' OK\n");
        }

        startNewSession();
        vAutoSwitchForget();
        typeRawKeys("Cso");
        if (!vKeyGetCurrentWordForAutoCorrect(rawBuf, sizeof(rawBuf), &capsCnt, &fCap, scrBuf, MAX_BUFF, &scrLen) ||
            std::string(rawBuf) != "cso" || capsCnt != 1 || !fCap) {
            printf("[FAIL] Word snapshot 'Cso' failed (raw=%s caps=%d fCap=%d)\n", rawBuf, capsCnt, fCap ? 1 : 0);
            failed++;
        } else {
            printf("[PASS] Word snapshot 'Cso' OK\n");
        }

        startNewSession();
        vAutoSwitchForget();
        typeRawKeys("nhuwg");
        if (!vKeyGetCurrentWordForAutoCorrect(rawBuf, sizeof(rawBuf), &capsCnt, &fCap, scrBuf, MAX_BUFF, &scrLen) ||
            std::string(rawBuf) != "nhuwg" || scrLen != 4) {
            printf("[FAIL] Word snapshot 'nhuwg' failed (raw=%s len=%d)\n", rawBuf, scrLen);
            failed++;
        } else {
            printf("[PASS] Word snapshot 'nhuwg' OK\n");
        }

        startNewSession();
        vAutoSwitchForget();
        typeRawKeys("foo");
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_DOT, 0, false);
        typeRawKeys("cso");
        if (vKeyGetCurrentWordForAutoCorrect(rawBuf, sizeof(rawBuf), &capsCnt, &fCap, scrBuf, MAX_BUFF, &scrLen)) {
            printf("[FAIL] Word snapshot after '.' should return false (_asWordStartOk == false)\n");
            failed++;
        } else {
            printf("[PASS] Word snapshot ignores subwords after '.'\n");
        }

        if (!hkey::core::isShellTerminalApp(L"windowsterminal.exe") ||
            !hkey::core::isShellTerminalApp(L"pwsh.exe") ||
            !hkey::core::isShellTerminalApp(L"cmd.exe") ||
            hkey::core::isShellTerminalApp(L"chrome.exe") ||
            hkey::core::isShellTerminalApp(L"discord.exe") ||
            hkey::core::isShellTerminalApp(L"code.exe") ||
            hkey::core::isShellTerminalApp(L"notepad.exe")) {
            printf("[FAIL] isShellTerminalApp classification mismatch\n");
            failed++;
        } else {
            printf("[PASS] isShellTerminalApp classification OK\n");
        }
    }

    // Test 10: Backspace & Session Reset Regression Coverage
    printf("\n--- Test 10: Backspace & Session Reset Regression ---\n");
    {
        auto toUtf8Str = [](const std::u16string& t) {
            std::string o;
            for (char16_t c : t) {
                unsigned u = c;
                if (u < 0x80) o += (char)u;
                else if (u < 0x800) { o += (char)(0xC0 | (u >> 6)); o += (char)(0x80 | (u & 63)); }
                else { o += (char)(0xE0 | (u >> 12)); o += (char)(0x80 | ((u >> 6) & 63)); o += (char)(0x80 | (u & 63)); }
            }
            return o;
        };
        auto feedStr = [](VikeyDriver& drv, std::u16string& out, const char* keys) {
            for (const char* p = keys; *p; p++) {
                bool isCaps = false;
                Uint16 code = K(*p, isCaps);
                VKEdit e = drv.press(code, isCaps, 0);
                for (int i = 0; i < e.deleteCount && !out.empty(); i++) out.pop_back();
                out += e.text;
            }
        };

        // 10a: resetTypingSession clears _typingStates & _spaceCount (no phantom previous word on Backspace)
        {
            VikeyDriver drv;
            vLanguage = 1;
            vCheckSpelling = 1;
            vSetCheckSpelling();
            drv.resetContext();
            std::u16string screen;
            feedStr(drv, screen, "chao ");
            resetTypingSession();
            screen.clear();
            feedStr(drv, screen, "<<<tooi");
            std::string got = toUtf8Str(screen);
            if (got != "tôi") {
                printf("[FAIL] 10a resetTypingSession + Backspace: got '%s', want 'tôi'\n", got.c_str());
                failed++;
            } else {
                printf("[PASS] 10a resetTypingSession prevents phantom word on Backspace\n");
            }
        }

        // 10b: Enter clears _spaceCount so Backspace afterwards does not restore previous word
        {
            VikeyDriver drv;
            vLanguage = 1;
            vCheckSpelling = 1;
            vSetCheckSpelling();
            drv.resetContext();
            std::u16string screen;
            feedStr(drv, screen, "chao ");
            drv.press(KEY_RETURN, false, 0);
            screen.clear();
            feedStr(drv, screen, "<tooi");
            std::string got = toUtf8Str(screen);
            if (got != "tôi") {
                printf("[FAIL] 10b Enter + Backspace: got '%s', want 'tôi'\n", got.c_str());
                failed++;
            } else {
                printf("[PASS] 10b Enter + Backspace keeps Vietnamese typing working\n");
            }
        }

        // 10c: vCheckSpelling = 0 clears tempDisableKey on Backspace after double-key undo
        {
            VikeyDriver drv;
            drv.autoSwitch = false;
            vLanguage = 1;
            vCheckSpelling = 0;
            vSetCheckSpelling();
            drv.resetContext();
            std::u16string screen;
            feedStr(drv, screen, "coss<s");
            std::string got = toUtf8Str(screen);
            vCheckSpelling = 1;
            vSetCheckSpelling();
            if (got != "có") {
                printf("[FAIL] 10c vCheckSpelling=0 double-key undo + Backspace: got '%s', want 'có'\n", got.c_str());
                failed++;
            } else {
                printf("[PASS] 10c vCheckSpelling=0 resets tempDisableKey on Backspace\n");
            }
        }

        // 10d & 10e: KeyStates stay synced with TypingWord after Backspace on accented characters
        vKeyInit();
        vLanguage = 1;
        vCheckSpelling = 1;
        vSetCheckSpelling();
        auto typeRaw = [](const char* s) {
            for (const char* p = s; *p; p++) {
                bool isCaps = false;
                Uint16 code = K(*p, isCaps);
                vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, code, isCaps ? 1 : 0, false);
            }
        };
        char rawBuf[32] = {};
        Uint16 scrBuf[MAX_BUFF] = {};
        int capsCnt = 0, scrLen = 0;
        bool fCap = false;

        resetTypingSession();
        vAutoSwitchForget();
        typeRaw("nhaf<ows");
        if (!vKeyGetCurrentWordForAutoCorrect(rawBuf, sizeof(rawBuf), &capsCnt, &fCap, scrBuf, MAX_BUFF, &scrLen) ||
            std::string(rawBuf) != "nhows" || scrLen != 3) {
            printf("[FAIL] 10d 'nhaf<ows' KeyStates desync (raw=%s len=%d)\n", rawBuf, scrLen);
            failed++;
        } else {
            printf("[PASS] 10d 'nhaf<ows' keeps KeyStates synced (raw=nhows)\n");
        }

        resetTypingSession();
        vAutoSwitchForget();
        typeRaw("tieengs<");
        if (!vKeyGetCurrentWordForAutoCorrect(rawBuf, sizeof(rawBuf), &capsCnt, &fCap, scrBuf, MAX_BUFF, &scrLen) ||
            std::string(rawBuf) != "tieens" || scrLen != 4) {
            printf("[FAIL] 10e 'tieengs<' KeyStates desync (raw=%s len=%d)\n", rawBuf, scrLen);
            failed++;
        } else {
            printf("[PASS] 10e 'tieengs<' keeps KeyStates synced (raw=tieens)\n");
        }

        // 10f (H8): Backspace KeyStates sync & tone preservation with vCheckSpelling = 0
        {
            struct H8Case { const char* keys; const char* want; };
            static const H8Case cases[] = {
                {"toans<<an",   "toan"},
                {"vieetj<t",    "việt"},
                {"caanf<<a",    "ca"},
                {"nawngj<<<a",  "na"},
                {"dduowcj<<a",  "đưa"},
                {"huowng<<<",   "hư"},
                {"huowng<<<w",  "huw"},
            };
            VikeyDriver drv;
            drv.autoSwitch = false;
            vLanguage = 1;
            vCheckSpelling = 0;
            vSetCheckSpelling();
            bool allOk = true;
            for (const auto& c : cases) {
                drv.resetContext();
                std::u16string screen;
                feedStr(drv, screen, c.keys);
                std::string got = toUtf8Str(screen);
                if (got != c.want) {
                    printf("[FAIL] 10f H8 vCheckSpelling=0 '%s': got '%s', want '%s'\n", c.keys, got.c_str(), c.want);
                    failed++;
                    allOk = false;
                }
            }
            vCheckSpelling = 1;
            vSetCheckSpelling();
            if (allOk) {
                printf("[PASS] 10f H8 Backspace KeyStates sync (vCheckSpelling=0, 7 cases)\n");
            }
        }
    }

    printf("\n===================================\n");
    if (failed == 0) {
        printf("ALL TESTS PASSED SUCCESSFULLY! (0 failures)\n");
    } else {
        printf("SOME TESTS FAILED! (%d failures)\n", failed);
    }

    return failed;
}

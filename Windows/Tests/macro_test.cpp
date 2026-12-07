#include <windows.h>
#include <cassert>
#include <iostream>
#include <string>
#include <map>
#include "../App/Macro.h"

// Simple test assertions
#define TEST_ASSERT(cond) do { \
    if (!(cond)) { \
        std::cerr << "FAILED: " << #cond << " at line " << __LINE__ << std::endl; \
        return 1; \
    } \
} while(0)

int wmain() {
    std::cout << "Testing Vikey Macro subsystem..." << std::endl;

    // 1. Initialize
    hkey::macro::init();
    hkey::macro::setEnabled(true, false);
    std::map<std::wstring, std::wstring> fixture = {
        {L"k", L"không"},
        {L"dc", L"được"},
        {L"ng", L"người"},
        {L"vn", L"Việt Nam"},
        {L"vk", L"Vikey"}
    };
    hkey::macro::setTableForTesting(fixture);
    std::cout << "Loaded " << hkey::macro::count() << " macros." << std::endl;
    TEST_ASSERT(hkey::macro::count() > 0);

    // 2. Test lowercase lookup
    hkey::macro::reset();
    hkey::macro::onChar(L'k');
    std::wstring repl;
    int len = 0;
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"không");
    TEST_ASSERT(len == 1);

    // 3. Test Title Case lookup (Shift+k)
    hkey::macro::reset();
    hkey::macro::onChar(L'K', false);
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"Không");
    TEST_ASSERT(len == 1);

    // 3b. Test All-Caps single char (CapsLock on: K -> KHÔNG)
    hkey::macro::reset();
    hkey::macro::onChar(L'K', true);
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"KHÔNG");
    TEST_ASSERT(len == 1);

    // 4. Test Multi-char lowercase: "dc" -> "được"
    hkey::macro::reset();
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"được");
    TEST_ASSERT(len == 2);

    // 5. Test Multi-char Title Case: "Dc" -> "Được"
    hkey::macro::reset();
    hkey::macro::onChar(L'D');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"Được");
    TEST_ASSERT(len == 2);

    // 6. Test Multi-char All Uppercase: "DC" -> "ĐƯỢC"
    hkey::macro::reset();
    hkey::macro::onChar(L'D');
    hkey::macro::onChar(L'C');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"ĐƯỢC");
    TEST_ASSERT(len == 2);

    // 7. Test Backspace handling
    hkey::macro::reset();
    hkey::macro::onChar(L'k');
    hkey::macro::onChar(L'a'); // typed "ka"
    hkey::macro::onBackspace(); // backspaced to "k"
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"không");

    // 8. Test Delimiters
    TEST_ASSERT(hkey::macro::isDelimiter(VK_SPACE, 49, false)); // Space
    TEST_ASSERT(hkey::macro::isDelimiter(VK_RETURN, 36, false)); // Enter
    TEST_ASSERT(hkey::macro::isDelimiter(VK_TAB, 48, false)); // Tab
    TEST_ASSERT(hkey::macro::isDelimiter(VK_OEM_COMMA, 43, false)); // ,
    TEST_ASSERT(hkey::macro::isDelimiter(VK_OEM_PERIOD, 47, false)); // .

    // 9. Test Non-matching word
    hkey::macro::reset();
    hkey::macro::onChar(L'x');
    hkey::macro::onChar(L'y');
    hkey::macro::onChar(L'z');
    TEST_ASSERT(!hkey::macro::match(repl, len));

    // 10. Test long word buffer overflow (65 chars + 'k' should NOT trigger 'k:không')
    hkey::macro::reset();
    for (int i = 0; i < 65; i++) {
        hkey::macro::onChar(L'x');
    }
    hkey::macro::onChar(L'k');
    TEST_ASSERT(!hkey::macro::match(repl, len));

    // 10b. Test buffer overflow when shortcut is at beginning (e.g. 'k' + 64 'x' chars)
    hkey::macro::reset();
    hkey::macro::onChar(L'k');
    for (int i = 0; i < 64; i++) {
        hkey::macro::onChar(L'x');
    }
    TEST_ASSERT(!hkey::macro::match(repl, len));

    // 11. Test reset clears overflow
    hkey::macro::reset();
    hkey::macro::onChar(L'k');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"không");

    // 12. Typing "đc" (direct or Telex "ddc") must NOT trigger ASCII macro "dc"
    hkey::macro::reset();
    hkey::macro::onChar(L'đ');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(!hkey::macro::match(repl, len));

    hkey::macro::reset();
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(!hkey::macro::match(repl, len, true));

    // 13. Explicit Vietnamese shortcut "đc" matches via Telex "ddc" in VN mode only
    fixture[L"đc"] = L"đồng chí";
    hkey::macro::setTableForTesting(fixture);
    hkey::macro::reset();
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(!hkey::macro::match(repl, len, false));
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"đồng chí");

    hkey::macro::reset();
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"được");

    // 14. Unicode Title Case & All-Caps on Vietnamese shortcut: "Đc" -> "Đồng chí", "ĐC" -> "ĐỒNG CHÍ"
    hkey::macro::reset();
    hkey::macro::onChar(L'Đ');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"Đồng chí");

    hkey::macro::reset();
    hkey::macro::onChar(L'Đ');
    hkey::macro::onChar(L'C');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"ĐỒNG CHÍ");

    // 15. Internal capitalization preserved when lowercase trigger: "vn" -> "Việt Nam", "VN" -> "VIỆT NAM"
    hkey::macro::reset();
    hkey::macro::onChar(L'v');
    hkey::macro::onChar(L'n');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"Việt Nam");

    hkey::macro::reset();
    hkey::macro::onChar(L'V');
    hkey::macro::onChar(L'N');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"VIỆT NAM");

    std::cout << "All Vikey Macro unit tests PASSED successfully!" << std::endl;
    return 0;
}

#include "PreCompile.h"
#include "AltTabSettings.h"
#include "AltTabWindow.h"
#include "GlobalData.h"
#include "Logger.h"
#include "Utils.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
#include <thread>
#include <sddl.h>

bool IsInvisibleWin10BackgroundAppWindow(HWND hWnd);
LRESULT CALLBACK SearchStringSubclassProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

int main() {
#ifdef _AT_LOGGER
    CreateLogger();
#endif
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    assert(ConvertStringSecurityDescriptorToSecurityDescriptorW(
        ALTTAB_TASK_SECURITY_DESCRIPTOR, SDDL_REVISION_1, &descriptor, nullptr));
    BOOL present = FALSE;
    BOOL defaulted = FALSE;
    PACL acl = nullptr;
    assert(GetSecurityDescriptorDacl(descriptor, &present, &acl, &defaulted));
    assert(present && acl && acl->AceCount == 3);
    PSID everyone = nullptr;
    assert(ConvertStringSidToSidW(L"S-1-1-0", &everyone));
    for (DWORD index = 0; index < acl->AceCount; ++index) {
        ACCESS_ALLOWED_ACE* ace = nullptr;
        assert(GetAce(acl, index, reinterpret_cast<void**>(&ace)));
        assert(ace->Header.AceType == ACCESS_ALLOWED_ACE_TYPE);
        assert(!EqualSid(&ace->SidStart, everyone));
    }
    LocalFree(everyone);
    LocalFree(descriptor);

    const std::wstring mutexName = L"Local\\AltTabBehaviorTests." + std::to_wstring(GetCurrentProcessId());
    assert(CheckSingleInstance(mutexName));
    bool duplicateAccepted = true;
    std::thread duplicate([&]() { duplicateAccepted = CheckSingleInstance(mutexName); });
    duplicate.join();
    assert(!duplicateAccepted);
    assert(!CheckSingleInstance(L"Local\\AltTabBehaviorTests\\Invalid"));

    const std::wstring handoffName = mutexName + L".Handoff";
    bool originalAccepted = false;
    std::thread original([&]() { originalAccepted = CheckSingleInstance(handoffName); });
    original.join();
    assert(originalAccepted);
    assert(CheckSingleInstance(handoffName, 1000));

    assert(!IsInvisibleWin10BackgroundAppWindow(nullptr));
    g_Settings.Layout = SwitcherLayout::List;
    g_IsAltTab = true;
    g_IsAltCtrlTab = true;
    HWND edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    assert(edit);
    g_hSearchString = edit;
    assert(SetWindowSubclass(edit, SearchStringSubclassProc, 1, 0));
    for (const wchar_t character : std::wstring(L"visual code"))
        SendMessageW(edit, WM_CHAR, character, 0);
    assert(g_SearchString == L"visual code");
    assert(RemoveWindowSubclass(edit, SearchStringSubclassProc, 1));
    DestroyWindow(edit);
    g_hSearchString = nullptr;

    g_IsAltBacktick = true;
    g_SelectedIndex = 2;
    DestroyAltTabWindow();
    assert(!g_hAltTabWnd && !g_idThreadAttachTo);
    assert(!g_IsAltTab && !g_IsAltCtrlTab && !g_IsAltBacktick);
    assert(g_SelectedIndex == -1 && g_SearchString.empty());

    assert(EqualsIgnoreCase(L"Docs \u2014 Visual Studio", L"docs \u2014 visual studio"));
    assert(InStr(L"Notes \u2014 \u65e5\u672c\u8a9e", L"\u2014 \u65e5\u672c"));
    assert(EqualsIgnoreCase("Test\xC3\xA9", "test\xC3\xA9"));
    assert(ToLower(L"AbC \u2014 \u65e5\u672c\u8a9e") == L"abc \u2014 \u65e5\u672c\u8a9e");

    std::cout << "AltTab behavior tests passed\n";
    return 0;
}
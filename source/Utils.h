#pragma once
#include <vector>
#include <string>
#include <iostream>
#include <string>
#include <locale>
#include <codecvt>
#include "fuzzywuzzy.h"

#define AT_MIN(a, b)    (((a) < (b)) ? (a) : (b))

bool EnableConsoleWindow();

std::string Trim(const std::string& str, const std::string& seps = " \t\r\n");

std::vector<std::string>  Split(const std::string& s , const std::string& seps  =  " \t");
std::vector<std::wstring> Split(const std::wstring& s, const std::wstring& seps = L" \t");

bool EqualsIgnoreCase(const std::string& s, const std::string& t);

bool EqualsIgnoreCase(const std::wstring& s, const std::wstring& t);

std::wstring ToLower(const std::wstring& s);

std::wstring ToUpper(const std::wstring& s);

std::string WStrToUTF8(const std::wstring& wstr);

std::wstring UTF8ToWStr(const std::string& utf8str);

std::string GetWindowTitleExA(HWND hWnd);

std::wstring GetWindowTitleExW(HWND hWnd);

bool InStr(const std::wstring& str, const std::wstring& substr);

double GetRatioA(const char* s1, const char* s2);

double GetPartialRatioA(const char* s1, const char* s2);

double GetRatioW(const wchar_t* s1, const wchar_t* s2);

FuzzyMatchResult GetPartialRatioW(const wchar_t* s1, const wchar_t* s2);

FuzzyMatchResult GetPartialRatioW(const std::wstring& s1, const std::wstring& s2);

int ScaleValueForDPI(int value, int dpi = 96);

int GetDPIForWindow(HWND hWnd);

bool IsAutoStartTaskActive();
inline constexpr wchar_t ALTTAB_TASK_SECURITY_DESCRIPTOR[] = L"D:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;FA;;;OW)";
bool CreateAutoStartTask(bool runElevated);
bool DeleteAutoStartTask();

std::wstring GetApplicationPath();

bool IsProcessElevated(const bool use_cached_value = true);

bool RestartApplication();

bool RunAsAdmin(const std::wstring& command, const std::wstring& args = L"");

void RelaunchAsAdminAndExit(
	const bool elevated, const bool withElvatedArg, const wchar_t* additionalArguments = L"");

bool IsTaskRunWithHighestPrivileges();

bool CheckSingleInstance(const std::wstring& mutexName, DWORD waitMilliseconds = 0);

bool InitializeCOM();

void UninitializeCOM();

// Keyboard part: NumLock opens the calculator, the numeric keypad types digits only.
#pragma once
#include <windows.h>

namespace numlock {

static void (*onNumLock)() = nullptr;
// Set only by the test, which has to feed the hook with simulated keys.
static ULONG_PTR testTag = 0;

// Digit for a numeric keypad key that arrived as an arrow, Home, Del, etc.; 0 for any other key.
// The separate arrow keys carry the "extended" flag and are left alone.
static WORD keypadDigit(DWORD vk, DWORD flags) {
	if(flags & LLKHF_EXTENDED) return 0;
	switch(vk) {
		case VK_INSERT: return VK_NUMPAD0;
		case VK_END: return VK_NUMPAD1;
		case VK_DOWN: return VK_NUMPAD2;
		case VK_NEXT: return VK_NUMPAD3;
		case VK_LEFT: return VK_NUMPAD4;
		case VK_CLEAR: return VK_NUMPAD5;
		case VK_RIGHT: return VK_NUMPAD6;
		case VK_HOME: return VK_NUMPAD7;
		case VK_UP: return VK_NUMPAD8;
		case VK_PRIOR: return VK_NUMPAD9;
		case VK_DELETE: return VK_DECIMAL;
	}
	return 0;
}

static LRESULT CALLBACK keyboardProc(int code, WPARAM wParam, LPARAM lParam) {
	if(code == HC_ACTION) {
		const KBDLLHOOKSTRUCT *key = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
		const bool simulated = (key->flags & LLKHF_INJECTED) && !(testTag && key->dwExtraInfo == testTag);
		if(!simulated) {
			const bool press = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
			if(key->vkCode == VK_NUMLOCK) {
				static bool down = false;
				if(press && !down && onNumLock) onNumLock();
				down = press;
				// Swallow the key so the numeric keypad stays on.
				return 1;
			}
			if(WORD digit = keypadDigit(key->vkCode, key->flags)) {
				INPUT in = {};
				in.type = INPUT_KEYBOARD;
				in.ki.wVk = digit;
				in.ki.wScan = static_cast<WORD>(key->scanCode);
				in.ki.dwFlags = press ? 0 : KEYEVENTF_KEYUP;
				if(SendInput(1, &in, sizeof(in)) == 1) return 1;
			}
		}
	}
	return CallNextHookEx(nullptr, code, wParam, lParam);
}

// The hook has its own thread: Windows skips a hook that answers late, and then
// a NumLock press made while the calculator is busy would switch the digits off.
static DWORD WINAPI keyboardThread(LPVOID) {
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
	if(!SetWindowsHookExW(WH_KEYBOARD_LL, keyboardProc, GetModuleHandleW(nullptr), 0)) return 1;
	MSG msg;
	while(GetMessageW(&msg, nullptr, 0, 0) > 0) DispatchMessageW(&msg);
	return 0;
}

static void startKeyboard(void (*callback)()) {
	onNumLock = callback;
	HANDLE thread = CreateThread(nullptr, 0, keyboardThread, nullptr, 0, nullptr);
	if(thread) CloseHandle(thread);
}

}

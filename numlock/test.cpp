// Feeds simulated keypad keys to the hook and checks what comes out. An older hook records and stops the result.
#include "keys.h"
#include <cstdio>

static const ULONG_PTR TAG = 0x514E4C;
static int presses = 0;
static DWORD got = 0;
static bool numLockLeaked = false;

static LRESULT CALLBACK record(int code, WPARAM w, LPARAM l) {
	if(code == HC_ACTION) {
		const KBDLLHOOKSTRUCT *k = reinterpret_cast<KBDLLHOOKSTRUCT*>(l);
		if(k->vkCode == VK_NUMLOCK) numLockLeaked = true;
		if(w == WM_KEYDOWN) got = k->vkCode;
		return 1;
	}
	return CallNextHookEx(nullptr, code, w, l);
}

static void pump(DWORD ms) {
	const ULONGLONG end = GetTickCount64() + ms;
	MSG m;
	while(GetTickCount64() < end) {
		while(PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
		MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
	}
}

static DWORD press(WORD vk, bool extended) {
	got = 0;
	INPUT in[2] = {};
	for(int i = 0; i < 2; i++) {
		in[i].type = INPUT_KEYBOARD;
		in[i].ki.wVk = vk;
		in[i].ki.dwExtraInfo = TAG;
		in[i].ki.dwFlags = (extended ? KEYEVENTF_EXTENDEDKEY : 0) | (i ? KEYEVENTF_KEYUP : 0);
	}
	if(SendInput(2, in, sizeof(INPUT)) != 2) printf("SendInput failed: %lu\n", GetLastError());
	pump(100);
	return got;
}

int main() {
	numlock::testTag = TAG;
	if(!SetWindowsHookExW(WH_KEYBOARD_LL, record, GetModuleHandleW(nullptr), 0)) return 2;
	numlock::startKeyboard([](){presses++;});
	pump(500);
	int bad = 0;
	const WORD from[] = {VK_INSERT, VK_END, VK_DOWN, VK_NEXT, VK_LEFT, VK_CLEAR, VK_RIGHT, VK_HOME, VK_UP, VK_PRIOR, VK_DELETE};
	const WORD to[] = {VK_NUMPAD0, VK_NUMPAD1, VK_NUMPAD2, VK_NUMPAD3, VK_NUMPAD4, VK_NUMPAD5, VK_NUMPAD6, VK_NUMPAD7, VK_NUMPAD8, VK_NUMPAD9, VK_DECIMAL};
	for(int i = 0; i < 11; i++) {
		DWORD r = press(from[i], false);
		if(r != to[i]) {printf("key %02X gave %02lX, expected %02X\n", from[i], r, to[i]); bad++;}
	}
	if(press(VK_LEFT, true) != VK_LEFT) {puts("separate arrow key changed"); bad++;}
	for(int i = 0; i < 5; i++) press(VK_NUMLOCK, true);
	if(numLockLeaked) {puts("NumLock reached Windows"); bad++;}
	if(presses != 5) {printf("NumLock presses seen: %d, expected 5\n", presses); bad++;}
	puts(bad ? "FAILED" : "OK");
	return bad ? 1 : 0;
}

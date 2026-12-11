// SPDX-License-Identifier: MIT

/*
 * MSVC:
 *   cl /O2 /MT keyblock.c /link /SUBSYSTEM:WINDOWS user32.lib shell32.lib
 * MinGW:
 *   gcc -O2 -mwindows -o keyblock.exe keyblock.c -luser32 -lshell32
 */

#define WIN32_LEAN_AND_MEAN
#include <shellapi.h>
#include <windows.h>

#define WM_TRAYICON (WM_APP + 1)
#define IDM_EXIT 1001

static HHOOK g_hHook = NULL;
static NOTIFYICONDATAW g_nid;
static HWND g_hWnd = NULL;

static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam,
                                             LPARAM lParam) {
  if (nCode == HC_ACTION) {
    return 1;
  }
  return CallNextHookEx(g_hHook, nCode, wParam, lParam);
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam,
                                LPARAM lParam) {
  switch (msg) {
  case WM_TRAYICON:
    if (LOWORD(lParam) == WM_RBUTTONUP || LOWORD(lParam) == WM_CONTEXTMENU) {
      POINT pt;
      GetCursorPos(&pt);
      HMENU hMenu = CreatePopupMenu();
      AppendMenuW(hMenu, MF_STRING, IDM_EXIT, L"Exit and reset");
      SetForegroundWindow(hWnd);
      TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
                     pt.x, pt.y, 0, hWnd, NULL);
      PostMessageW(hWnd, WM_NULL, 0, 0);
      DestroyMenu(hMenu);
    }
    return 0;

  case WM_COMMAND:
    if (LOWORD(wParam) == IDM_EXIT) {
      DestroyWindow(hWnd);
      return 0;
    }
    break;

  case WM_DESTROY:
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
    if (g_hHook) {
      UnhookWindowsHookEx(g_hHook);
      g_hHook = NULL;
    }
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmdLine,
                   int nShowCmd) {
  (void)hPrev;
  (void)lpCmdLine;
  (void)nShowCmd;

  WNDCLASSW wc = {0};
  wc.lpfnWndProc = WndProc;
  wc.hInstance = hInst;
  wc.lpszClassName = L"KeyBlockWnd";
  RegisterClassW(&wc);

  g_hWnd = CreateWindowExW(0, L"KeyBlockWnd", L"KeyBlock", 0, 0, 0, 0, 0, NULL,
                           NULL, hInst, NULL);
  if (!g_hWnd)
    return 1;

  ZeroMemory(&g_nid, sizeof(g_nid));
  g_nid.cbSize = sizeof(g_nid);
  g_nid.hWnd = g_hWnd;
  g_nid.uID = 1;
  g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
  g_nid.uCallbackMessage = WM_TRAYICON;
  g_nid.hIcon = LoadIconW(NULL, IDI_APPLICATION);
  lstrcpynW(g_nid.szTip, L"Keyboard disabled", 128);
  Shell_NotifyIconW(NIM_ADD, &g_nid);

  g_hHook = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc,
                              GetModuleHandleW(NULL), 0);
  if (!g_hHook) {
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
    DestroyWindow(g_hWnd);
    return 1;
  }

  MSG msg;
  while (GetMessageW(&msg, NULL, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  return 0;
}

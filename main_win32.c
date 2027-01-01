/* main_win32.c - native Windows GUI (pure C, Win32 API only).
 *
 * Controls: a file-select button (GetOpenFileName), a "Recover Password"
 * button, and a read-only multiline edit box that displays the results.
 * Links against user32, gdi32, comdlg32. No third-party dependencies.
 */
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <string.h>
#include "fwscan.h"

#define ID_BTN_SELECT  1001
#define ID_BTN_PROCESS 1002
#define ID_EDIT_PATH   1003
#define ID_EDIT_OUT    1004

static HWND g_btnSelect, g_btnProcess, g_editPath, g_editOut;
static HFONT g_font, g_mono;
static char  g_imagePath[MAX_PATH] = "";

/* Append one line (no newline) to the read-only output edit control. */
static void out_line(const char *line, void *user) {
    (void)user;
    int len = GetWindowTextLengthA(g_editOut);
    SendMessageA(g_editOut, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageA(g_editOut, EM_REPLACESEL, FALSE, (LPARAM)line);
    SendMessageA(g_editOut, EM_SETSEL, -1, -1);
    SendMessageA(g_editOut, EM_REPLACESEL, FALSE, (LPARAM)"\r\n");
    UpdateWindow(g_editOut);
}

static void do_select(HWND hwnd) {
    char file[MAX_PATH] = "";
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof ofn);
    ofn.lStructSize = sizeof ofn;
    ofn.hwndOwner   = hwnd;
    ofn.lpstrFilter = "Firmware images (*.bin;*.rom;*.fd;*.cap)\0*.bin;*.rom;*.fd;*.cap\0All files (*.*)\0*.*\0";
    ofn.lpstrFile   = file;
    ofn.nMaxFile    = sizeof file;
    ofn.lpstrTitle  = "Select a BIOS/UEFI firmware image";
    ofn.Flags       = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (GetOpenFileNameA(&ofn)) {
        strncpy(g_imagePath, file, sizeof g_imagePath - 1);
        g_imagePath[sizeof g_imagePath - 1] = '\0';
        SetWindowTextA(g_editPath, g_imagePath);
        EnableWindow(g_btnProcess, TRUE);
    }
}

static void do_process(HWND hwnd) {
    if (g_imagePath[0] == '\0') return;
    SetWindowTextA(g_editOut, "");            /* clear previous results */
    EnableWindow(g_btnProcess, FALSE);
    EnableWindow(g_btnSelect, FALSE);
    SetCursor(LoadCursor(NULL, IDC_WAIT));

    int n = amitse_process_image(g_imagePath, out_line, NULL);

    SetCursor(LoadCursor(NULL, IDC_ARROW));
    EnableWindow(g_btnProcess, TRUE);
    EnableWindow(g_btnSelect, TRUE);
    if (n < 0)
        MessageBoxA(hwnd, "Extraction failed. See the output box for details.",
                    "AMIPASS", MB_OK | MB_ICONWARNING);
}

static void create_controls(HWND hwnd) {
    g_font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    g_mono = CreateFontA(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                         FIXED_PITCH | FF_MODERN, "Consolas");

    g_btnSelect = CreateWindowA("BUTTON", "Select firmware image...",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 12, 12, 190, 30,
        hwnd, (HMENU)ID_BTN_SELECT, NULL, NULL);

    g_editPath = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY,
        212, 14, 420, 26, hwnd, (HMENU)ID_EDIT_PATH, NULL, NULL);

    g_btnProcess = CreateWindowA("BUTTON", "Recover Password",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_DISABLED, 12, 50, 190, 30,
        hwnd, (HMENU)ID_BTN_PROCESS, NULL, NULL);

    CreateWindowA("STATIC", "Recovered password(s):",
        WS_CHILD | WS_VISIBLE, 12, 92, 300, 20, hwnd, NULL, NULL, NULL);

    g_editOut = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY |
        ES_AUTOVSCROLL, 12, 114, 620, 300, hwnd, (HMENU)ID_EDIT_OUT, NULL, NULL);

    SendMessage(g_btnSelect,  WM_SETFONT, (WPARAM)g_font, TRUE);
    SendMessage(g_btnProcess, WM_SETFONT, (WPARAM)g_font, TRUE);
    SendMessage(g_editPath,   WM_SETFONT, (WPARAM)g_font, TRUE);
    SendMessage(g_editOut,    WM_SETFONT, (WPARAM)g_mono, TRUE);
}

static void layout(HWND hwnd) {
    RECT rc; GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    MoveWindow(g_editPath, 212, 14, (w - 212 - 12 > 80 ? w - 212 - 12 : 80), 26, TRUE);
    MoveWindow(g_editOut, 12, 114, (w - 24 > 80 ? w - 24 : 80),
               (h - 126 > 60 ? h - 126 : 60), TRUE);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:  create_controls(hwnd); return 0;
    case WM_SIZE:    layout(hwnd);          return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mmi = (MINMAXINFO *)lp;
        mmi->ptMinTrackSize.x = 520; mmi->ptMinTrackSize.y = 320; return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN_SELECT:  do_select(hwnd);  return 0;
        case ID_BTN_PROCESS: do_process(hwnd); return 0;
        }
        return 0;
    case WM_DESTROY:
        if (g_mono) DeleteObject(g_mono);
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmd, int show) {
    (void)hPrev; (void)cmd;
    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "AmipassWnd";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(wc.lpszClassName,
        "AMIPASS \x96 AMI BIOS Password Recovery",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 660, 470,
        NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

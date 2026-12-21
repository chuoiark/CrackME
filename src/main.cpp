#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "challenge.hpp"

#include <windows.h>
#include <commctrl.h>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#endif

// Emergency pass kept in binary
extern "C" {
    volatile const char EMERGENCY_PASS_TAG[] = "EMERGENCY_ESCAPE_PASS=Banana";
}

enum class ScreenMode {
    LOCK_SCREEN = 0,
    MINIGAME    = 1
};

enum {
    IDC_LOCK_PASS_EDIT   = 1001,
    IDC_LOCK_UNLOCK_BTN  = 1002,
    IDC_LOCK_STATUS_TXT  = 1003,
    IDC_BTN_DIFF_EASY    = 1004,
    IDC_BTN_DIFF_MED     = 1005,
    IDC_BTN_DIFF_HARD    = 1006,
    IDC_BTN_DIFF_VHARD   = 1007,
    IDC_BTN_DIFF_NMARE   = 1008,

    IDC_TAB_SOURCE       = 2001,
    IDC_TAB_MEMORY       = 2002,
    IDC_TAB_ASM          = 2003,
    IDC_TAB_TRACE        = 2004,
    IDC_LEFT_CORE_EDIT   = 2005,

    IDC_RIGHT_PASS_EDIT  = 3001,
    IDC_RIGHT_CHECK_BTN  = 3002,
    IDC_RIGHT_SHOW_CHK   = 3003,
    IDC_RIGHT_HINT_BTN   = 3004,
    IDC_RIGHT_NEWKEY_BTN = 3005,
    IDC_RIGHT_BACK_BTN   = 3006,
    IDC_RIGHT_LOG_EDIT   = 3007,
    IDC_RIGHT_BADGE_TXT  = 3008,
    IDC_RIGHT_STATS_TXT  = 3009,

    // Built-in Decoder Scratchpad
    IDC_DEC_HEX_EDIT     = 3010,
    IDC_DEC_XOR_EDIT     = 3011,
    IDC_DEC_RUN_BTN      = 3012,
    IDC_DEC_NIB_BTN      = 3013,
    IDC_DEC_OUT_EDIT     = 3014,

    IDT_EMERGENCY_EXIT   = 9001
};

static HINSTANCE g_hInst = nullptr;
static HWND      g_hMainWnd = nullptr;
static HFONT     g_hFontUI = nullptr;
static HFONT     g_hFontTitle = nullptr;
static HFONT     g_hFontMono = nullptr;
static HBRUSH    g_hBgBrush = nullptr;
static HBRUSH    g_hPanelBrush = nullptr;
static HBRUSH    g_hInputBrush = nullptr;

static ScreenMode     g_screen = ScreenMode::LOCK_SCREEN;
static LeftTab        g_tab    = LeftTab::CORE_SOURCE;
static ChallengeState g_state;
static bool           g_showPass = false;

// Lock screen controls
static HWND g_hLockTitle     = nullptr;
static HWND g_hLockSub       = nullptr;
static HWND g_hLockPassEdit  = nullptr;
static HWND g_hLockUnlockBtn = nullptr;
static HWND g_hLockStatus    = nullptr;
static HWND g_hLockMiniTitle = nullptr;
static HWND g_hBtnDiff[5]    = { nullptr };

// Left panel controls
static HWND g_hLeftHeader    = nullptr;
static HWND g_hTabBtns[4]    = { nullptr };
static HWND g_hLeftCoreEdit  = nullptr;

// Right panel controls
static HWND g_hRightHeader   = nullptr;
static HWND g_hRightBadge    = nullptr;
static HWND g_hRightStats    = nullptr;
static HWND g_hRightPassEdit = nullptr;
static HWND g_hRightCheckBtn = nullptr;
static HWND g_hRightShowChk  = nullptr;
static HWND g_hRightHintBtn  = nullptr;
static HWND g_hRightNewBtn   = nullptr;
static HWND g_hRightBackBtn  = nullptr;
static HWND g_hDecTitle      = nullptr;
static HWND g_hDecHexEdit    = nullptr;
static HWND g_hDecXorEdit    = nullptr;
static HWND g_hDecRunBtn     = nullptr;
static HWND g_hDecNibBtn     = nullptr;
static HWND g_hDecOutEdit    = nullptr;
static HWND g_hRightLogEdit  = nullptr;

static WNDPROC g_origLockEditProc  = nullptr;
static WNDPROC g_origRightEditProc = nullptr;

static std::wstring GetWindowTextStr(HWND hwnd) {
    int len = GetWindowTextLengthW(hwnd);
    if (len <= 0) return L"";
    std::wstring buf(len + 1, L'\0');
    GetWindowTextW(hwnd, &buf[0], len + 1);
    buf.resize(len);
    return buf;
}

static void AppendRightLog(const std::wstring& msg) {
    std::wstring cur = GetWindowTextStr(g_hRightLogEdit);
    if (!cur.empty()) cur += L"\r\n";
    cur += msg;
    SetWindowTextW(g_hRightLogEdit, cur.c_str());
    int len = GetWindowTextLengthW(g_hRightLogEdit);
    SendMessageW(g_hRightLogEdit, EM_SETSEL, len, len);
    SendMessageW(g_hRightLogEdit, EM_SCROLLCARET, 0, 0);
}

static void RefreshLeftPanel() {
    std::wstring content;
    switch (g_tab) {
        case LeftTab::CORE_SOURCE: content = BuildCoreSourceText(g_state); break;
        case LeftTab::MEMORY_DUMP: content = BuildMemoryDumpText(g_state); break;
        case LeftTab::ASM_VIEW:    content = BuildAsmViewText(g_state);    break;
        case LeftTab::LIVE_TRACE:  content = g_state.last_trace;           break;
    }
    SetWindowTextW(g_hLeftCoreEdit, content.c_str());

    const wchar_t* labels[4] = {
        L"1. Nhân / Code",
        L"2. RAM & Hex",
        L"3. ASM / VM",
        L"4. Nhật ký"
    };
    for (int i = 0; i < 4; ++i) {
        if ((int)g_tab == i) {
            SetWindowTextW(g_hTabBtns[i], (std::wstring(L"[") + labels[i] + L"]").c_str());
        } else {
            SetWindowTextW(g_hTabBtns[i], labels[i]);
        }
    }
}

static void UpdateRightHeaderStats() {
    wchar_t badge[160];
    swprintf(badge, 160, L"Cấp độ: %ls  |  Trạng thái: %ls",
             DifficultyName(g_state.diff),
             g_state.unlocked ? L"ĐÃ PHÁ GIẢI!" : L"ĐANG KHÓA");
    SetWindowTextW(g_hRightBadge, badge);

    wchar_t stats[160];
    if (g_state.diff == Difficulty::NIGHTMARE) {
        swprintf(stats, 160, L"Lần thử: %d/%d (quá %d sẽ tự đổi key!)  |  Gợi ý: %d/3",
                 g_state.attempts, g_state.nm_max_attempts, g_state.nm_max_attempts, g_state.hint_step);
    } else {
        swprintf(stats, 160, L"Số lần thử: %d  |  Độ dài key: %zu  |  Gợi ý: %d/3",
                 g_state.attempts, g_state.encoded_bytes.size(), g_state.hint_step);
    }
    SetWindowTextW(g_hRightStats, stats);
}

static void TriggerEmergencyExit() {
    SetWindowTextW(g_hLockStatus, L"PASS KHẨN CẤP 'Banana' ĐÃ KÍCH HOẠT! Đang thoát...");
    if (g_screen == ScreenMode::MINIGAME) {
        AppendRightLog(L"!!! PASS KHẨN CẤP 'Banana' ĐƯỢC NHẬP -> ĐANG THOÁT APP !!!");
    }
    SetTimer(g_hMainWnd, IDT_EMERGENCY_EXIT, 750, nullptr);
}

static std::vector<uint8_t> ParseHexBytes(const std::wstring& s) {
    std::vector<uint8_t> out;
    std::wstringstream ss(s);
    std::wstring tok;
    while (ss >> tok) {
        if (tok.size() >= 2 && tok[0] == L'0' && (tok[1] == L'x' || tok[1] == L'X')) {
            tok = tok.substr(2);
        }
        unsigned int v = 0;
        if (swscanf(tok.c_str(), L"%x", &v) == 1) {
            out.push_back((uint8_t)(v & 0xFF));
        }
    }
    return out;
}

static void RunDecoderTool(bool swapNib) {
    auto bytes = ParseHexBytes(GetWindowTextStr(g_hDecHexEdit));
    if (bytes.empty()) {
        SetWindowTextW(g_hDecOutEdit, L"Nhập các byte hex cách nhau bởi dấu cách, vd: 68 4B 44");
        return;
    }
    std::wstring xstr = GetWindowTextStr(g_hDecXorEdit);
    unsigned int xk = 0;
    if (!xstr.empty()) {
        if (xstr.size() >= 2 && xstr[0] == L'0' && (xstr[1] == L'x' || xstr[1] == L'X')) {
            xstr = xstr.substr(2);
        }
        swscanf(xstr.c_str(), L"%x", &xk);
    }

    std::wstring hexOut = L"Hex: ";
    std::wstring ascOut = L" | ASCII: \"";
    for (uint8_t b : bytes) {
        uint8_t v = b;
        if (swapNib) {
            v = (uint8_t)(((v & 0x0F) << 4) | ((v & 0xF0) >> 4));
        }
        v ^= (uint8_t)(xk & 0xFF);
        wchar_t hb[8];
        swprintf(hb, 8, L"%02X ", v);
        hexOut += hb;
        ascOut += (v >= 32 && v <= 126) ? (wchar_t)v : L'.';
    }
    ascOut += L"\"";
    SetWindowTextW(g_hDecOutEdit, (hexOut + ascOut).c_str());
}

static void ShowLockScreenControls(bool show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    ShowWindow(g_hLockTitle, cmd);
    ShowWindow(g_hLockSub, cmd);
    ShowWindow(g_hLockPassEdit, cmd);
    ShowWindow(g_hLockUnlockBtn, cmd);
    ShowWindow(g_hLockStatus, cmd);
    ShowWindow(g_hLockMiniTitle, cmd);
    for (int i = 0; i < 5; ++i) ShowWindow(g_hBtnDiff[i], cmd);
}

static void ShowMiniGameControls(bool show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    ShowWindow(g_hLeftHeader, cmd);
    for (int i = 0; i < 4; ++i) ShowWindow(g_hTabBtns[i], cmd);
    ShowWindow(g_hLeftCoreEdit, cmd);

    ShowWindow(g_hRightHeader, cmd);
    ShowWindow(g_hRightBadge, cmd);
    ShowWindow(g_hRightStats, cmd);
    ShowWindow(g_hRightPassEdit, cmd);
    ShowWindow(g_hRightCheckBtn, cmd);
    ShowWindow(g_hRightShowChk, cmd);
    ShowWindow(g_hRightHintBtn, cmd);
    ShowWindow(g_hRightNewBtn, cmd);
    ShowWindow(g_hRightBackBtn, cmd);
    ShowWindow(g_hDecTitle, cmd);
    ShowWindow(g_hDecHexEdit, cmd);
    ShowWindow(g_hDecXorEdit, cmd);
    ShowWindow(g_hDecRunBtn, cmd);
    ShowWindow(g_hDecNibBtn, cmd);
    ShowWindow(g_hDecOutEdit, cmd);
    ShowWindow(g_hRightLogEdit, cmd);
}

static void LayoutControls(int w, int h) {
    if (g_screen == ScreenMode::LOCK_SCREEN) {
        int cardW = 540;
        if (cardW > w - 40) cardW = w - 40;
        int x = (w - cardW) / 2;
        int y = (h - 370) / 2;
        if (y < 20) y = 20;

        MoveWindow(g_hLockTitle,     x, y,       cardW, 34, TRUE);
        MoveWindow(g_hLockSub,       x, y + 38,  cardW, 24, TRUE);
        MoveWindow(g_hLockPassEdit,  x, y + 72,  cardW - 120, 32, TRUE);
        MoveWindow(g_hLockUnlockBtn, x + cardW - 112, y + 72, 112, 32, TRUE);
        MoveWindow(g_hLockStatus,    x, y + 112, cardW, 26, TRUE);

        MoveWindow(g_hLockMiniTitle, x, y + 160, cardW, 26, TRUE);

        // Top row: 3 buttons, Bottom row: 2 wider buttons
        int bw3 = (cardW - 20) / 3;
        MoveWindow(g_hBtnDiff[0], x,               y + 196, bw3, 52, TRUE);
        MoveWindow(g_hBtnDiff[1], x + bw3 + 10,    y + 196, bw3, 52, TRUE);
        MoveWindow(g_hBtnDiff[2], x + 2*(bw3 + 10),y + 196, bw3, 52, TRUE);

        int bw2 = (cardW - 10) / 2;
        MoveWindow(g_hBtnDiff[3], x,               y + 258, bw2, 52, TRUE);
        MoveWindow(g_hBtnDiff[4], x + bw2 + 10,    y + 258, bw2, 52, TRUE);
    } else {
        int pad = 14;
        int gap = 14;
        int leftW = (int)(w * 0.56) - pad;
        if (leftW < 360) leftW = 360;
        int rightX = pad + leftW + gap;
        int rightW = w - rightX - pad;
        if (rightW < 320) rightW = 320;

        // Left Panel
        MoveWindow(g_hLeftHeader, pad, pad, leftW, 26, TRUE);
        int tabW = (leftW - 18) / 4;
        for (int i = 0; i < 4; ++i) {
            MoveWindow(g_hTabBtns[i], pad + i * (tabW + 6), pad + 32, tabW, 30, TRUE);
        }
        MoveWindow(g_hLeftCoreEdit, pad, pad + 68, leftW, h - (pad + 68) - pad, TRUE);

        // Right Panel
        MoveWindow(g_hRightHeader,   rightX, pad,       rightW, 26, TRUE);
        MoveWindow(g_hRightBadge,    rightX, pad + 30,  rightW, 22, TRUE);
        MoveWindow(g_hRightStats,    rightX, pad + 54,  rightW, 22, TRUE);

        MoveWindow(g_hRightPassEdit, rightX, pad + 84,  rightW - 108, 32, TRUE);
        MoveWindow(g_hRightCheckBtn, rightX + rightW - 100, pad + 84, 100, 32, TRUE);
        MoveWindow(g_hRightShowChk,  rightX, pad + 122, 160, 22, TRUE);

        int b3 = (rightW - 12) / 3;
        MoveWindow(g_hRightHintBtn,  rightX,              pad + 150, b3, 30, TRUE);
        MoveWindow(g_hRightNewBtn,   rightX + b3 + 6,     pad + 150, b3, 30, TRUE);
        MoveWindow(g_hRightBackBtn,  rightX + 2*(b3 + 6), pad + 150, b3, 30, TRUE);

        // Built-in Scratchpad Decoder
        MoveWindow(g_hDecTitle,   rightX, pad + 190, rightW, 20, TRUE);
        int xorW = 68;
        int btnW = 86;
        int hexW = rightW - xorW - 2*btnW - 18;
        if (hexW < 100) hexW = 100;
        MoveWindow(g_hDecHexEdit, rightX,                         pad + 214, hexW, 26, TRUE);
        MoveWindow(g_hDecXorEdit, rightX + hexW + 6,              pad + 214, xorW, 26, TRUE);
        MoveWindow(g_hDecRunBtn,  rightX + hexW + xorW + 12,      pad + 214, btnW, 26, TRUE);
        MoveWindow(g_hDecNibBtn,  rightX + hexW + xorW + btnW + 18, pad + 214, btnW, 26, TRUE);
        MoveWindow(g_hDecOutEdit, rightX,                         pad + 244, rightW, 26, TRUE);

        MoveWindow(g_hRightLogEdit, rightX, pad + 280, rightW, h - (pad + 280) - pad, TRUE);
    }
}

static void SwitchToLockScreen() {
    g_screen = ScreenMode::LOCK_SCREEN;
    ShowMiniGameControls(false);
    ShowLockScreenControls(true);
    SetWindowTextW(g_hLockPassEdit, L"");
    SetWindowTextW(g_hLockStatus, L"");

    RECT rc;
    GetClientRect(g_hMainWnd, &rc);
    LayoutControls(rc.right - rc.left, rc.bottom - rc.top);
    SetFocus(g_hLockPassEdit);
    InvalidateRect(g_hMainWnd, nullptr, TRUE);
}

static void StartMiniGame(Difficulty d) {
    InitChallenge(g_state, d);
    g_tab = LeftTab::CORE_SOURCE;
    g_screen = ScreenMode::MINIGAME;

    ShowLockScreenControls(false);
    ShowMiniGameControls(true);

    SetWindowTextW(g_hRightPassEdit, L"");
    SetWindowTextW(g_hDecOutEdit, L"Kết quả giải mã tạm sẽ hiện ở đây...");
    SetWindowTextW(g_hRightLogEdit,
        L"Đã tạo mật khẩu và bộ tham số mã hóa NGẪU NHIÊN cho lượt này!\r\n"
        L"-> Soi 4 tab bên TRÁI để giải mã hoặc tìm lỗ hổng.\r\n"
        L"-> Dùng công cụ Hex/XOR phía trên nếu cần tính nhanh.\r\n"
        L"-> Pass khẩn cấp mặc định: nhập để thoát ngay khi cần.\r\n"
        L"--------------------------------------------------------");

    UpdateRightHeaderStats();
    RefreshLeftPanel();

    RECT rc;
    GetClientRect(g_hMainWnd, &rc);
    if (rc.right - rc.left < 1020 || rc.bottom - rc.top < 660) {
        SetWindowPos(g_hMainWnd, nullptr, 0, 0, 1140, 720, SWP_NOMOVE | SWP_NOZORDER);
        GetClientRect(g_hMainWnd, &rc);
    }
    LayoutControls(rc.right - rc.left, rc.bottom - rc.top);
    SetFocus(g_hRightPassEdit);
    InvalidateRect(g_hMainWnd, nullptr, TRUE);
}

static void HandleLockScreenAttempt() {
    std::string pass = WideToUtf8(GetWindowTextStr(g_hLockPassEdit));
    if (pass == "Banana") {
        TriggerEmergencyExit();
    } else {
        SetWindowTextW(g_hLockStatus, L"Sai mật khẩu! Hãy chọn độ khó bên dưới để vào Mini-Game dò pass.");
    }
}

static void HandleMiniGameAttempt() {
    std::string pass = WideToUtf8(GetWindowTextStr(g_hRightPassEdit));
    GuessResult r = EvaluateGuess(g_state, pass);
    if (r.is_emergency_exit) {
        TriggerEmergencyExit();
        return;
    }

    AppendRightLog(L"#" + std::to_wstring(g_state.attempts) + L" [" + Utf8ToWide(pass) + L"] -> " + r.summary);
    UpdateRightHeaderStats();
    RefreshLeftPanel();

    if (r.rekeyed) {
        MessageBoxW(g_hMainWnd, r.summary.c_str(), L"ANTI-BRUTEFORCE!", MB_OK | MB_ICONWARNING);
    } else if (r.passed) {
        MessageBoxW(g_hMainWnd, r.summary.c_str(), L"PHÁ GIẢI THÀNH CÔNG!", MB_OK | MB_ICONINFORMATION);
    }
}

static LRESULT CALLBACK EditEnterProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    WNDPROC orig = (hwnd == g_hLockPassEdit) ? g_origLockEditProc : g_origRightEditProc;
    if (msg == WM_KEYDOWN && wp == VK_RETURN) {
        if (hwnd == g_hLockPassEdit) HandleLockScreenAttempt();
        else HandleMiniGameAttempt();
        return 0;
    }
    if (msg == WM_CHAR && wp == L'\r') return 0;
    return CallWindowProcW(orig, hwnd, msg, wp, lp);
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_hBgBrush    = CreateSolidBrush(RGB(20, 24, 31));
        g_hPanelBrush = CreateSolidBrush(RGB(30, 35, 45));
        g_hInputBrush = CreateSolidBrush(RGB(14, 17, 23));

        g_hFontUI    = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                   DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hFontTitle = CreateFontW(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                   DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hFontMono  = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                   FIXED_PITCH | FF_MODERN, L"Consolas");

        // Lock Screen
        g_hLockTitle = CreateWindowW(L"STATIC", L"HỆ THỐNG KHÓA MẬT KHẨU",
            WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 100, 30, hwnd, nullptr, g_hInst, nullptr);
        g_hLockSub = CreateWindowW(L"STATIC", L"Nhập mật khẩu (hoặc pass khẩn cấp để thoát), hoặc chọn độ khó Mini-Game:",
            WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 100, 24, hwnd, nullptr, g_hInst, nullptr);
        g_hLockPassEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_PASSWORD | ES_AUTOHSCROLL,
            0, 0, 100, 30, hwnd, (HMENU)IDC_LOCK_PASS_EDIT, g_hInst, nullptr);
        g_hLockUnlockBtn = CreateWindowW(L"BUTTON", L"Xác nhận",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            0, 0, 100, 30, hwnd, (HMENU)IDC_LOCK_UNLOCK_BTN, g_hInst, nullptr);
        g_hLockStatus = CreateWindowW(L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 100, 24, hwnd, (HMENU)IDC_LOCK_STATUS_TXT, g_hInst, nullptr);

        g_hLockMiniTitle = CreateWindowW(L"STATIC", L"--- CHỌN ĐỘ KHÓ MINI-GAME (TỰ SINH KEY NGẪU NHIÊN) ---",
            WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 100, 24, hwnd, nullptr, g_hInst, nullptr);

        const wchar_t* diffLabels[5] = {
            L"1. DỄ\n(Plaintext + Bugs)",
            L"2. TRUNG BÌNH\n(XOR Động + Leak)",
            L"3. KHÓ\n(Obfuscated + ROL)",
            L"4. RẤT KHÓ\n(Custom VM Bytecode)",
            L"5. ÁC MỘNG\n(CBC + Anti-Brute)"
        };
        int diffIds[5] = {
            IDC_BTN_DIFF_EASY, IDC_BTN_DIFF_MED, IDC_BTN_DIFF_HARD, IDC_BTN_DIFF_VHARD, IDC_BTN_DIFF_NMARE
        };
        for (int i = 0; i < 5; ++i) {
            g_hBtnDiff[i] = CreateWindowW(L"BUTTON", diffLabels[i],
                WS_CHILD | WS_VISIBLE | BS_MULTILINE, 0, 0, 100, 48, hwnd, (HMENU)(INT_PTR)diffIds[i], g_hInst, nullptr);
        }

        // Mini-game Left Panel
        g_hLeftHeader = CreateWindowW(L"STATIC", L"KHUNG TRÁI: TOÀN BỘ NHÂN & BỘ NHỚ APP",
            WS_CHILD | SS_LEFT, 0, 0, 100, 24, hwnd, nullptr, g_hInst, nullptr);
        int tabIds[4] = { IDC_TAB_SOURCE, IDC_TAB_MEMORY, IDC_TAB_ASM, IDC_TAB_TRACE };
        for (int i = 0; i < 4; ++i) {
            g_hTabBtns[i] = CreateWindowW(L"BUTTON", L"Tab",
                WS_CHILD, 0, 0, 100, 28, hwnd, (HMENU)(INT_PTR)tabIds[i], g_hInst, nullptr);
        }
        g_hLeftCoreEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL | WS_VSCROLL | WS_HSCROLL,
            0, 0, 100, 100, hwnd, (HMENU)IDC_LEFT_CORE_EDIT, g_hInst, nullptr);

        // Mini-game Right Panel
        g_hRightHeader = CreateWindowW(L"STATIC", L"KHUNG PHẢI: NHẬP MẬT KHẨU & CÔNG CỤ DÒ",
            WS_CHILD | SS_LEFT, 0, 0, 100, 24, hwnd, nullptr, g_hInst, nullptr);
        g_hRightBadge = CreateWindowW(L"STATIC", L"",
            WS_CHILD | SS_LEFT, 0, 0, 100, 22, hwnd, (HMENU)IDC_RIGHT_BADGE_TXT, g_hInst, nullptr);
        g_hRightStats = CreateWindowW(L"STATIC", L"",
            WS_CHILD | SS_LEFT, 0, 0, 100, 22, hwnd, (HMENU)IDC_RIGHT_STATS_TXT, g_hInst, nullptr);
        g_hRightPassEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | ES_PASSWORD | ES_AUTOHSCROLL,
            0, 0, 100, 30, hwnd, (HMENU)IDC_RIGHT_PASS_EDIT, g_hInst, nullptr);
        g_hRightCheckBtn = CreateWindowW(L"BUTTON", L"Kiểm tra",
            WS_CHILD | BS_DEFPUSHBUTTON, 0, 0, 100, 30, hwnd, (HMENU)IDC_RIGHT_CHECK_BTN, g_hInst, nullptr);
        g_hRightShowChk = CreateWindowW(L"BUTTON", L"Hiện mật khẩu",
            WS_CHILD | BS_AUTOCHECKBOX, 0, 0, 140, 22, hwnd, (HMENU)IDC_RIGHT_SHOW_CHK, g_hInst, nullptr);
        g_hRightHintBtn = CreateWindowW(L"BUTTON", L"Gợi ý",
            WS_CHILD, 0, 0, 100, 28, hwnd, (HMENU)IDC_RIGHT_HINT_BTN, g_hInst, nullptr);
        g_hRightNewBtn = CreateWindowW(L"BUTTON", L"Tạo Key Mới",
            WS_CHILD, 0, 0, 100, 28, hwnd, (HMENU)IDC_RIGHT_NEWKEY_BTN, g_hInst, nullptr);
        g_hRightBackBtn = CreateWindowW(L"BUTTON", L"<- Độ khó",
            WS_CHILD, 0, 0, 100, 28, hwnd, (HMENU)IDC_RIGHT_BACK_BTN, g_hInst, nullptr);

        // Scratchpad Decoder
        g_hDecTitle = CreateWindowW(L"STATIC", L"Công cụ giải mã nhanh (Hex Bytes | XOR Key):",
            WS_CHILD | SS_LEFT, 0, 0, 100, 20, hwnd, nullptr, g_hInst, nullptr);
        g_hDecHexEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"68 4B 44",
            WS_CHILD | ES_AUTOHSCROLL, 0, 0, 100, 24, hwnd, (HMENU)IDC_DEC_HEX_EDIT, g_hInst, nullptr);
        g_hDecXorEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"2A",
            WS_CHILD | ES_AUTOHSCROLL, 0, 0, 60, 24, hwnd, (HMENU)IDC_DEC_XOR_EDIT, g_hInst, nullptr);
        g_hDecRunBtn = CreateWindowW(L"BUTTON", L"XOR->ASC",
            WS_CHILD, 0, 0, 80, 24, hwnd, (HMENU)IDC_DEC_RUN_BTN, g_hInst, nullptr);
        g_hDecNibBtn = CreateWindowW(L"BUTTON", L"SwapNib",
            WS_CHILD, 0, 0, 80, 24, hwnd, (HMENU)IDC_DEC_NIB_BTN, g_hInst, nullptr);
        g_hDecOutEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | ES_READONLY | ES_AUTOHSCROLL, 0, 0, 100, 24, hwnd, (HMENU)IDC_DEC_OUT_EDIT, g_hInst, nullptr);

        g_hRightLogEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
            0, 0, 100, 100, hwnd, (HMENU)IDC_RIGHT_LOG_EDIT, g_hInst, nullptr);

        HWND uiControls[] = {
            g_hLockSub, g_hLockPassEdit, g_hLockUnlockBtn, g_hLockStatus, g_hLockMiniTitle,
            g_hBtnDiff[0], g_hBtnDiff[1], g_hBtnDiff[2], g_hBtnDiff[3], g_hBtnDiff[4],
            g_hLeftHeader, g_hTabBtns[0], g_hTabBtns[1], g_hTabBtns[2], g_hTabBtns[3],
            g_hRightHeader, g_hRightBadge, g_hRightStats, g_hRightPassEdit,
            g_hRightCheckBtn, g_hRightShowChk, g_hRightHintBtn, g_hRightNewBtn, g_hRightBackBtn,
            g_hDecTitle, g_hDecRunBtn, g_hDecNibBtn
        };
        for (HWND c : uiControls) SendMessageW(c, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
        SendMessageW(g_hLockTitle, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
        SendMessageW(g_hLeftCoreEdit, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);
        SendMessageW(g_hRightLogEdit, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);
        SendMessageW(g_hDecHexEdit, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);
        SendMessageW(g_hDecXorEdit, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);
        SendMessageW(g_hDecOutEdit, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);

        g_origLockEditProc  = (WNDPROC)SetWindowLongPtrW(g_hLockPassEdit,  GWLP_WNDPROC, (LONG_PTR)EditEnterProc);
        g_origRightEditProc = (WNDPROC)SetWindowLongPtrW(g_hRightPassEdit, GWLP_WNDPROC, (LONG_PTR)EditEnterProc);

        SwitchToLockScreen();
        return 0;
    }

    case WM_SIZE:
        LayoutControls(LOWORD(lp), HIWORD(lp));
        return 0;

    case WM_TIMER:
        if (wp == IDT_EMERGENCY_EXIT) {
            KillTimer(hwnd, IDT_EMERGENCY_EXIT);
            DestroyWindow(hwnd);
        }
        return 0;

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wp;
        HWND target = (HWND)lp;
        SetBkColor(hdc, RGB(20, 24, 31));
        if (target == g_hLockTitle || target == g_hLeftHeader || target == g_hRightHeader) {
            SetTextColor(hdc, RGB(250, 210, 80));
        } else if (target == g_hRightBadge) {
            SetTextColor(hdc, g_state.unlocked ? RGB(90, 230, 140) : RGB(240, 115, 115));
        } else if (target == g_hLockStatus || target == g_hDecTitle) {
            SetTextColor(hdc, RGB(130, 205, 255));
        } else {
            SetTextColor(hdc, RGB(215, 222, 232));
        }
        return (LRESULT)g_hBgBrush;
    }

    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wp;
        HWND target = (HWND)lp;
        if (target == g_hLeftCoreEdit || target == g_hRightLogEdit || target == g_hDecOutEdit) {
            SetBkColor(hdc, RGB(14, 17, 23));
            SetTextColor(hdc, RGB(165, 235, 195));
            return (LRESULT)g_hInputBrush;
        }
        SetBkColor(hdc, RGB(30, 35, 45));
        SetTextColor(hdc, RGB(240, 244, 250));
        return (LRESULT)g_hPanelBrush;
    }

    case WM_COMMAND: {
        int id = LOWORD(wp);
        switch (id) {
        case IDC_LOCK_UNLOCK_BTN: HandleLockScreenAttempt(); break;
        case IDC_BTN_DIFF_EASY:   StartMiniGame(Difficulty::EASY); break;
        case IDC_BTN_DIFF_MED:    StartMiniGame(Difficulty::MEDIUM); break;
        case IDC_BTN_DIFF_HARD:   StartMiniGame(Difficulty::HARD); break;
        case IDC_BTN_DIFF_VHARD:  StartMiniGame(Difficulty::VERY_HARD); break;
        case IDC_BTN_DIFF_NMARE:  StartMiniGame(Difficulty::NIGHTMARE); break;

        case IDC_TAB_SOURCE: g_tab = LeftTab::CORE_SOURCE; RefreshLeftPanel(); break;
        case IDC_TAB_MEMORY: g_tab = LeftTab::MEMORY_DUMP; RefreshLeftPanel(); break;
        case IDC_TAB_ASM:    g_tab = LeftTab::ASM_VIEW;    RefreshLeftPanel(); break;
        case IDC_TAB_TRACE:  g_tab = LeftTab::LIVE_TRACE;  RefreshLeftPanel(); break;

        case IDC_RIGHT_CHECK_BTN: HandleMiniGameAttempt(); break;
        case IDC_RIGHT_SHOW_CHK: {
            LRESULT chk = SendMessageW(g_hRightShowChk, BM_GETCHECK, 0, 0);
            g_showPass = (chk == BST_CHECKED);
            SendMessageW(g_hRightPassEdit, EM_SETPASSWORDCHAR, g_showPass ? 0 : L'*', 0);
            InvalidateRect(g_hRightPassEdit, nullptr, TRUE);
            SetFocus(g_hRightPassEdit);
            break;
        }
        case IDC_RIGHT_HINT_BTN:
            AppendRightLog(BuildHintText(g_state));
            UpdateRightHeaderStats();
            break;
        case IDC_RIGHT_NEWKEY_BTN:
            StartMiniGame(g_state.diff);
            break;
        case IDC_RIGHT_BACK_BTN:
            SwitchToLockScreen();
            break;
        case IDC_DEC_RUN_BTN:
            RunDecoderTool(false);
            break;
        case IDC_DEC_NIB_BTN:
            RunDecoderTool(true);
            break;
        }
        return 0;
    }

    case WM_DESTROY:
        if (g_hFontUI)     DeleteObject(g_hFontUI);
        if (g_hFontTitle)  DeleteObject(g_hFontTitle);
        if (g_hFontMono)   DeleteObject(g_hFontMono);
        if (g_hBgBrush)    DeleteObject(g_hBgBrush);
        if (g_hPanelBrush) DeleteObject(g_hPanelBrush);
        if (g_hInputBrush) DeleteObject(g_hInputBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    g_hInst = hInstance;
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    if (EMERGENCY_PASS_TAG[0] == '\0') return 1;

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = MainWndProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon         = LoadIconW(nullptr, IDI_SHIELD);
    wc.hbrBackground = CreateSolidBrush(RGB(20, 24, 31));
    wc.lpszClassName = L"BananaCrackMeWndClass";
    RegisterClassExW(&wc);

    g_hMainWnd = CreateWindowExW(
        0, wc.lpszClassName, L"Banana CrackMe v2 - Dynamic Cipher Lab",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 640, 460,
        nullptr, nullptr, hInstance, nullptr);

    if (!g_hMainWnd) return 1;

    ShowWindow(g_hMainWnd, nCmdShow);
    UpdateWindow(g_hMainWnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}

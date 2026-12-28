/* windows.c: the first launch's window on Windows (Win32, common controls 6: windows.manifest); the work is setup.c.
 *
 *   1 the player's ROMs, each checked by MD5 as it is chosen
 *   2 the data made from them, with progress
 *   3 ready: the ROMs can be put away; Play
 *
 * After an update, or in a copy of the game unpacked in a new place, there is only 2, and the game starts by itself. The game's own window
 * comes after this one, in the same run of the program. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "setup.h"

#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 2
#endif
#define WM_SETUP_PROGRESS (WM_APP + 1)
#define WM_SETUP_CHECKED  (WM_APP + 2)
#define WM_SETUP_DONE     (WM_APP + 3)

enum { ID_BACK = 100, ID_GO, ID_CANCEL, ID_PLAY, ID_QUIT, ID_PICK };    /* ID_PICK and up: a ROM's */
enum { WIDTH = 588, X = 24, WIDE = WIDTH - 2 * X, BOTTOM = 552, LONG_PATH = SETUP_LONG, TEXTS = 2048 };      /* BOTTOM: the buttons' row */

static HWND s_wnd, s_bar, s_status, s_go, s_line[SETUP_ROMS], s_red;
static HFONT s_font, s_bold, s_title, s_mono;
static HWND s_ctl[64];
static int s_nctl, s_why, s_working, s_leaving, s_answer;       /* s_answer: -1 while it is open */
static wchar_t s_rom[SETUP_ROMS][LONG_PATH];
static int s_ok[SETUP_ROMS], s_checking[SETUP_ROMS];
static volatile int s_cancel;
static CRITICAL_SECTION s_lock;         /* over the next two */
static wchar_t s_status_text[256];
static double s_fraction;
static char s_err[1024];
static UINT s_dpi = 96;
static wchar_t s_snapshots[LONG_PATH];

static void to8(const wchar_t *w, char *out, int n) { if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, NULL, NULL)) out[0] = 0; }

/* and a control's own ends of lines */
static void to16(const char *s, wchar_t *out, int n)
{
    char t[TEXTS * 2];
    size_t k = 0;
    for (; *s && k < sizeof t - 2; s++) {
        if (*s == '\n')
            t[k++] = '\r';
        t[k++] = *s;
    }
    t[k] = 0;
    if (!MultiByteToWideChar(CP_UTF8, 0, t, -1, out, n))
        out[0] = 0;
}

/* ---- the folders ------------------------------------------------------------------------------ */
const char *setup_beside(void)
{
    static char dir[LONG_PATH];
    wchar_t w[LONG_PATH], *s;
    if (!dir[0]) {
        GetModuleFileNameW(NULL, w, LONG_PATH - 1);
        w[LONG_PATH - 1] = 0;
        if ((s = wcsrchr(w, L'\\')) != NULL)
            *s = 0;
        to8(w, dir, sizeof dir);
    }
    return dir;
}

const char *setup_home(void)
{
    static char dir[LONG_PATH];
    const char *e = getenv("SOM_HOMEDIR");
    if (!dir[0] && e && e[0]) {
        snprintf(dir, sizeof dir, "%s", e);
    } else if (!dir[0]) {
        PWSTR p = NULL;
        char base[LONG_PATH] = "";
        if (SHGetKnownFolderPath(&FOLDERID_RoamingAppData, 0, NULL, &p) == S_OK)
            to8(p, base, sizeof base);
        CoTaskMemFree(p);
        if (!base[0])
            return NULL;
        setup_join(dir, sizeof dir, base, SETUP_ID);
    }
    return dir;
}

int setup_old_saves(int i, char *out, size_t n)
{
    if (i == 0)
        setup_join(out, n, setup_beside(), "save");
    return i == 0;
}

void setup_use_saves(const char *dir)
{
    wchar_t w[LONG_PATH];
    to16(dir, w, LONG_PATH);
    _wputenv_s(L"PORT_SAVEDIR", w);
}

/* ---- layout ------------------------------------------------------------------------------------ */
static int px(int v) { return MulDiv(v, (int)s_dpi, 96); }

static void clear_page(void)
{
    int i;
    for (i = 0; i < s_nctl; i++)
        DestroyWindow(s_ctl[i]);
    s_nctl = 0;
    s_bar = s_status = s_go = s_red = NULL;
    memset(s_line, 0, sizeof s_line);
}

static HWND add(const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id, HFONT font)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, px(x), px(y), px(w), px(h), s_wnd,
                             (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    if (s_nctl < 64)
        s_ctl[s_nctl++] = c;
    return c;
}

/* a text in its own height for the width, which goes on from *y */
static HWND flow(const char *s, int *y, int w, HFONT f, int gap)
{
    wchar_t t[TEXTS];
    RECT r = { 0, 0, px(w), 0 };
    HDC dc = GetDC(s_wnd);
    HGDIOBJ old = SelectObject(dc, f);
    HWND c;
    int h;
    to16(s, t, TEXTS);
    DrawTextW(dc, t, -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
    SelectObject(dc, old);
    ReleaseDC(s_wnd, dc);
    h = MulDiv(r.bottom, 96, (int)s_dpi) + 2;
    c = add(L"STATIC", t, SS_LEFT | SS_NOPREFIX | SS_EDITCONTROL, X, *y, w, h, 0, f);
    *y += h + gap;
    return c;
}

/* a path on one line, shortened in the middle where it is too long */
static void path_line(const char *s, int *y, int gap)
{
    wchar_t t[LONG_PATH];
    to16(s, t, LONG_PATH);
    add(L"STATIC", t, SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS, X, *y, WIDE, 20, 0, s_mono);
    *y += 20 + gap;
}

static HWND button(const wchar_t *s, int x, int y, int id, int def)
{
    return add(L"BUTTON", s, WS_TABSTOP | (def ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON), x, y, 104, 28, id, s_font);
}

/* the row at the bottom right: the one that goes on is the last */
static void buttons(const wchar_t *other, int other_id, const wchar_t *on, int on_id)
{
    HWND b;
    button(other, X + WIDE - 218, BOTTOM, other_id, 0);
    b = button(on, X + WIDE - 104, BOTTOM, on_id, 1);
    if (on_id == ID_GO)
        s_go = b;
    SetFocus(b);
}

static int asks(void) { return s_why == SETUP_ASK || s_why == SETUP_ADD; }

/* ---- SOM_SNAPSHOT: each page to a file, then on ------------------------------------------------------- */
static void work(void);

static void snapshot(void)
{
    static int n;
    wchar_t path[LONG_PATH + 32];
    RECT r;
    HDC dc = GetDC(s_wnd), mem = CreateCompatibleDC(dc);
    HBITMAP bm;
    HGDIOBJ old;
    BITMAPFILEHEADER fh = { 0x4D42, 0, 0, 0, sizeof fh + sizeof(BITMAPINFOHEADER) };
    BITMAPINFOHEADER ih = { sizeof ih, 0, 0, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
    void *bits;
    FILE *f;
    GetClientRect(s_wnd, &r);
    bm = CreateCompatibleBitmap(dc, r.right, r.bottom);
    old = SelectObject(mem, bm);
    PrintWindow(s_wnd, mem, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
    ih.biWidth = r.right;
    ih.biHeight = r.bottom;
    ih.biSizeImage = (DWORD)(r.right * r.bottom * 4);
    fh.bfSize = fh.bfOffBits + ih.biSizeImage;
    bits = calloc(1, ih.biSizeImage);
    SelectObject(mem, old);
    swprintf(path, LONG_PATH + 32, L"%ls\\page%02d.bmp", s_snapshots, ++n);
    if (bits && GetDIBits(dc, bm, 0, (UINT)r.bottom, bits, (BITMAPINFO *)&ih, DIB_RGB_COLORS) && (f = _wfopen(path, L"wb")) != NULL) {
        fwrite(&fh, sizeof fh, 1, f);
        fwrite(&ih, sizeof ih, 1, f);
        fwrite(bits, ih.biSizeImage, 1, f);
        fclose(f);
    }
    free(bits);
    DeleteObject(bm);
    DeleteDC(mem);
    ReleaseDC(s_wnd, dc);
}

static void CALLBACK snapshot_due(HWND w, UINT m, UINT_PTR id, DWORD t)
{
    int i;
    (void)m, (void)t;
    for (i = 0; i < SETUP_ROMS; i++)
        if (s_checking[i])
            return;                             /* (a file's line is to come: the timer goes on) */
    KillTimer(w, id);
    snapshot();
    if (s_working)
        return;
    if (s_go && IsWindowEnabled(s_go))
        work();
    else
        s_answer = 0;
    PostMessageW(w, WM_NULL, 0, 0);
}

static void page_shown(void)
{
    if (s_snapshots[0])
        SetTimer(s_wnd, 1, 400, snapshot_due);
}

/* ---- 1: the ROMs ---------------------------------------------------------------------------------- */
static void start_check(int which);

static void ready(void)
{
    int i, checking = 0;
    for (i = 0; i < SETUP_ROMS; i++)
        checking += s_checking[i];
    if (s_go)
        EnableWindow(s_go, !checking && setup_can_go(s_why, s_ok));
}

static const wchar_t *name_of(const wchar_t *path) { return wcsrchr(path, L'\\') ? wcsrchr(path, L'\\') + 1 : path; }

static void say(int which, const setup_check *c)
{
    char name[LONG_PATH], t[TEXTS];
    wchar_t w[TEXTS];
    if (!s_line[which])
        return;
    to8(name_of(s_rom[which]), name, sizeof name);
    setup_line(which, s_rom[which][0] ? name : NULL, c, t, sizeof t);
    to16(t, w, TEXTS);
    SetWindowTextW(s_line[which], w);
    InvalidateRect(s_line[which], NULL, TRUE);
}

static void page_ask(void)
{
    enum { LINES = 34 };                        /* the height of a file's two lines */
    const int more = s_why == SETUP_ADD;
    char t[128];
    int i, y = 14;
    if (!more)
        s_why = SETUP_ASK;
    clear_page();
    flow(more ? SETUP_ADD_TITLE : SETUP_ASK_TITLE, &y, WIDE, s_title, 6);
    flow(more ? SETUP_ADD_TEXT : SETUP_ASK_TEXT, &y, WIDE, s_font, 14);
    for (i = 0; i < SETUP_ROMS; i++) {
        if (!setup_have(i))
            button(L"Choose...", X + WIDE - 104, y - 3, ID_PICK + i, 0);
        flow(setup_roms[i].title, &y, WIDE - 120, s_bold, 1);
        flow(setup_roms[i].adds, &y, WIDE - 120, s_font, 1);
        snprintf(t, sizeof t, SETUP_WANTED_MD5 "%s", setup_roms[i].md5);
        flow(t, &y, WIDE, s_mono, 0);
        s_line[i] = add(L"STATIC", L"", SS_LEFT | SS_NOPREFIX | SS_EDITCONTROL, X, y, WIDE, LINES, 0, s_mono);
        y += LINES + 12;
        say(i, NULL);
    }
    buttons(more ? L"Not Now" : L"Quit", more ? ID_PLAY : ID_QUIT, more ? L"Add" : L"Set Up", ID_GO);
    for (i = 0; i < SETUP_ROMS; i++)
        if (s_rom[i][0])
            start_check(i);
    ready();
    page_shown();
}

typedef struct check_job { int which; wchar_t path[LONG_PATH]; setup_check c; } check_job;

static DWORD WINAPI check_thread(LPVOID p)
{
    check_job *j = (check_job *)p;
    char *path = malloc(LONG_PATH * 3);
    if (path) {
        to8(j->path, path, LONG_PATH * 3);
        setup_check_rom(j->which, path, &j->c);
        free(path);
    }
    PostMessageW(s_wnd, WM_SETUP_CHECKED, 0, (LPARAM)j);
    return 0;
}

static void start_check(int which)
{
    check_job *j = calloc(1, sizeof *j);
    HANDLE h;
    if (!j)
        return;
    j->which = which;
    wcscpy(j->path, s_rom[which]);
    s_ok[which] = 0;
    s_checking[which]++;
    say(which, NULL);
    ready();
    if ((h = CreateThread(NULL, 0, check_thread, j, 0, NULL)) != NULL)
        CloseHandle(h);
}

static void checked(check_job *j)
{
    s_checking[j->which]--;
    if (!wcscmp(j->path, s_rom[j->which])) {    /* (else another was chosen since) */
        s_ok[j->which] = j->c.ok;
        say(j->which, &j->c);
    }
    free(j);
    ready();
}

static void pick(int which)
{
    static const COMDLG_FILTERSPEC k[2] = { { L"ROM (*.sfc;*.smc)", L"*.sfc;*.smc" }, { L"All files", L"*.*" } };
    IFileOpenDialog *d;
    IShellItem *it;
    PWSTR p;
    if (FAILED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&d)))
        return;
    IFileOpenDialog_SetFileTypes(d, 2, k);
    if (SUCCEEDED(IFileOpenDialog_Show(d, s_wnd)) && SUCCEEDED(IFileOpenDialog_GetResult(d, &it))) {
        if (SUCCEEDED(IShellItem_GetDisplayName(it, SIGDN_FILESYSPATH, &p))) {
            if (wcslen(p) < LONG_PATH) {
                wcscpy(s_rom[which], p);
                start_check(which);
            }
            CoTaskMemFree(p);
        }
        IShellItem_Release(it);
    }
    IFileOpenDialog_Release(d);
}

/* ---- 2: the data ------------------------------------------------------------------------------------ */
static void progress(void *ctx, double f, const char *s)
{
    (void)ctx;
    EnterCriticalSection(&s_lock);
    s_fraction = f;
    if (s)
        to16(s, s_status_text, 256);
    LeaveCriticalSection(&s_lock);
    PostMessageW(s_wnd, WM_SETUP_PROGRESS, 0, 0);
}

static DWORD WINAPI work_thread(LPVOID p)
{
    static char rom[SETUP_ROMS][LONG_PATH * 3];
    const char *names[SETUP_ROMS];
    int i, ok;
    (void)p;
    for (i = 0; i < SETUP_ROMS; i++) {
        to8(s_rom[i], rom[i], sizeof rom[i]);
        names[i] = s_ok[i] ? rom[i] : NULL;
    }
    ok = setup_work(s_why, names, progress, NULL, &s_cancel, s_err, sizeof s_err);
    PostMessageW(s_wnd, WM_SETUP_DONE, (WPARAM)ok, 0);
    return 0;
}

static void work(void)
{
    HANDLE h;
    int y = 20;
    s_cancel = 0;
    s_working = 1;
    clear_page();
    flow(asks() ? SETUP_WORK_TITLE : SETUP_AGAIN_TITLE, &y, WIDE, s_title, 20);
    s_bar = add(PROGRESS_CLASSW, L"", 0, X, y, WIDE, 22, 0, s_font);
    SendMessageW(s_bar, PBM_SETRANGE32, 0, 1000);
    s_status = add(L"STATIC", L"Starting", SS_LEFT | SS_NOPREFIX, X, y + 32, WIDE, 44, 0, s_font);
    if (asks())
        button(L"Cancel", X + WIDE - 104, BOTTOM, ID_CANCEL, 0);
    page_shown();
    h = CreateThread(NULL, SETUP_STACK, work_thread, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (h)
        CloseHandle(h);
    else
        PostMessageW(s_wnd, WM_SETUP_DONE, 0, 0);
}

static void stop(void)
{
    s_cancel = 1;
    if (s_status)
        SetWindowTextW(s_status, L"Stopping...");
}

/* ---- 3: the result ------------------------------------------------------------------------------------ */
static void done(int ok)
{
    int y = 20;
    s_working = 0;
    if (s_leaving) {
        s_answer = 0;
    } else if (ok && !asks()) {
        s_answer = 1;
    } else if (ok) {
        const char *saves = setup_save_dir();
        clear_page();
        flow(SETUP_DONE_TITLE, &y, WIDE, s_title, 12);
        flow(SETUP_DONE_TEXT, &y, WIDE, s_bold, 14);
        flow(SETUP_DATA_TEXT, &y, WIDE, s_font, 2);
        path_line(setup_data_dir(), &y, 12);
        flow(SETUP_SAVES_TEXT, &y, WIDE, s_font, 2);
        path_line(saves ? saves : "", &y, 12);
        flow(SETUP_MORE_TEXT, &y, WIDE, s_font, 12);
        flow(SETUP_KEYS_TEXT " F11 switches to full screen and back.", &y, WIDE, s_font, 0);
        buttons(L"Quit", ID_QUIT, L"Play", ID_PLAY);
        page_shown();
    } else if (s_cancel) {
        page_ask();
    } else {
        clear_page();
        flow(SETUP_FAIL_TITLE, &y, WIDE, s_title, 14);
        s_red = flow(s_err[0] ? s_err : "There is not enough memory.", &y, WIDE, s_font, 0);
        buttons(L"Quit", ID_QUIT, asks() ? L"Back" : L"Choose ROMs", ID_BACK);
        page_shown();
    }
}

/* the window closed: a setup under way is stopped first, and cleans up after itself */
static void leave(void)
{
    if (s_working) {
        s_leaving = 1;
        stop();
    } else {
        s_answer = 0;
    }
}

/* ---- the window -------------------------------------------------------------------------------------- */
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    int i;
    switch (m) {
    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)wp, TRANSPARENT);
        for (i = 0; i < SETUP_ROMS; i++)
            if ((HWND)lp == s_line[i] && s_rom[i][0] && !s_checking[i])
                SetTextColor((HDC)wp, s_ok[i] ? RGB(0, 128, 0) : RGB(192, 0, 0));
        if (s_red && (HWND)lp == s_red)
            SetTextColor((HDC)wp, RGB(192, 0, 0));
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    case WM_COMMAND:
        i = LOWORD(wp) - ID_PICK;
        if (i >= 0 && i < SETUP_ROMS) {
            pick(i);
            return 0;
        }
        switch (LOWORD(wp)) {
        case ID_GO: work(); break;
        case ID_BACK: page_ask(); break;
        case ID_CANCEL: EnableWindow((HWND)lp, FALSE); stop(); break;
        case ID_PLAY: s_answer = 1; break;
        case ID_QUIT: case IDCANCEL: leave(); break;
        }
        return 0;
    case WM_SETUP_CHECKED: checked((check_job *)lp); return 0;
    case WM_SETUP_PROGRESS:
        if (s_bar) {
            EnterCriticalSection(&s_lock);
            SendMessageW(s_bar, PBM_SETPOS, (WPARAM)(s_fraction * 1000), 0);
            if (!s_cancel)
                SetWindowTextW(s_status, s_status_text);
            LeaveCriticalSection(&s_lock);
        }
        return 0;
    case WM_SETUP_DONE: done((int)wp); return 0;
    case WM_CLOSE: leave(); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static HFONT font(LOGFONTW lf, int size, int weight, const wchar_t *face)
{
    if (weight)
        lf.lfWeight = weight;
    if (face)
        wcscpy(lf.lfFaceName, face);
    lf.lfHeight = MulDiv(lf.lfHeight, size, 100);
    return CreateFontIndirectW(&lf);
}

int host_setup(int why)
{
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES };
    HMODULE user = GetModuleHandleW(L"user32.dll"), inst = GetModuleHandleW(NULL);
    UINT (WINAPI *dpi_of)(HWND) = (UINT (WINAPI *)(HWND))(void *)GetProcAddress(user, "GetDpiForWindow");
    BOOL (WINAPI *adjust)(RECT *, DWORD, BOOL, DWORD, UINT) =
        (BOOL (WINAPI *)(RECT *, DWORD, BOOL, DWORD, UINT))(void *)GetProcAddress(user, "AdjustWindowRectExForDpi");
    const char *e = getenv("SOM_SNAPSHOT");
    WNDCLASSW wc;
    NONCLIENTMETRICSW ncm;
    LOGFONTW lf;
    MONITORINFO mi;
    RECT r = { 0, 0, 0, 0 };
    MSG msg;
    HDC dc;
    int sys, i, com;
    InitializeCriticalSection(&s_lock);
    InitCommonControlsEx(&icc);
    com = SUCCEEDED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED));
    if (e)
        to16(e, s_snapshots, LONG_PATH);
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.lpszClassName = L"SecretOfManaSetup";
    RegisterClassW(&wc);
    s_wnd = CreateWindowExW(0, wc.lpszClassName, L"" SETUP_PRODUCT, style, CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, NULL, NULL, inst, NULL);
    dc = GetDC(NULL);
    sys = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(NULL, dc);
    s_dpi = dpi_of ? dpi_of(s_wnd) : (UINT)sys;
    if (!s_dpi)
        s_dpi = 96;
    mi.cbSize = sizeof mi;
    GetMonitorInfoW(MonitorFromWindow(s_wnd, MONITOR_DEFAULTTONEAREST), &mi);
    for (;;) {                                  /* (a small screen with large letters: smaller, until all of it is on it) */
        SetRect(&r, 0, 0, px(WIDTH), px(BOTTOM + 48));
        if (!adjust || !adjust(&r, style, FALSE, 0, s_dpi))
            AdjustWindowRect(&r, style, FALSE);
        if (r.bottom - r.top <= mi.rcWork.bottom - mi.rcWork.top || s_dpi <= 84)
            break;
        s_dpi -= 4;
    }
    SetWindowPos(s_wnd, NULL, (mi.rcWork.left + mi.rcWork.right - r.right + r.left) / 2, (mi.rcWork.top + mi.rcWork.bottom - r.bottom + r.top) / 2,
                 r.right - r.left, r.bottom - r.top, SWP_NOZORDER);
    memset(&ncm, 0, sizeof ncm);
    ncm.cbSize = sizeof ncm;
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
    lf = ncm.lfMessageFont;                     /* (in the whole desktop's size) */
    lf.lfHeight = MulDiv(lf.lfHeight, (int)s_dpi, sys > 0 ? sys : 96);
    s_font = font(lf, 100, 0, NULL);
    s_bold = font(lf, 100, FW_SEMIBOLD, NULL);
    s_title = font(lf, 150, FW_SEMIBOLD, NULL);
    s_mono = font(lf, 100, 0, L"Consolas");
    for (i = 0; i < SETUP_ROMS; i++)
        if (setup_given[i][0])
            to16(setup_given[i], s_rom[i], LONG_PATH);
    s_answer = -1;
    s_why = why;
    if (asks())
        page_ask();
    else
        work();
    ShowWindow(s_wnd, SW_SHOWNORMAL);
    SetForegroundWindow(s_wnd);
    while (s_answer < 0 && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(s_wnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    clear_page();
    DestroyWindow(s_wnd);
    UnregisterClassW(wc.lpszClassName, inst);
    DeleteObject(s_font);
    DeleteObject(s_bold);
    DeleteObject(s_title);
    DeleteObject(s_mono);
    if (com)
        CoUninitialize();
    return s_answer == 1;
}

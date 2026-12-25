/* For the examples with modal dialogs: while a dialog is open the script's own thread waits in it, so a
 * second thread presses the keys. Include after drive.h. */
#ifndef SLIT_EXAMPLE_MODAL_H
#define SLIT_EXAMPLE_MODAL_H

/* ---- the second thread: keys for the open dialog ---- */
enum { SHOT = 0x1000, CTRL = 0x2000, ALT = 0x4000, COPIED = 0x8000, KILL = 0x10000, HELD = 0x20000, SHIFT = 0x40000 };
static HWND front_dialog(void) {
    HWND f = GetForegroundWindow(); DWORD pid = 0;
    GetWindowThreadProcessId(f, &pid);
    return pid == GetCurrentProcessId() && f != ex_h ? f : NULL;
}
static void fail(const wchar_t *what) { ex_say(what); if (ex_log) CloseHandle(ex_log); ExitProcess(9); }
static void (*copied)(void);                 /* the example's own check for COPIED */
static DWORD WINAPI presser(void *arg) {
    const int *k = arg;
    HWND h = NULL;
    for (int i = 0; i < 60 && !(h = front_dialog()); i++) Sleep(50);
    if (!h) fail(L"ABORT: no dialog came");
    if (IsWindowEnabled(ex_h)) fail(L"ABORT: the owner is not disabled");
    if (*k != HELD) { ex_key(VK_RETURN, 1); Sleep(250); }    /* the key that opened it goes up */
    for (; *k; k++) {
        if (*k == HELD) {                        /* still down: its repeats must not answer */
            for (int i = 0; i < 5; i++) { ex_key(VK_RETURN, 0); Sleep(40); }
            if (front_dialog() != h) fail(L"ABORT: a held key answered");
            ex_key(VK_RETURN, 1); Sleep(100); continue;
        }
        if (*k == SHOT) { Sleep(400); ex_say(L"shot"); ex_save(); continue; }
        if (*k == COPIED) { if (copied) copied(); continue; }
        if (*k == KILL) { PostMessageW(ex_h, WM_CLOSE, 0, 0); return 0; }
        if (front_dialog() != h) fail(L"ABORT: the dialog is not in front");
        WORD mod = *k & CTRL ? VK_CONTROL : *k & ALT ? VK_MENU : *k & SHIFT ? VK_SHIFT : 0, vk = (WORD)(*k & 0xFFF);
        if (mod) ex_key(mod, 0);
        ex_key(vk, 0); Sleep(30); ex_key(vk, 1);
        if (mod) ex_key(mod, 1);
        Sleep(200);
    }
    return 0;
}
/* Enter on the focused button opens a dialog; keys answer it. */
static void open_and(const int *keys) {
    HANDLE t = CreateThread(NULL, 0, presser, (void *)keys, 0, NULL);
    ex_guard(); ex_key(VK_RETURN, 0); ex_pump(300);
    if (t) { WaitForSingleObject(t, 5000); CloseHandle(t); }
}

#endif

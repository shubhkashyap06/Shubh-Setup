// The way from a player to the notch, with a made-up player behind the same places Windows uses. It cannot show that Windows
// itself answers like this; that needs a real laptop.
#include <windows.h>
#include <stdio.h>
static HMODULE WINAPI fake_library(const wchar_t *n) { return (HMODULE)(ULONG_PTR)(wcsstr(n, L"shcore") ? 2 : 1); }
static FARPROC WINAPI fake_proc(HMODULE m, const char *n);
#define LoadLibraryW fake_library
#define GetProcAddress fake_proc
#include "../src/media.cpp"
#undef GetProcAddress
#undef LoadLibraryW
#include <shlwapi.h>
HWND islandW, dogW, menuW, sayW, liveHost; HINSTANCE inst; float sc = 1; bool hidden; // what the app has elsewhere
static LONG alive, strings; static int polls, toggled, skipped, back; static bool playing = true, gone = false; static const wchar_t *title = L"One", *artist = L"Someone"; static bool art = true;
enum Kind { FACTORY, OP, INFO, MANAGER_, SESSION, STATE, PROPS, LINE, REF, RAS };
struct Fake { void **places; LONG n; Kind k; Kind gives; };
static Fake *make(Kind k, Kind gives = FACTORY);
static ULONG WINAPI add(Fake *f) { return InterlockedIncrement(&f->n); }
static ULONG WINAPI rel(Fake *f) { LONG n = InterlockedDecrement(&f->n); if (!n) { InterlockedDecrement(&alive); free(f); } return n; }
static HRESULT WINAPI ask(Fake *f, REFIID i, void **o) { if (i == ASYNC_INFO && f->k == OP) { *o = make(INFO); return S_OK; } if (i == STREAM && f->k == RAS) { add(f); *o = f; return S_OK; } *o = nullptr; return E_NOINTERFACE; }
static HRESULT WINAPI wrong(Fake *f) { printf("FAIL a place that is not used, kind %d\n", f->k); fflush(stdout); ExitProcess(1); return E_FAIL; }
struct HSTRING_ { wchar_t s[200]; }; static HRESULT WINAPI s_make(const wchar_t *s, UINT32 n, WinStr *h) { HSTRING_ *x = (HSTRING_ *)calloc(1, sizeof *x); memcpy(x->s, s, n * 2); InterlockedIncrement(&strings); *h = (WinStr)x; return S_OK; }
static HRESULT WINAPI s_free(WinStr h) { free(h); InterlockedDecrement(&strings); return S_OK; } static const wchar_t *WINAPI s_text(WinStr h, UINT32 *) { return ((HSTRING_ *)h)->s; }
static HRESULT WINAPI op_result(Fake *f, void **o) { *o = make(f->gives); return S_OK; }
static HRESULT WINAPI info_status(Fake *, int *s) { *s = ++polls % 3 ? 0 : 1; return S_OK; }
static HRESULT WINAPI request(Fake *, void **o) { *o = make(OP, MANAGER_); return S_OK; }
static HRESULT WINAPI current(Fake *, void **o) { *o = gone ? nullptr : make(SESSION); return S_OK; }
static HRESULT WINAPI props(Fake *, void **o) { *o = make(OP, PROPS); return S_OK; }
static HRESULT WINAPI line_(Fake *, void **o) { *o = make(LINE); return S_OK; }
static HRESULT WINAPI state(Fake *, void **o) { *o = make(STATE); return S_OK; }
static HRESULT WINAPI state_is(Fake *, int *s) { *s = playing ? 4 : 5; return S_OK; }
static HRESULT WINAPI toggle_(Fake *, void **o) { toggled++; playing = !playing; *o = make(OP, STATE); return S_OK; } static HRESULT WINAPI next_(Fake *, void **o) { skipped++; title = L"Two"; art = false; *o = make(OP, STATE); return S_OK; } static HRESULT WINAPI back_(Fake *, void **o) { back++; *o = make(OP, STATE); return S_OK; }
static HRESULT WINAPI p_title(Fake *, WinStr *h) { return s_make(title, (UINT32)wcslen(title), h); } static HRESULT WINAPI p_artist(Fake *, WinStr *h) { return s_make(artist, (UINT32)wcslen(artist), h); }
static HRESULT WINAPI p_art(Fake *, void **o) { *o = art ? make(REF) : nullptr; return S_OK; } static HRESULT WINAPI ref_open(Fake *, void **o) { *o = make(OP, RAS); return S_OK; }
static HRESULT WINAPI l_end(Fake *, long long *t) { *t = 2000000000; return S_OK; } static HRESULT WINAPI l_at(Fake *, long long *t) { *t = 300000000; return S_OK; } static HRESULT WINAPI l_up(Fake *, long long *t) { *t = 0; return S_OK; }
static Fake *make(Kind k, Kind gives) {
  static void *T[10][32]; static bool once; if (!once) { once = true; for (auto &t : T) { for (auto &p : t) p = (void *)wrong; t[0] = (void *)ask; t[1] = (void *)add; t[2] = (void *)rel; }
    T[FACTORY][6] = (void *)request; T[OP][8] = (void *)op_result; T[INFO][7] = (void *)info_status; T[MANAGER_][6] = (void *)current; T[SESSION][7] = (void *)props; T[SESSION][8] = (void *)line_; T[SESSION][9] = (void *)state; T[SESSION][16] = (void *)next_; T[SESSION][17] = (void *)back_; T[SESSION][20] = (void *)toggle_;
    T[STATE][7] = (void *)state_is; T[PROPS][6] = (void *)p_title; T[PROPS][9] = (void *)p_artist; T[PROPS][15] = (void *)p_art; T[LINE][7] = (void *)l_end; T[LINE][10] = (void *)l_at; T[LINE][11] = (void *)l_up; T[REF][6] = (void *)ref_open; }
  Fake *f = (Fake *)calloc(1, sizeof *f); f->places = T[k]; f->n = 1; f->k = k; f->gives = gives; InterlockedIncrement(&alive); return f;
}
static HRESULT WINAPI r_init(int) { return S_OK; } static void WINAPI r_end() {} static HRESULT WINAPI r_factory(WinStr, REFIID i, void **o) { if (i != MANAGER) return E_FAIL; *o = make(FACTORY); return S_OK; }
static HRESULT WINAPI r_stream(IUnknown *, REFIID, void **o) { // a small red picture, wider than it is high
  BYTE b[54 + 8 * 4 * 4] = {'B', 'M'}; *(DWORD *)(b + 2) = sizeof b; b[10] = 54; b[14] = 40; b[18] = 8; b[22] = 4; b[26] = 1; b[28] = 32; for (int i = 0; i < 32; i++) *(DWORD *)(b + 54 + i * 4) = 0xffd02020; *o = SHCreateMemStream(b, sizeof b); return S_OK; }
static FARPROC WINAPI fake_proc(HMODULE, const char *n) { static const struct { const char *n; void *f; } L[] = {{"CreateStreamOverRandomAccessStream", (void *)r_stream}, {"RoInitialize", (void *)r_init}, {"RoUninitialize", (void *)r_end}, {"RoGetActivationFactory", (void *)r_factory}, {"WindowsCreateString", (void *)s_make}, {"WindowsDeleteString", (void *)s_free}, {"WindowsGetStringRawBuffer", (void *)s_text}}; for (auto &x : L) if (!strcmp(x.n, n)) return (FARPROC)x.f; return nullptr; }

static int bad, all; static void is(const char *what, bool ok) { all++; if (!ok) { bad++; printf("FAIL %s\n", what); } }
static Song s; static bool other; static void run(int ms) { ULONGLONG e = GetTickCount64() + ms; other = false; MSG m; while (GetTickCount64() < e) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) if (m.message == WM_APP + 1) other |= media_take(s); Sleep(5); } }
Color hsl(float, float, float, BYTE a) { return Color(a, 200, 100, 100); }
int main() {
  CoInitialize(0); GdiplusStartupInput in; ULONG_PTR tk; GdiplusStartup(&tk, &in, 0); HWND w = CreateWindowW(L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, 0, 0);
  media_start(w, WM_APP + 1, WM_APP + 2, 40); run(900);
  is("a song is there", s.any && s.playing && !wcscmp(s.title, L"One") && !wcscmp(s.artist, L"Someone")); is("it is told as another song", other); is("its time", s.length == 200 && s.at == 30); is("it goes on by itself", media_at(s) >= 30 && media_at(s) <= 32);
  is("its cover", s.cover && s.side == 40 && (s.cover[820] & 0xffffff) == 0xd02020 && s.tone);
  media_do(0); run(900); is("paused", toggled == 1 && s.any && !s.playing); is("the cover stays", s.cover != nullptr); is("and it is no other song", !other);
  media_do(1); run(1600); is("the next one", skipped == 1 && !wcscmp(s.title, L"Two") && other); is("without the old cover", !s.cover);
  media_do(-1); run(900); is("back", back == 1);
  gone = true; run(2600); is("the player was closed", !s.any && !*s.title);
  gone = false; art = true; run(2600); is("and opened again", s.any && s.cover); media_stop(); free(s.cover);
  is("everything was given back", alive == 0 && strings == 0);
  for (int i = 0; i < 20; i++) { media_start(w, WM_APP + 1, WM_APP + 2, 40); Sleep(i * 7); media_stop(); } is("closing at any moment", alive == 0 && strings == 0);
  printf("%d of %d checks of the song passed\n", all - bad, all); fflush(stdout); return bad != 0;
}

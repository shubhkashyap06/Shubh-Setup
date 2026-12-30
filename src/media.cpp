// The song comes from Windows.Media.Control. Our compiler has no header for it, so the calls go by their place in each
// interface. The places and ids are those of Microsoft's own metadata (crate "windows" 0.58, Media/Control/mod.rs).
// All of it happens on a thread of its own, because a player may take its time to answer.
#include "media.h"
#include <objbase.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>

// ---- Windows Runtime, looked up while running, so the app also starts where a part of it is missing
typedef struct HSTRING__ *WinStr;
static HRESULT (WINAPI *ro_init)(int); static void (WINAPI *ro_end)(); static HRESULT (WINAPI *ro_factory)(WinStr, REFIID, void **);
static HRESULT (WINAPI *str_make)(const wchar_t *, UINT32, WinStr *); static HRESULT (WINAPI *str_free)(WinStr); static const wchar_t *(WINAPI *str_text)(WinStr, UINT32 *);
static HRESULT (WINAPI *as_stream)(IUnknown *, REFIID, void **);
template <class F> static bool find(HMODULE m, const char *n, F &f) { f = (F)(void *)(m ? GetProcAddress(m, n) : nullptr); return f != nullptr; }
static bool runtime() {
  HMODULE c = LoadLibraryW(L"combase.dll"), s = LoadLibraryW(L"shcore.dll"); find(s, "CreateStreamOverRandomAccessStream", as_stream);
  return find(c, "RoInitialize", ro_init) & find(c, "RoUninitialize", ro_end) & find(c, "RoGetActivationFactory", ro_factory) & find(c, "WindowsCreateString", str_make) & find(c, "WindowsDeleteString", str_free) & find(c, "WindowsGetStringRawBuffer", str_text);
}
static const GUID ASYNC_INFO = {0x00000036, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}}, MANAGER = {0x2050c4ee, 0x11a0, 0x57de, {0xae, 0xd7, 0xc9, 0x7c, 0x70, 0x33, 0x82, 0x45}}, STREAM = {0x905a0fe1, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}};
// The first six places of every interface here are IUnknown and IInspectable.
enum { REQUEST = 6, CURRENT = 6, RESULT = 8, ASYNC_STATUS = 7, PROPERTIES = 7, TIMELINE = 8, PLAYBACK = 9, NEXT = 16, PREVIOUS = 17, TOGGLE = 20, STATUS = 7, END = 7, POSITION = 10, UPDATED = 11, TITLE = 6, ARTIST = 9, THUMBNAIL = 15, OPEN = 6 };
template <class... A> static HRESULT call(IUnknown *o, int place, A... a) { typedef HRESULT (WINAPI *F)(IUnknown *, A...); return ((F)(*(void ***)o)[place])(o, a...); }
static void drop(IUnknown *o) { if (o) o->Release(); }

static HANDLE worker, wake; static volatile bool quit; static volatile LONG asked; static HWND to; static UINT songMsg, volMsg; static int coverSide;
static CRITICAL_SECTION gate; static Song news; static bool fresh, another;

static IUnknown *result(IUnknown *op) { // waits for what was asked for, then lets go of the question
  IUnknown *i = nullptr, *r = nullptr; int s = 0; if (!op) return nullptr;
  if (SUCCEEDED(op->QueryInterface(ASYNC_INFO, (void **)&i))) {
    for (int n = 0; n < 300 && !quit && SUCCEEDED(call(i, ASYNC_STATUS, &s)) && !s; n++) Sleep(10);
    if (s == 1 && FAILED(call(op, RESULT, &r))) r = nullptr;
    drop(i);
  }
  drop(op); return r;
}
static void words(IUnknown *o, int place, wchar_t *out, int n) { WinStr h = nullptr; *out = 0; if (SUCCEEDED(call(o, place, &h)) && h) { lstrcpynW(out, str_text(h, nullptr), n); str_free(h); } }

static DWORD *picture(IUnknown *properties, Hue &tone) {
  IUnknown *ref = nullptr, *op = nullptr, *ra = nullptr; IStream *st = nullptr; DWORD *out = nullptr; const int n = coverSide;
  if (!as_stream || FAILED(call(properties, THUMBNAIL, &ref)) || !ref) return nullptr;
  if (SUCCEEDED(call(ref, OPEN, &op))) if (IUnknown *s = result(op)) { if (SUCCEEDED(s->QueryInterface(STREAM, (void **)&ra))) as_stream(ra, IID_IStream, (void **)&st); drop(ra); drop(s); }
  drop(ref); if (!st) return nullptr;
  {
    Bitmap b(st); float w = (float)b.GetWidth(), h = (float)b.GetHeight(), s = min(w, h);
    if (b.GetLastStatus() == Ok && s > 0 && (out = (DWORD *)calloc(n * n, 4))) {
      { Bitmap im(n, n, n * 4, PixelFormat32bppPARGB, (BYTE *)out); Graphics g(&im); g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.Clear(Color(255, 24, 24, 28)); g.DrawImage(&b, RectF(0, 0, (float)n, (float)n), (w - s) / 2, (h - s) / 2, s, s, UnitPixel); }
      double r = 0, gr = 0, bl = 0, sum = 0; for (int i = 0; i < n * n; i++) { int R = out[i] >> 16 & 255, G = out[i] >> 8 & 255, B = out[i] & 255; double c = max(R, max(G, B)) - min(R, min(G, B)) + 1; r += R * c; gr += G * c; bl += B * c; sum += c; } // colourful pixels count more
      r /= sum; gr /= sum; bl /= sum; double mx = max(r, max(gr, bl)), d = mx - min(r, min(gr, bl));
      tone = d < 14 ? 0xffe6e6ee : of(hsl((float)((mx == r ? fmod((gr - bl) / d + 6, 6) : mx == gr ? (bl - r) / d + 2 : (r - gr) / d + 4) * 60), .85f, .7f));
    }
  }
  st->Release(); return out;
}
static DWORD WINAPI work(void *) {
  if (!runtime() || FAILED(ro_init(1))) return 0;            // 1: many threads, so nothing has to pump messages
  IUnknown *mgr = nullptr; Song was; int tries = 0; ULONGLONG retry = 0;
  while (!quit) {
    if (!mgr && GetTickCount64() >= retry) {
      static const wchar_t N[] = L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager"; WinStr h = nullptr; IUnknown *f = nullptr, *op = nullptr; retry = GetTickCount64() + 30000;
      if (SUCCEEDED(str_make(N, ARRAYSIZE(N) - 1, &h))) { if (SUCCEEDED(ro_factory(h, MANAGER, (void **)&f)) && f) { if (SUCCEEDED(call(f, REQUEST, &op))) mgr = result(op); drop(f); } str_free(h); }
    }
    IUnknown *s = nullptr; if (mgr && FAILED(call(mgr, CURRENT, &s))) { drop(mgr); mgr = s = nullptr; }
    int k = InterlockedExchange(&asked, 0); // 1 before, 2 play or pause, 3 next
    if (k) { IUnknown *op = nullptr; bool done = s && SUCCEEDED(call(s, k == 1 ? PREVIOUS : k == 2 ? TOGGLE : NEXT, &op)); drop(op);
      if (!done) { INPUT i[2] = {}; i[0].type = i[1].type = INPUT_KEYBOARD; i[0].ki.wVk = i[1].ki.wVk = k == 1 ? VK_MEDIA_PREV_TRACK : k == 2 ? VK_MEDIA_PLAY_PAUSE : VK_MEDIA_NEXT_TRACK; i[1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(2, i, sizeof(INPUT)); }
      Sleep(180); }                                          // the player needs a moment before it says so
    Song now; DWORD *cover = nullptr;
    if (s) {
      IUnknown *p = nullptr, *op = nullptr; int st = 0; if (SUCCEEDED(call(s, PLAYBACK, &p)) && p) { call(p, STATUS, &st); drop(p); } now.playing = st == 4;
      if (SUCCEEDED(call(s, PROPERTIES, &op))) if ((p = result(op))) {
        words(p, TITLE, now.title, 160); words(p, ARTIST, now.artist, 160); now.any = *now.title != 0;
        if (wcscmp(now.title, was.title) || wcscmp(now.artist, was.artist)) tries = 0;
        if (now.any && tries < 3 && (cover = picture(p, now.tone))) tries = 3; else if (tries < 3) tries++; // some players bring the picture later
        drop(p); }
      p = nullptr; if (now.any && SUCCEEDED(call(s, TIMELINE, &p)) && p) {
        long long at = 0, end = 0, up = 0, t; call(p, POSITION, &at); call(p, END, &end); call(p, UPDATED, &up); FILETIME f; GetSystemTimeAsFileTime(&f); t = (long long)f.dwHighDateTime << 32 | f.dwLowDateTime;
        if (now.playing && up > 0 && t > up && t - up < end) at += t - up;
        now.length = (int)(end / 10000000); now.at = (int)(min(at, end) / 10000000); drop(p); }
      now.when = GetTickCount64(); drop(s);
    }
    bool other = wcscmp(now.title, was.title) || wcscmp(now.artist, was.artist);
    if (other || cover || now.any != was.any || now.playing != was.playing || now.length != was.length || labs((long)now.at - (long)media_at(was)) > 2) {
      EnterCriticalSection(&gate); DWORD *old = news.cover; Hue tone = news.tone; int side = news.side; news = now;
      if (cover) { free(old); news.cover = cover; news.side = coverSide; } else if (other) { free(old); news.cover = nullptr; news.side = -1; } else { news.cover = old; news.side = side; news.tone = tone; } // -1: the one shown is not its own
      another |= other && now.any; fresh = true; LeaveCriticalSection(&gate); was = now; was.cover = nullptr; PostMessageW(to, songMsg, 0, 0);
    }
    WaitForSingleObject(wake, mgr ? 2000 : 30000);
  }
  drop(mgr); ro_end(); return 0;
}
int media_at(const Song &s) { int t = s.at + (s.playing ? (int)((GetTickCount64() - s.when) / 1000) : 0); return s.length ? min(t, s.length) : t; }
bool media_take(Song &s) {
  EnterCriticalSection(&gate); bool o = another; if (fresh) { DWORD *c = s.cover; Hue t = s.tone; int n = s.side; s = news; if (news.cover) free(c); else if (news.side < 0) { free(c); s.side = 0; } else { s.cover = c; s.tone = t; s.side = n; } news.cover = nullptr; news.side = 0; }
  fresh = another = false; LeaveCriticalSection(&gate); return o;
}
void media_do(int what) { if (worker) { InterlockedExchange(&asked, what + 2); SetEvent(wake); } }

// ---- Volume
static const GUID MINE = {0x5b0a7c3e, 0x2d41, 0x4f6b, {0x9a, 0x17, 0x6c, 0x0e, 0x53, 0x68, 0x75, 0x62}}; // marks the changes the notch makes, so that it does not report them to itself
static IAudioEndpointVolume *vol; static wchar_t volOf[200];
struct Ear : IAudioEndpointVolumeCallback {                 // there is only one, and it stays
  STDMETHODIMP QueryInterface(REFIID i, void **o) override { if (i == __uuidof(IUnknown) || i == __uuidof(IAudioEndpointVolumeCallback)) { *o = this; return S_OK; } *o = nullptr; return E_NOINTERFACE; }
  STDMETHODIMP_(ULONG) AddRef() override { return 2; } STDMETHODIMP_(ULONG) Release() override { return 1; }
  STDMETHODIMP OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA d) override { if (d && d->guidEventContext != MINE) PostMessageW(to, volMsg, (int)(d->fMasterVolume * 100 + .5f), d->bMuted); return S_OK; }
};
static Ear ear;
static void volume_end() { if (vol) { vol->UnregisterControlChangeNotify(&ear); vol->Release(); vol = nullptr; } *volOf = 0; }
void volume_again() {
  IMMDeviceEnumerator *e = nullptr; IMMDevice *d = nullptr; LPWSTR id = nullptr;
  if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), 0, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **)&e)) && SUCCEEDED(e->GetDefaultAudioEndpoint(eRender, eConsole, &d)) && SUCCEEDED(d->GetId(&id))) {
    if (!vol || wcsncmp(id, volOf, 199)) { volume_end(); if (SUCCEEDED(d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, 0, (void **)&vol)) && vol) { vol->RegisterControlChangeNotify(&ear); lstrcpynW(volOf, id, 200); } else vol = nullptr; }
  } else volume_end();
  CoTaskMemFree(id); if (d) d->Release(); if (e) e->Release();
}
int volume(bool &mute) { float f = 0; BOOL m = FALSE; mute = false; if (!vol || FAILED(vol->GetMasterVolumeLevelScalar(&f))) return -1; vol->GetMute(&m); mute = m != 0; return (int)(f * 100 + .5f); }
void volume_set(int v) { if (vol) { vol->SetMasterVolumeLevelScalar(max(0, min(100, v)) / 100.f, &MINE); vol->SetMute(FALSE, &MINE); } }
void volume_mute() { bool m; if (volume(m) >= 0) vol->SetMute(!m, &MINE); }

void media_start(HWND w, UINT song, UINT v, int side) {
  static bool once; if (!once) { InitializeCriticalSection(&gate); once = true; }
  to = w; songMsg = song; volMsg = v; coverSide = side; quit = false; asked = 0; fresh = another = false; free(news.cover); news = Song();
  wake = CreateEventW(0, 0, 0, 0); worker = CreateThread(0, 0, work, 0, 0, 0); volume_again();
}
void media_stop() {
  volume_end(); if (!worker) return;
  quit = true; SetEvent(wake); if (WaitForSingleObject(worker, 3000) == WAIT_OBJECT_0) CloseHandle(wake); // a player that hangs keeps its thread until the app ends
  CloseHandle(worker); worker = 0;
}

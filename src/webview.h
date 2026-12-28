// The parts of Microsoft Edge WebView2 this app uses. It is the web engine that comes with Windows 11, so nothing has to
// be downloaded or shipped. Microsoft fixes the order of the functions; the ones not used here only hold their place.
#pragma once
#include <windows.h>
#include <unknwn.h>
#define CALL_ virtual HRESULT __stdcall
#define _1(n) CALL_ n() = 0;
#define _2(n) _1(n##a) _1(n##b)
#define _4(n) _2(n##a) _2(n##b)
#define _8(n) _4(n##a) _4(n##b)
#define _16(n) _8(n##a) _8(n##b)
template <class A, class B> struct Heard : IUnknown { CALL_ Invoke(A a, B b) = 0; }; // what the engine calls back
struct WvSettings : IUnknown { _4(u) _2(v) CALL_ status_line(BOOL *) = 0; CALL_ set_status_line(BOOL on) = 0; CALL_ tools(BOOL *) = 0; CALL_ set_tools(BOOL on) = 0; };
struct WvStart : IUnknown { CALL_ uri(LPWSTR *s) = 0; CALL_ by_user(BOOL *on) = 0; _1(a) _1(b) _1(c) CALL_ cancel(BOOL on) = 0; };
struct WvPopup : IUnknown { CALL_ uri(LPWSTR *s) = 0; _1(a) _1(b) CALL_ handled(BOOL on) = 0; };
struct WvText : IUnknown { CALL_ source(LPWSTR *s) = 0; _1(a) CALL_ text(LPWSTR *s) = 0; };
struct WvFailed : IUnknown { CALL_ kind(int *k) = 0; };   // 0 the engine has ended, 1 the page has ended
struct WvView : IUnknown {
  CALL_ settings(WvSettings **s) = 0; _1(a) CALL_ go(LPCWSTR uri) = 0; _1(b)
  CALL_ on_start(Heard<WvView *, WvStart *> *h, INT64 *t) = 0; _1(c) _16(d) CALL_ on_failed(Heard<WvView *, WvFailed *> *h, INT64 *t) = 0; _1(e)
  CALL_ first_script(LPCWSTR js, Heard<HRESULT, LPCWSTR> *h) = 0; _1(f) CALL_ run(LPCWSTR js, Heard<HRESULT, LPCWSTR> *h) = 0; _1(g) CALL_ reload() = 0; _1(h_)
  CALL_ say(LPCWSTR text) = 0; CALL_ on_text(Heard<WvView *, WvText *> *h, INT64 *t) = 0; _1(i) _8(j) CALL_ on_popup(Heard<WvView *, WvPopup *> *h, INT64 *t) = 0; _1(k) _8(l) _4(m) _2(n) _1(o)
};
struct WvView3 : WvView { _4(p) _2(q) _1(r) CALL_ sleep(Heard<HRESULT, BOOL> *h) = 0; CALL_ wake() = 0; _1(s) CALL_ folder(LPCWSTR host, LPCWSTR path, int access) = 0; };
struct WvColor { BYTE a, r, g, b; };
struct WvFrame : IUnknown {
  _1(a) CALL_ visible(BOOL on) = 0; _1(b) CALL_ bounds(RECT r) = 0; _4(c) _1(d) CALL_ focus(int why) = 0; _8(e) _2(f) CALL_ moved() = 0; CALL_ close() = 0; CALL_ view(WvView **v) = 0;
};
struct WvFrame2 : WvFrame { _1(g) CALL_ back(WvColor c) = 0; };
struct WvEngine : IUnknown { CALL_ frame(HWND w, Heard<HRESULT, WvFrame *> *h) = 0; };
#undef CALL_
#undef _1
#undef _2
#undef _4
#undef _8
#undef _16
#define WV_ID(n, a, b, c, d, e, f, g, h, i, j, k) static const GUID n = {a, b, c, {d, e, f, g, h, i, j, k}}
WV_ID(ID_ENGINE, 0x4e8a3389, 0xc9d8, 0x4bd2, 0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x4d); WV_ID(ID_FRAME, 0x6c4819f3, 0xc9b7, 0x4260, 0x81, 0x27, 0xc9, 0xf5, 0xbd, 0xe7, 0xf6, 0x8c);
WV_ID(ID_TEXT, 0x57213f19, 0x00e6, 0x49fa, 0x8e, 0x07, 0x89, 0x8e, 0xa0, 0x1e, 0xcb, 0xd2); WV_ID(ID_START, 0x9adbe429, 0xf36d, 0x432b, 0x9d, 0xdc, 0xf8, 0x88, 0x1f, 0xbd, 0x76, 0xe3);
WV_ID(ID_POPUP, 0xd4c185fe, 0xc81c, 0x4989, 0x97, 0xaf, 0x2d, 0x3f, 0xa7, 0xab, 0x56, 0x51); WV_ID(ID_FAILED, 0x79e0aea4, 0x990b, 0x42d9, 0xaa, 0x1d, 0x0f, 0xcc, 0x2e, 0x5b, 0xc7, 0xf1);
WV_ID(ID_SCRIPT, 0xb99369f3, 0x9b11, 0x47b5, 0xbc, 0x6f, 0x8e, 0x78, 0x95, 0xfc, 0xea, 0x17); WV_ID(ID_SLEEP, 0x00f206a7, 0x9d17, 0x4605, 0x91, 0xf6, 0x4e, 0x8e, 0x4d, 0xe1, 0x92, 0xe3); WV_ID(ID_VIEW3, 0xa0d6df20, 0x3b92, 0x416d, 0xaa, 0x0c, 0x43, 0x7a, 0x9c, 0x72, 0x78, 0x57); WV_ID(ID_FRAME2, 0xc979903e, 0xd4ca, 0x4228, 0x92, 0xeb, 0x47, 0xee, 0x3f, 0xa9, 0x6e, 0xab);
#undef WV_ID
template <class A, class B> struct Tell final : Heard<A, B> {   // turns a plain function into what the engine wants to call. It keeps one count for itself, so it stays until the program ends
  ULONG n = 1; const GUID *id; void (*f)(A, B); Tell(const GUID &i, void (*g)(A, B)) : id(&i), f(g) {}
  HRESULT __stdcall QueryInterface(REFIID r, void **o) override { if (r != *id && r != __uuidof(IUnknown)) { *o = nullptr; return E_NOINTERFACE; } *o = this; AddRef(); return S_OK; }
  ULONG __stdcall AddRef() override { return ++n; }
  ULONG __stdcall Release() override { ULONG k = --n; if (!k) delete this; return k; }
  HRESULT __stdcall Invoke(A a, B b) override { f(a, b); return S_OK; }
};

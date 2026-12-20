/*
 * MiniRay — A minimalist, single-header, public-domain 2D game library for Windows
 * inspired by the raylib API — built for zero-dependency setups and instant compilation with TCC.
 *
 * This is free and unencumbered software released into the public domain.
 * For more information, please refer to <https://unlicense.org>
 */

#ifndef MINIRAY_H
#define MINIRAY_H

#define WIN32_LEAN_AND_MEAN
#define Rectangle _Win32Rectangle
#define CloseWindow _Win32CloseWindow
#define ShowCursor _Win32ShowCursor
#define PlaySound _Win32PlaySound
#include <windows.h>
#undef Rectangle
#undef CloseWindow
#undef ShowCursor
#undef PlaySound
#undef DrawText

#include <GL/gl.h>
#include <stdbool.h>

#ifdef RAY_USE_AUDIO
    #define MA_NO_SIMD
    #include "miniaudio.h"
#endif

// Core types (100% raylib compatible)
typedef struct { unsigned char r, g, b, a; } Color;
typedef struct { float x, y; } Vector2;
typedef struct { float x, y, width, height; } Rectangle;
typedef struct { GLuint id; int width, height; } Texture2D;
typedef struct { Vector2 offset, target; float rotation, zoom; } Camera2D;

#define WHITE     (Color){ 255, 255, 255, 255 }
#define BLACK     (Color){ 0, 0, 0, 255 }
#define DARKGRAY  (Color){ 40, 40, 45, 255 }
#define GRAY      (Color){ 130, 130, 130, 255 }
#define ORANGE    (Color){ 255, 161, 0, 255 }
#define RED       (Color){ 230, 41, 55, 255 }
#define GREEN     (Color){ 0, 228, 48, 255 }
#define BLUE      (Color){ 0, 121, 241, 255 }
#define YELLOW    (Color){ 253, 249, 0, 255 }
#define RAYWHITE  (Color){ 245, 245, 245, 255 }

enum {
    KEY_SPACE = 32, KEY_ESCAPE = 27, KEY_ENTER = 13,
    KEY_RIGHT = 39, KEY_LEFT = 37, KEY_DOWN = 40, KEY_UP = 38,
    KEY_A = 'A', KEY_D = 'D', KEY_S = 'S', KEY_W = 'W',
    MOUSE_LEFT_BUTTON = 0, MOUSE_RIGHT_BUTTON = 1
};

// Window, Time, Screen & Cursor
void InitWindow(int width, int height, const char* title);
bool WindowShouldClose(void);
void CloseWindow(void);
void SetTargetFPS(int fps);
int GetFPS(void);
float GetFrameTime(void);
int GetScreenWidth(void);
int GetScreenHeight(void);
bool IsWindowFullscreen(void);
void ToggleFullscreen(void);
void ShowCursor(void);
void HideCursor(void);

// Input
bool IsKeyDown(int key);
bool IsKeyPressed(int key);
bool IsMouseButtonDown(int button);
bool IsMouseButtonPressed(int button);
Vector2 GetMousePosition(void);
float GetMouseWheelMove(void);

// Drawing, Letterboxing & 2D Camera
void BeginDrawing(void);
void EndDrawing(void);
void ClearBackground(Color c);
void BeginMode2D(Camera2D cam);
void EndMode2D(void);
Vector2 GetScreenToWorld2D(Vector2 position, Camera2D cam);
Vector2 GetWorldToScreen2D(Vector2 position, Camera2D cam);

// Primitives, Colors, Math & Collisions
Color Fade(Color c, float alpha);
int GetRandomValue(int min, int max);
void DrawRectangle(int x, int y, int w, int h, Color c);
void DrawRectangleRec(Rectangle rec, Color c);
void DrawRectanglePro(Rectangle rec, Vector2 origin, float rot, Color c);
void DrawRectangleLines(int x, int y, int w, int h, Color c);
void DrawCircle(int cx, int cy, float radius, Color c);
void DrawLine(int x1, int y1, int x2, int y2, Color c);
bool CheckCollisionRecs(Rectangle a, Rectangle b);
bool CheckCollisionCircles(Vector2 c1, float r1, Vector2 c2, float r2);
bool CheckCollisionCircleRec(Vector2 center, float radius, Rectangle rec);
bool CheckCollisionPointRec(Vector2 p, Rectangle r);

// Optional Sprites Module
#ifdef RAY_USE_IMAGE
Texture2D LoadTexture(const char* path);
void UnloadTexture(Texture2D tex);
void DrawTexture(Texture2D tex, int x, int y, Color tint);
void DrawTexturePro(Texture2D tex, Rectangle src, Rectangle dst, Vector2 origin, float rot, Color tint);
#endif

// Optional Text Module
#ifdef RAY_USE_TEXT
void DrawText(const char* text, int x, int y, int fontSize, Color c);
#endif

// Optional Audio Module
#ifdef RAY_USE_AUDIO
typedef char* Sound;
typedef ma_sound Music;
Sound LoadSound(const char* path);
void UnloadSound(Sound s);
void PlaySound(Sound s);
void SetSoundVolume(float volume);
Music LoadMusicStream(const char* path);
void UnloadMusicStream(Music* m);
void PlayMusicStream(Music* m);
void StopMusicStream(Music* m);
void PauseMusicStream(Music* m);
void ResumeMusicStream(Music* m);
void SetMusicVolume(Music* m, float volume);
#endif

// Optional Gamepad Module
#ifdef RAY_USE_GAMEPAD
bool IsGamepadAvailable(int idx);
bool IsGamepadButtonDown(int idx, int btn);
float GetGamepadAxisMovement(int idx, int axis);
#endif

// ============================================================================
// IMPLEMENTATION (Define MINIRAY_IMPLEMENTATION in ONE .c file before include)
// ============================================================================
#ifdef MINIRAY_IMPLEMENTATION
#ifndef MINIRAY_IMPLEMENTED
#define MINIRAY_IMPLEMENTED

#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef RAY_USE_IMAGE
    #define STB_IMAGE_IMPLEMENTATION
    #include "stb_image.h"
#endif
#ifdef RAY_USE_TEXT
    #include "stb_easy_font.h"
#endif
#ifdef RAY_USE_AUDIO
    #define MINIAUDIO_IMPLEMENTATION
    #include "miniaudio.h"
    static ma_engine _rl_snd;
#endif
#ifdef RAY_USE_GAMEPAD
    #define MINIGAMEPAD_IMPLEMENTATION
    #include "minigamepad.h"
    static mg_gamepads _rl_pads;
#endif

static HWND _rl_hwnd;
static HDC _rl_hdc;
static int (WINAPI *_rl_ShowCursor)(BOOL);
static int _rl_w = 800, _rl_h = 600, _rl_close = 0, _rl_mx, _rl_my, _rl_mb, _rl_pmb, _rl_wheel = 0, _rl_fs = 0;
static int _rl_vpx, _rl_vpy, _rl_vpw = 800, _rl_vph = 600;
static float _rl_vw = 800.0f, _rl_vh = 600.0f, _rl_dt = 0.016f, _rl_target_dt = 0.0f;
static LARGE_INTEGER _rl_freq, _rl_last;
static WINDOWPLACEMENT _rl_wp = { sizeof(_rl_wp) };
static unsigned char _rl_keys[256], _rl_prev[256];
static const float _rl_quad[] = { 0,0, 1,0, 1,1, 0,1 };

static LRESULT CALLBACK _rl_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_CLOSE || m == WM_DESTROY) { _rl_close = 1; return 0; }
    if (m == WM_SIZE) { _rl_w = LOWORD(l); _rl_h = HIWORD(l); return 0; }
    if ((m == WM_KEYDOWN || m == WM_KEYUP) && !(w & ~0xFF)) { _rl_keys[w] = (m == WM_KEYDOWN); return 0; }
    if (m == WM_MOUSEMOVE) { _rl_mx = (short)LOWORD(l); _rl_my = (short)HIWORD(l); return 0; }
    if (m == WM_MOUSEWHEEL) { _rl_wheel = GET_WHEEL_DELTA_WPARAM(w) / 120; return 0; }
    if (m == WM_LBUTTONDOWN || m == WM_LBUTTONUP) _rl_mb = (m == WM_LBUTTONDOWN) ? (_rl_mb | 1) : (_rl_mb & ~1);
    if (m == WM_RBUTTONDOWN || m == WM_RBUTTONUP) _rl_mb = (m == WM_RBUTTONDOWN) ? (_rl_mb | 2) : (_rl_mb & ~2);
    return DefWindowProcA(h, m, w, l);
}

void InitWindow(int width, int height, const char* title) {
    _rl_w = _rl_vpw = width; _rl_h = _rl_vph = height; _rl_vw = (float)width; _rl_vh = (float)height;
    _rl_ShowCursor = (int (WINAPI *)(BOOL))GetProcAddress(GetModuleHandleA("user32.dll"), "ShowCursor");
    WNDCLASSA wc = {0, _rl_proc, 0, 0, GetModuleHandleA(0), 0, LoadCursorA(0, IDC_ARROW), 0, 0, "MiniRay"};
    RegisterClassA(&wc);
    RECT r = {0, 0, width, height}; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    _rl_hwnd = CreateWindowA("MiniRay", title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, wc.hInstance, 0);
    _rl_hdc = GetDC(_rl_hwnd);
    PIXELFORMATDESCRIPTOR pfd = {sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
    SetPixelFormat(_rl_hdc, ChoosePixelFormat(_rl_hdc, &pfd), &pfd);
    wglMakeCurrent(_rl_hdc, wglCreateContext(_rl_hdc));
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnableClientState(GL_VERTEX_ARRAY); glVertexPointer(2, GL_FLOAT, 0, _rl_quad);
    QueryPerformanceFrequency(&_rl_freq); QueryPerformanceCounter(&_rl_last);
    srand((unsigned int)_rl_last.LowPart);
#ifdef RAY_USE_AUDIO
    ma_engine_init(0, &_rl_snd);
#endif
#ifdef RAY_USE_GAMEPAD
    mg_gamepads_init(&_rl_pads);
#endif
}

bool WindowShouldClose(void) {
    memcpy(_rl_prev, _rl_keys, 256);
    _rl_pmb = _rl_mb; _rl_wheel = 0;
    MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
#ifdef RAY_USE_GAMEPAD
    while (mg_gamepads_update(&_rl_pads, 0));
#endif
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    _rl_dt = (float)(now.QuadPart - _rl_last.QuadPart) / (float)_rl_freq.QuadPart;
    if (_rl_dt > 0.1f) _rl_dt = 0.1f;
    _rl_last = now;
    return _rl_close != 0;
}

void CloseWindow(void)           { DestroyWindow(_rl_hwnd); }
void SetTargetFPS(int fps)       { _rl_target_dt = (fps > 0) ? (1.0f / (float)fps) : 0.0f; }
int GetFPS(void)                 { return (_rl_dt > 0.0001f) ? (int)(1.0f / _rl_dt + 0.5f) : 0; }
float GetFrameTime(void)         { return _rl_dt; }
int GetScreenWidth(void)         { return (int)_rl_vw; }
int GetScreenHeight(void)        { return (int)_rl_vh; }
bool IsWindowFullscreen(void)    { return _rl_fs != 0; }
void ShowCursor(void)            { if (_rl_ShowCursor) while (_rl_ShowCursor(1) != 0); }
void HideCursor(void)            { if (_rl_ShowCursor) while (_rl_ShowCursor(0) != -1); }

void ToggleFullscreen(void) {
    DWORD style = GetWindowLongA(_rl_hwnd, GWL_STYLE);
    if (!_rl_fs) {
        MONITORINFO mi = { sizeof(mi) };
        if (GetWindowPlacement(_rl_hwnd, &_rl_wp) && GetMonitorInfoA(MonitorFromWindow(_rl_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongA(_rl_hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(_rl_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            _rl_fs = 1;
        }
    } else {
        SetWindowLongA(_rl_hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(_rl_hwnd, &_rl_wp);
        SetWindowPos(_rl_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        _rl_fs = 0;
    }
}

bool IsKeyDown(int key)          { return !(key & ~0xFF) && _rl_keys[key]; }
bool IsKeyPressed(int key)       { return !(key & ~0xFF) && _rl_keys[key] && !_rl_prev[key]; }
bool IsMouseButtonDown(int b)    { return (_rl_mb & (1 << b)) != 0; }
bool IsMouseButtonPressed(int b) { return ((_rl_mb & (1 << b)) != 0) && ((_rl_pmb & (1 << b)) == 0); }
float GetMouseWheelMove(void)    { return (float)_rl_wheel; }
Vector2 GetMousePosition(void)   {
    return (Vector2){ _rl_vpw ? ((float)(_rl_mx - _rl_vpx) / _rl_vpw) * _rl_vw : 0,
                      _rl_vph ? ((float)(_rl_my - _rl_vpy) / _rl_vph) * _rl_vh : 0 };
}

void BeginDrawing(void) {
    glViewport(0, 0, _rl_w, _rl_h); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    if (_rl_w <= 0 || _rl_h <= 0) return;
    float s = ((float)_rl_w / _rl_vw > (float)_rl_h / _rl_vh) ? ((float)_rl_h / _rl_vh) : ((float)_rl_w / _rl_vw);
    _rl_vpw = (int)(_rl_vw * s); _rl_vph = (int)(_rl_vh * s);
    _rl_vpx = (_rl_w - _rl_vpw) / 2; _rl_vpy = (_rl_h - _rl_vph) / 2;
    glViewport(_rl_vpx, _rl_vpy, _rl_vpw, _rl_vph);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, _rl_vw, _rl_vh, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
}

void EndDrawing(void) {
    SwapBuffers(_rl_hdc);
    if (_rl_target_dt > 0.0f) {
        LARGE_INTEGER now; QueryPerformanceCounter(&now);
        float elapsed = (float)(now.QuadPart - _rl_last.QuadPart) / (float)_rl_freq.QuadPart;
        float wait = _rl_target_dt - elapsed;
        if (wait > 0.002f) Sleep((DWORD)((wait - 0.001f) * 1000.0f));
        while (elapsed < _rl_target_dt) {
            QueryPerformanceCounter(&now);
            elapsed = (float)(now.QuadPart - _rl_last.QuadPart) / (float)_rl_freq.QuadPart;
        }
    }
}

void ClearBackground(Color c) { DrawRectanglePro((Rectangle){0, 0, _rl_vw, _rl_vh}, (Vector2){0, 0}, 0.0f, c); }

void BeginMode2D(Camera2D cam) {
    glPushMatrix(); glTranslatef(cam.offset.x, cam.offset.y, 0); glRotatef(cam.rotation, 0, 0, 1);
    glScalef(cam.zoom, cam.zoom, 1); glTranslatef(-cam.target.x, -cam.target.y, 0);
}
void EndMode2D(void) { glPopMatrix(); }

Vector2 GetScreenToWorld2D(Vector2 p, Camera2D cam) {
    float z = (cam.zoom > 0.0001f) ? cam.zoom : 1.0f;
    float dx = (p.x - cam.offset.x) / z, dy = (p.y - cam.offset.y) / z;
    float a = -cam.rotation * 0.0174532925f, cs = (float)cos(a), sn = (float)sin(a);
    return (Vector2){ cam.target.x + dx * cs - dy * sn, cam.target.y + dx * sn + dy * cs };
}

Vector2 GetWorldToScreen2D(Vector2 p, Camera2D cam) {
    float z = (cam.zoom > 0.0001f) ? cam.zoom : 1.0f;
    float dx = p.x - cam.target.x, dy = p.y - cam.target.y;
    float a = cam.rotation * 0.0174532925f, cs = (float)cos(a), sn = (float)sin(a);
    return (Vector2){ cam.offset.x + (dx * cs - dy * sn) * z, cam.offset.y + (dx * sn + dy * cs) * z };
}

Color Fade(Color c, float alpha) {
    if (alpha > 1.0f) alpha = 1.0f; else if (!(alpha > 0.0f)) alpha = 0.0f;
    return (Color){ c.r, c.g, c.b, (unsigned char)(255.0f * alpha) };
}

int GetRandomValue(int min, int max) {
    if (min > max) { int t = min; min = max; max = t; }
    return min + (rand() % (max - min + 1));
}

void DrawRectanglePro(Rectangle rec, Vector2 origin, float rot, Color c) {
    glColor4ub(c.r, c.g, c.b, c.a);
    glPushMatrix();
        glTranslatef(rec.x, rec.y, 0); glRotatef(rot, 0, 0, 1);
        glTranslatef(-origin.x, -origin.y, 0); glScalef(rec.width, rec.height, 1);
        glDrawArrays(GL_QUADS, 0, 4);
    glPopMatrix();
}

void DrawRectangle(int x, int y, int w, int h, Color c) { DrawRectanglePro((Rectangle){(float)x, (float)y, (float)w, (float)h}, (Vector2){0, 0}, 0.0f, c); }

void DrawRectangleRec(Rectangle rec, Color c) { DrawRectanglePro(rec, (Vector2){0, 0}, 0.0f, c); }

void DrawRectangleLines(int x, int y, int w, int h, Color c) {
    float x0 = x + 0.5f, y0 = y + 0.5f, x1 = x + w - 0.5f, y1 = y + h - 0.5f;
    float pts[] = { x0, y0, x1, y0, x1, y1, x0, y1 };
    glColor4ub(c.r, c.g, c.b, c.a);
    glVertexPointer(2, GL_FLOAT, 0, pts); glDrawArrays(GL_LINE_LOOP, 0, 4);
    glVertexPointer(2, GL_FLOAT, 0, _rl_quad);
}

void DrawCircle(int cx, int cy, float radius, Color c) {
    float pts[64];
    for (int i = 0; i != 32; i++) {
        float a = i * 0.19634954f;
        pts[i*2] = cx + (float)cos(a) * radius; pts[i*2+1] = cy + (float)sin(a) * radius;
    }
    glColor4ub(c.r, c.g, c.b, c.a);
    glVertexPointer(2, GL_FLOAT, 0, pts); glDrawArrays(GL_TRIANGLE_FAN, 0, 32);
    glVertexPointer(2, GL_FLOAT, 0, _rl_quad);
}

void DrawLine(int x1, int y1, int x2, int y2, Color c) {
    float pts[] = { (float)x1, (float)y1, (float)x2, (float)y2 };
    glColor4ub(c.r, c.g, c.b, c.a);
    glVertexPointer(2, GL_FLOAT, 0, pts); glDrawArrays(GL_LINES, 0, 2);
    glVertexPointer(2, GL_FLOAT, 0, _rl_quad);
}

bool CheckCollisionRecs(Rectangle a, Rectangle b) {
    return (a.x <= b.x + b.width && a.x + a.width >= b.x && a.y <= b.y + b.height && a.y + a.height >= b.y);
}

bool CheckCollisionCircles(Vector2 c1, float r1, Vector2 c2, float r2) {
    float dx = c2.x - c1.x, dy = c2.y - c1.y;
    return (dx*dx + dy*dy) <= (r1 + r2)*(r1 + r2);
}

bool CheckCollisionCircleRec(Vector2 center, float radius, Rectangle rec) {
    float cx = (center.x > rec.x + rec.width) ? (rec.x + rec.width) : ((center.x > rec.x) ? center.x : rec.x);
    float cy = (center.y > rec.y + rec.height) ? (rec.y + rec.height) : ((center.y > rec.y) ? center.y : rec.y);
    float dx = center.x - cx, dy = center.y - cy;
    return (dx*dx + dy*dy) <= (radius * radius);
}

bool CheckCollisionPointRec(Vector2 p, Rectangle r) {
    return (p.x >= r.x && p.x <= r.x + r.width && p.y >= r.y && p.y <= r.y + r.height);
}

#ifdef RAY_USE_IMAGE
Texture2D LoadTexture(const char* path) {
    Texture2D t = {0}; int ch;
    unsigned char* d = stbi_load(path, &t.width, &t.height, &ch, 4);
    if (!d) return t;
    glGenTextures(1, &t.id); glBindTexture(GL_TEXTURE_2D, t.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t.width, t.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, d);
    stbi_image_free(d); return t;
}

void UnloadTexture(Texture2D tex) { if (tex.id) glDeleteTextures(1, &tex.id); }

void DrawTexture(Texture2D tex, int x, int y, Color tint) {
    if (!tex.id) return;
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tex.id);
    glColor4ub(tint.r, tint.g, tint.b, tint.a);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY); glTexCoordPointer(2, GL_FLOAT, 0, _rl_quad);
    glPushMatrix(); glTranslatef((float)x, (float)y, 0); glScalef((float)tex.width, (float)tex.height, 1);
    glDrawArrays(GL_QUADS, 0, 4); glPopMatrix();
    glDisableClientState(GL_TEXTURE_COORD_ARRAY); glDisable(GL_TEXTURE_2D);
}

void DrawTexturePro(Texture2D tex, Rectangle src, Rectangle dst, Vector2 origin, float rot, Color tint) {
    if (!tex.id) return;
    float u0 = src.x / tex.width, v0 = src.y / tex.height;
    float u1 = (src.x + src.width) / tex.width, v1 = (src.y + src.height) / tex.height;
    float uv[] = { u0,v0, u1,v0, u1,v1, u0,v1 };
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tex.id);
    glColor4ub(tint.r, tint.g, tint.b, tint.a);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY); glTexCoordPointer(2, GL_FLOAT, 0, uv);
    glPushMatrix();
        glTranslatef(dst.x, dst.y, 0); glRotatef(rot, 0, 0, 1);
        glTranslatef(-origin.x, -origin.y, 0); glScalef(dst.width, dst.height, 1);
        glDrawArrays(GL_QUADS, 0, 4);
    glPopMatrix();
    glDisableClientState(GL_TEXTURE_COORD_ARRAY); glDisable(GL_TEXTURE_2D);
}
#endif

#ifdef RAY_USE_TEXT
void DrawText(const char* text, int x, int y, int fontSize, Color c) {
    static char buf[65536];
    int n = stb_easy_font_print(0, 0, (char*)text, 0, buf, sizeof(buf));
    float scale = (fontSize > 0) ? (fontSize / 10.0f) : 1.0f;
    glColor4ub(c.r, c.g, c.b, c.a);
    glVertexPointer(2, GL_FLOAT, 16, buf);
    glPushMatrix(); glTranslatef((float)x, (float)y, 0); glScalef(scale, scale, 1);
    glDrawArrays(GL_QUADS, 0, n * 4); glPopMatrix();
    glVertexPointer(2, GL_FLOAT, 0, _rl_quad);
}
#endif

#ifdef RAY_USE_AUDIO
Sound LoadSound(const char* path) {
    if (!path) return 0;
    size_t len = strlen(path) + 1;
    char* copy = (char*)malloc(len);
    if (copy) memcpy(copy, path, len);
    return copy;
}
void UnloadSound(Sound s) { free(s); }
void PlaySound(Sound s) { if (s) ma_engine_play_sound(&_rl_snd, s, 0); }
void SetSoundVolume(float volume) { ma_engine_set_volume(&_rl_snd, volume); }
Music LoadMusicStream(const char* path) {
    Music m = {0};
    ma_sound_init_from_file(&_rl_snd, path, MA_SOUND_FLAG_STREAM, 0, 0, &m);
    ma_sound_set_looping(&m, MA_TRUE);
    return m;
}
void UnloadMusicStream(Music* m) { if (m) ma_sound_uninit(m); }
void PlayMusicStream(Music* m) { if (m) ma_sound_start(m); }
void StopMusicStream(Music* m) { if (m) ma_sound_stop(m); }
void PauseMusicStream(Music* m) { if (m) ma_sound_stop(m); }
void ResumeMusicStream(Music* m) { if (m) ma_sound_start(m); }
void SetMusicVolume(Music* m, float volume) { if (m) ma_sound_set_volume(m, volume); }
#endif

#ifdef RAY_USE_GAMEPAD
static mg_gamepad* _rl_pad(int idx) {
    mg_gamepad* c = _rl_pads.list.head;
    for (int i = 0; c && i != idx; i++) c = c->next;
    return c;
}
bool IsGamepadAvailable(int idx) { return _rl_pad(idx) != 0; }
bool IsGamepadButtonDown(int idx, int btn) {
    mg_gamepad* p = _rl_pad(idx); return p && p->buttons[btn].current;
}
float GetGamepadAxisMovement(int idx, int axis) {
    mg_gamepad* p = _rl_pad(idx); return p ? p->axes[axis].value : 0.0f;
}
#endif

#endif // MINIRAY_IMPLEMENTED
#endif // MINIRAY_IMPLEMENTATION
#endif // MINIRAY_H

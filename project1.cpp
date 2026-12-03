#include <graphics.h>
#include <tchar.h>
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "Winmm.lib")

#include <vector>
#include <cmath>
#include <ctime>
#include <string>
#include "EasyXPng.h"

// ---------------- Config ----------------
static const int   WIN_W = 960;
static const int   WIN_H = 640;
static const TCHAR* MUSIC_PATH = _T("music\\fffff.mp3");   // <-- your file name

// -------------- Helpers --------------
static float frand(float a, float b) { return a + (b - a) * (float)rand() / (float)RAND_MAX; }

static void showMCIError(MCIERROR e, LPCTSTR ctx) {
    if (e == 0) return;
    TCHAR buf[256] = { 0 };
    mciGetErrorString(e, buf, 256);
    TCHAR msg[512];
    _stprintf_s(msg, _T("MCI error in %s:\n%s"), ctx, buf);
    MessageBox(GetHWnd(), msg, _T("Audio Error"), MB_ICONERROR | MB_OK);
}

static bool fileExists(LPCTSTR path) {
    DWORD attr = GetFileAttributes(path);
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}

static bool music_open_and_play_loop() {
    // Close if already open
    mciSendString(_T("stop bgm"), nullptr, 0, nullptr);
    mciSendString(_T("close bgm"), nullptr, 0, nullptr);

    if (!fileExists(MUSIC_PATH)) {
        TCHAR msg[512];
        _stprintf_s(msg, _T("Music file not found:\n%s\n\nPut a standard MP3 (44.1 kHz) here with this name."), MUSIC_PATH);
        MessageBox(GetHWnd(), msg, _T("Audio Not Found"), MB_ICONWARNING | MB_OK);
        return false;
    }

    // Quote the path (spaces/special chars)
    TCHAR openCmd[600];
    _stprintf_s(openCmd, _T("open \"%s\" type mpegvideo alias bgm"), MUSIC_PATH);
    MCIERROR e1 = mciSendString(openCmd, nullptr, 0, nullptr);
    if (e1) { showMCIError(e1, _T("open music")); return false; }

    MCIERROR e2 = mciSendString(_T("play bgm repeat"), nullptr, 0, nullptr);
    if (e2) { showMCIError(e2, _T("play music")); return false; }

    return true;
}

static void music_stop_and_close() {
    mciSendString(_T("stop bgm"), nullptr, 0, nullptr);
    mciSendString(_T("close bgm"), nullptr, 0, nullptr);
}

// -------------- Game types --------------
struct Bullet {
    float x, y, vx, vy, r;
    IMAGE img;
    void update(int W, int H) {
        x += vx; y += vy;
        if (x < r) { x = r;      vx = -vx; }
        if (x > W - r) { x = W - r;  vx = -vx; }
        if (y < r) { y = r;      vy = -vy; }
        if (y > H - r) { y = H - r;  vy = -vy; }
    }
};
struct Star { float x, y, s, spd; };

static void drawStars(std::vector<Star>& stars, int W, int H) {
    setfillcolor(WHITE);
    for (auto& s : stars) {
        s.y += s.spd;
        if (s.y > H) { s.y = 0; s.x = frand(0, (float)W); }
        solidcircle((int)s.x, (int)s.y, (int)s.s);
    }
}

static void showTitleScreen(IMAGE& bg, IMAGE& logo, int W, int H) {
    cleardevice();
    putimagePng(0, 0, &bg);
    putimagePng(W - 200, 30, &logo);
    settextstyle(90, 0, _T("Consolas"));
    settextcolor(RGB(0, 255, 180));
    outtextxy(W / 2 - 320, H / 3, _T("SPACE  SURVIVOR"));
    settextstyle(28, 0, _T("Consolas"));
    settextcolor(WHITE);
    outtextxy(W / 2 - 200, H / 2 + 100, _T("CLICK or PRESS SPACE to START"));
    FlushBatchDraw();
}

// -------------- Fullscreen toggle --------------
struct WindowState {
    bool fullscreen = false;
    RECT windowedRect{};
    LONG style = 0;
};

static void toggleFullscreen(WindowState& st) {
    HWND hwnd = GetHWnd();
    if (!st.fullscreen) {
        st.style = GetWindowLong(hwnd, GWL_STYLE);
        GetWindowRect(hwnd, &st.windowedRect);
        SetWindowLong(hwnd, GWL_STYLE, st.style & ~(WS_CAPTION | WS_THICKFRAME));
        int sw = GetSystemMetrics(SM_CXSCREEN);
        int sh = GetSystemMetrics(SM_CYSCREEN);
        SetWindowPos(hwnd, HWND_TOP, 0, 0, sw, sh, SWP_SHOWWINDOW);
        st.fullscreen = true;
    }
    else {
        SetWindowLong(hwnd, GWL_STYLE, st.style);
        SetWindowPos(hwnd, HWND_TOP,
            st.windowedRect.left,
            st.windowedRect.top,
            st.windowedRect.right - st.windowedRect.left,
            st.windowedRect.bottom - st.windowedRect.top,
            SWP_SHOWWINDOW);
        st.fullscreen = false;
    }
}

// ---------------- Main ----------------
int main() {
    // Windowed by default; press F11 to toggle fullscreen
    initgraph(WIN_W, WIN_H, SHOWCONSOLE);
    setbkmode(TRANSPARENT);
    srand((unsigned)time(nullptr));

    // Load images
    IMAGE bg, rocket, bulletImg, blast, heart, logo;
    loadimage(&bg, _T("images\\bg.png"));
    loadimage(&rocket, _T("images\\rocket.png"));
    loadimage(&bulletImg, _T("images\\bullet.png"));
    loadimage(&blast, _T("images\\blast.png"));
    loadimage(&heart, _T("images\\heart.png"));
    loadimage(&logo, _T("images\\logo.png"));

    // Music
    music_open_and_play_loop();

    // Starfield
    std::vector<Star> stars(140);
    for (auto& s : stars) { s.x = frand(0, (float)WIN_W); s.y = frand(0, (float)WIN_H); s.s = frand(1, 3); s.spd = frand(0.6f, 1.8f); }

    WindowState ws;

    // -------- Title --------
    BeginBatchDraw();
    while (true) {
        if (GetAsyncKeyState(VK_F11) & 0x8000) { toggleFullscreen(ws); Sleep(180); }
        showTitleScreen(bg, logo, getwidth(), getheight());
        if ((GetAsyncKeyState(VK_SPACE) & 0x8000) || (GetAsyncKeyState(VK_LBUTTON) & 0x8000)) break;
        Sleep(10);
    }
    EndBatchDraw();

    // -------- Game --------
    float rx = getwidth() * 0.5f, ry = getheight() * 0.8f;
    const float rRocket = 35.0f;
    std::vector<Bullet> bullets;
    DWORD lastSpawn = GetTickCount(), spawnInterval = 1100;

    int health = 3;
    const DWORD totalMs = 100000;
    DWORD startMs = GetTickCount();
    bool gameOver = false, gameWin = false;

    bool showBlast = false; DWORD blastStart = 0, blastDuration = 220;
    bool invincible = false; DWORD invStart = 0, invDuration = 900;

    BeginBatchDraw();
    while (true) {
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) break;
        if (GetAsyncKeyState(VK_F11) & 0x8000) { toggleFullscreen(ws); Sleep(180); }

        int W = getwidth(), H = getheight();

        DWORD now = GetTickCount();
        DWORD elapsed = now - startMs;
        DWORD remaining = (elapsed >= totalMs) ? 0 : (totalMs - elapsed);

        // Background + stars
        putimagePng(0, 0, &bg);
        drawStars(stars, W, H);

        // Spawn meteors
        if (!gameOver && now - lastSpawn >= spawnInterval) {
            lastSpawn = now;
            Bullet b; b.r = 15;
            int edge = rand() % 4;
            if (edge == 0) { b.x = frand(b.r, W - b.r); b.y = b.r; }
            else if (edge == 1) { b.x = W - b.r; b.y = frand(b.r, H - b.r); }
            else if (edge == 2) { b.x = frand(b.r, W - b.r); b.y = H - b.r; }
            else { b.x = b.r; b.y = frand(b.r, H - b.r); }
            float ang = frand(0, 6.28318f), spd = frand(2.2f, 4.2f);
            b.vx = cosf(ang) * spd; b.vy = sinf(ang) * spd;
            b.img = bulletImg;
            bullets.push_back(b);
        }

        // Mouse control
        POINT p; GetCursorPos(&p); ScreenToClient(GetHWnd(), &p);
        rx = (float)p.x; ry = (float)p.y;
        rx = max(rRocket, min((float)(W - rRocket), rx));
        ry = max(rRocket, min((float)(H - rRocket), ry));

        if (!gameOver) for (auto& b : bullets) b.update(W, H);

        // Collision
        if (!gameOver && !invincible) {
            for (auto& b : bullets) {
                float dx = b.x - rx, dy = b.y - ry, Rsum = b.r + rRocket * 0.8f;
                if (dx * dx + dy * dy <= Rsum * Rsum) {
                    health--;
                    showBlast = true;  blastStart = now;
                    invincible = true; invStart = now;
                    if (health <= 0) gameOver = true;
                    break;
                }
            }
        }
        if (invincible && now - invStart >= invDuration) invincible = false;
        if (!gameOver && remaining == 0) { gameOver = true; gameWin = true; }

        // Draw bullets
        for (auto& b : bullets) putimagePng((int)(b.x - b.r), (int)(b.y - b.r), &b.img);

        // Rocket + engine glow
        bool drawR = !(invincible && ((now / 60) % 2 == 0));
        if (drawR) {
            putimagePng((int)(rx - rRocket), (int)(ry - rRocket), &rocket);
            setfillcolor(RGB(120, 220, 255));
            solidcircle((int)rx, (int)(ry + 30), 5);
        }

        // Blast
        if (showBlast) {
            putimagePng((int)(rx - 48), (int)(ry - 48), &blast);
            if (now - blastStart >= blastDuration) showBlast = false;
        }

        // HUD
        settextstyle(24, 0, _T("Consolas")); settextcolor(WHITE);
        TCHAR buf[64]; _stprintf_s(buf, _T("TIME: %ds"), (int)(remaining / 1000));
        outtextxy(W / 2 - 60, 10, buf);
        for (int i = 0; i < health; ++i) putimagePng(10 + i * 36, 40, &heart);

        // Game over
        if (gameOver) {
            settextstyle(60, 0, _T("Consolas"));
            settextcolor(gameWin ? RGB(0, 255, 140) : RGB(255, 60, 60));
            outtextxy(W / 2 - 260, H / 2 - 60, gameWin ? _T("MISSION COMPLETE!") : _T("GAME OVER"));
            settextstyle(26, 0, _T("Consolas")); settextcolor(WHITE);
            outtextxy(W / 2 - 180, H / 2 + 40, _T("Press ENTER to restart or ESC to quit"));
            FlushBatchDraw();
            while (true) {
                if (GetAsyncKeyState(VK_RETURN) & 0x8000) {
                    health = 3; bullets.clear();
                    startMs = GetTickCount(); gameOver = false; gameWin = false;
                    break;
                }
                if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
                    music_stop_and_close();
                    EndBatchDraw(); closegraph(); return 0;
                }
                if (GetAsyncKeyState(VK_F11) & 0x8000) { toggleFullscreen(ws); Sleep(180); }
                Sleep(10);
            }
        }

        FlushBatchDraw();
        Sleep(16);
    }

    // Exit
    music_stop_and_close();
    EndBatchDraw();
    closegraph();
    return 0;
}

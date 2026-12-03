#pragma once
#include <graphics.h>

// Draw PNG with alpha: putimagePng(x, y, &img)
inline void putimagePng(int x, int y, IMAGE* picture)
{
    if (!picture) return;

    DWORD* src = GetImageBuffer(picture);
    DWORD* dst = GetImageBuffer();
    const int sw = picture->getwidth();
    const int sh = picture->getheight();
    const int W = getwidth();
    const int H = getheight();

    for (int iy = 0; iy < sh; ++iy) {
        int dy = y + iy; if (dy < 0 || dy >= H) continue;
        for (int ix = 0; ix < sw; ++ix) {
            int dx = x + ix; if (dx < 0 || dx >= W) continue;

            DWORD s = src[iy * sw + ix];
            BYTE a = (s >> 24) & 0xFF; if (!a) continue;

            BYTE sr = (s >> 16) & 0xFF, sg = (s >> 8) & 0xFF, sb = s & 0xFF;
            DWORD d = dst[dy * W + dx];
            BYTE dr = (d >> 16) & 0xFF, dg = (d >> 8) & 0xFF, db = d & 0xFF;

            BYTE r = (BYTE)((sr * a + dr * (255 - a)) / 255);
            BYTE g = (BYTE)((sg * a + dg * (255 - a)) / 255);
            BYTE b = (BYTE)((sb * a + db * (255 - a)) / 255);

            dst[dy * W + dx] = (0xFFu << 24) | (r << 16) | (g << 8) | b;
        }
    }
}
// Safety shim if someone calls putimagePng(x, &img, y)
inline void putimagePng(int x, IMAGE* pic, int y) { putimagePng(x, y, pic); }

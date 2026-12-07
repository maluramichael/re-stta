// Testbilder aus dem Spiel selbst (re-playbook Abschnitt 24, #3581): Mit STTA_RE_SHOTS=10,20 (Sekunden ab dem ersten
// Bild) und STTA_RE_SHOT_PATH=Ordner/Name schreibt das Spiel seinen Rückpuffer vor dem Zeigen als <Pfad>-<s>s.bmp.
// Nie vom Bildschirm und nie über das Fenster: So kann nichts Fremdes ins Bild geraten, auch wenn andere Fenster davor
// liegen. Ohne die Variablen passiert nichts. tools/run.ps1 setzt sie.
#pragma once

#include <windows.h>

#include <ddraw.h>

#include <cstdio>
#include <cstdlib>

namespace d3d {

// Fälliger Zeitpunkt aus der Liste "10,20": erste Zahl, die größer als done und schon erreicht ist; 0 = keiner.
inline int due_shot(const char* list, int done, int seconds) {
    for (const char* p = list; *p;) {
        char* end = nullptr;
        const long s = std::strtol(p, &end, 10);
        if (end == p) break;
        if (s > done && s <= seconds) return static_cast<int>(s);
        p = *end == ',' ? end + 1 : end;
    }
    return 0;
}

inline void write_surface_bmp(IDirectDrawSurface7* surface, const char* path) {
    DDSURFACEDESC2 desc = {};
    desc.dwSize = sizeof desc;
    HDC source = nullptr;
    if (surface->GetSurfaceDesc(&desc) != DD_OK || surface->GetDC(&source) != DD_OK) return;
    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof info.bmiHeader;
    info.bmiHeader.biWidth = static_cast<LONG>(desc.dwWidth);
    info.bmiHeader.biHeight = static_cast<LONG>(desc.dwHeight);  // von unten nach oben wie in der Datei
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC memory = CreateCompatibleDC(source);
    HBITMAP bitmap = CreateDIBSection(memory, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bitmap) {
        HGDIOBJ before = SelectObject(memory, bitmap);
        // Kopie aus der Oberfläche des Spiels, nicht aus einem Bildschirm- oder Fenster-DC.
        BitBlt(memory, 0, 0, info.bmiHeader.biWidth, info.bmiHeader.biHeight, source, 0, 0, SRCCOPY);
        GdiFlush();
        const DWORD bytes = desc.dwWidth * desc.dwHeight * 4;
        BITMAPFILEHEADER head = {};
        head.bfType = 0x4d42;
        head.bfOffBits = sizeof head + sizeof info.bmiHeader;
        head.bfSize = head.bfOffBits + bytes;
        std::FILE* file = nullptr;
        if (fopen_s(&file, path, "wb") == 0 && file) {
            std::fwrite(&head, sizeof head, 1, file);
            std::fwrite(&info.bmiHeader, sizeof info.bmiHeader, 1, file);
            std::fwrite(bits, 1, bytes, file);
            std::fclose(file);
        }
        SelectObject(memory, before);
        DeleteObject(bitmap);
    }
    DeleteDC(memory);
    surface->ReleaseDC(source);
}

// Je gezeigtem Bild aufrufen.
inline void frame_dump(void* back_buffer) {
    static char list[256], path[MAX_PATH];
    static const bool on = [] {
        const DWORD a = GetEnvironmentVariableA("STTA_RE_SHOTS", list, sizeof list);
        const DWORD b = GetEnvironmentVariableA("STTA_RE_SHOT_PATH", path, sizeof path);
        return a > 0 && a < sizeof list && b > 0 && b < sizeof path;
    }();
    if (!on || !back_buffer) return;
    static const DWORD start = GetTickCount();
    static int done = 0;
    const int s = due_shot(list, done, static_cast<int>((GetTickCount() - start) / 1000));
    if (!s) return;
    done = s;
    char file[MAX_PATH + 32];
    std::snprintf(file, sizeof file, "%s-%ds.bmp", path, s);
    write_surface_bmp(static_cast<IDirectDrawSurface7*>(back_buffer), file);
}

}  // namespace d3d

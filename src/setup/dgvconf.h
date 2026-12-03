/* dgVoodoo.conf des Spielordners anpassen (re-stta-Setup, docs/installer.md). Braucht join, read_file und
   write_file aus patchcore.h. Test: test_patchcore.c. */
#ifndef DGVCONF_H
#define DGVCONF_H

#define DGV_CONF L"dgVoodoo.conf"

/* Vollbild des Launchers an dgVoodoo weitergeben: Mit dem Wrapper bestimmt dessen FullScreenMode, ob das Spiel im
   Fenster läuft, der Registry-Wert "Full Screen" allein reicht nicht. Ersetzt nur die Zeile "FullScreenMode = ..."
   (Abschnitt [General]), der Rest der Datei bleibt, wie er ist. Ohne dgVoodoo.conf (XP, Vista) nichts zu tun. */
static void dgv_set_fullscreen(const wchar_t *dir, int full)
{
    static const char key[] = "FullScreenMode";
    const char *val = full ? "FullScreenMode                       = true" : "FullScreenMode                       = false";
    wchar_t path[MAX_PATH];
    unsigned char *d, *out;
    DWORD len, i, start, end, o = 0, k;
    if (!join(path, dir, DGV_CONF) || !(d = read_file(path, &len))) return;
    for (start = 0; start < len; start = end + 1) {
        for (end = start; end < len && d[end] != '\n'; end++) {}
        for (k = 0; k < sizeof key - 1 && start + k < end && d[start + k] == (unsigned char)key[k]; k++) {}
        if (k == sizeof key - 1 && start + k < end && (d[start + k] == ' ' || d[start + k] == '=')) break;
    }
    if (start >= len || !(out = HeapAlloc(GetProcessHeap(), 0, len + 64))) {
        HeapFree(GetProcessHeap(), 0, d);
        return;
    }
    for (i = 0; i < start; i++) out[o++] = d[i];
    for (i = 0; val[i]; i++) out[o++] = (unsigned char)val[i];
    if (end > start && d[end - 1] == '\r') out[o++] = '\r';
    for (i = end; i < len; i++) out[o++] = d[i];
    write_file(path, out, o);
    HeapFree(GetProcessHeap(), 0, out);
    HeapFree(GetProcessHeap(), 0, d);
}

#endif

// Fotografia una ventana tal como la pinta Windows, con las ventanas de otros plugins dentro
#ifdef _WIN32
#include <windows.h>
#include <vector>
bool fotoVentana (void* ventana, std::vector<unsigned>& puntos, int& ancho, int& alto)
{
    auto h = (HWND) ventana; RECT r {}; if (! GetWindowRect (h, &r)) return false; ancho = r.right - r.left; alto = r.bottom - r.top; if (ancho < 1 || alto < 1) return false;
    puntos.assign ((size_t) ancho * (size_t) alto, 0); HDC pantalla = GetDC (nullptr), dc = CreateCompatibleDC (pantalla); BITMAPINFO b {}; b.bmiHeader.biSize = sizeof (BITMAPINFOHEADER); b.bmiHeader.biWidth = ancho; b.bmiHeader.biHeight = -alto; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32; b.bmiHeader.biCompression = BI_RGB;
    HBITMAP m = CreateCompatibleBitmap (pantalla, ancho, alto); auto antes = SelectObject (dc, m); const bool ok = PrintWindow (h, dc, 2) != 0; SelectObject (dc, antes); GetDIBits (dc, m, 0, (UINT) alto, puntos.data(), &b, DIB_RGB_COLORS); DeleteObject (m); DeleteDC (dc); ReleaseDC (nullptr, pantalla); return ok;
}
#endif

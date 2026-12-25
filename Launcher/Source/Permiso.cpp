#include "Permiso.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <objbase.h>

int conPermiso (const wchar_t* programa, const wchar_t* parametros, void* ventana, const std::atomic<bool>& cancelar)
{
    const HRESULT com = CoInitializeEx (nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    SHELLEXECUTEINFOW info = {};
    info.cbSize = sizeof (info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    info.hwnd = (HWND) ventana;
    info.lpVerb = L"runas";
    info.lpFile = programa;
    info.lpParameters = parametros;
    info.nShow = SW_HIDE;
    int codigo = kNoSeAbrio;
    if (ShellExecuteExW (&info) && info.hProcess != nullptr)
    {
        DWORD salida = 0;
        while (WaitForSingleObject (info.hProcess, 100) == WAIT_TIMEOUT && ! cancelar.load()) {}
        if (GetExitCodeProcess (info.hProcess, &salida)) codigo = (int) salida;
        CloseHandle (info.hProcess);
    }
    else if (GetLastError() == ERROR_CANCELLED) codigo = kSinPermiso;
    if (SUCCEEDED (com)) CoUninitialize();
    return codigo;
}

#pragma once
#include <atomic>
// Abre un programa con permiso de administrador y espera a que termine.
// Devuelve su codigo de salida, o uno de estos si no llego a abrirse.
constexpr int kSinPermiso = -1, kNoSeAbrio = -2;
int conPermiso (const wchar_t* programa, const wchar_t* parametros, void* ventana, const std::atomic<bool>& cancelar);

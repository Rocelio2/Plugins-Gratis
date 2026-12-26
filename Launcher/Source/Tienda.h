#pragma once
#include "Estudio.h"
#include "Permiso.h"

namespace olimpo
{
// Mira GitHub, descarga, instala y quita. Solo usa internet para mirar y descargar
class Tienda : private juce::Thread
{
public:
    explicit Tienda (Estudio& x) : Thread ("Olimpo tienda"), e (x) {}
    ~Tienda() override { cancelar = true; *vivo = false; stopThread (20000); }

    enum Estado { sinInstalar, alDia, hayNueva };
    Estado estado (const Producto& p) const
    {
        if (p.propio) return alDia;
        const auto i = instalador::mirar (e.cargador.carpeta, p); if (i.version.isEmpty()) return sinInstalar;
        return i.nombreViejo || (p.version.isNotEmpty() && comparar (p.version, i.version) > 0) ? hayNueva : alDia;
    }
    int novedades() const { int n = 0; for (auto& p : e.catalogo.plugins) if (p.version.isNotEmpty() && estado (p) == hayNueva) ++n; return n; }

    void mirar (bool avisar)
    {
        if (isThreadRunning()) return; mensaje = avisar ? String ("Mirando GitHub...") : String(); trabajo = [this, avisar]
        {
            const auto texto = red::catalogo(); fin ([this, texto, avisar]
            {
                const auto nuevo = Catalogo::leer (texto); if (! nuevo.leido) { mensaje = avisar ? tx ("Sin conexión con GitHub. Todo lo demás sigue funcionando.") : String(); return; }
                juce::StringArray recientes; for (auto& p : nuevo.plugins) if (e.catalogo.buscar (p.id) == nullptr) recientes.add (p.nombre);
                e.catalogo = nuevo; Estudio::archivoCatalogo().getParentDirectory().createDirectory(); Estudio::archivoCatalogo().replaceWithText (texto);
                mensaje = recientes.isEmpty() ? (avisar ? String ("Lista actualizada.") : String()) : tx ("Nuevo en Olimpo: ") + recientes.joinIntoString (", ") + tx (". Ya puedes descargarlo.");
                if (recientes.size() > 0) e.aviso = mensaje;
            });
        }; startThread();
    }
    void instalar (std::vector<Producto> lista, void* ventana)
    {
        if (isThreadRunning() || lista.empty()) return; const auto programa = ayudante(); if (! programa.existsAsFile()) { mensaje = tx ("Falta el instalador de Olimpo. Vuelve a descargar Olimpo."); return; }
        trabajando = true; avance = 0; mensaje = "Descargando..."; trabajo = [this, lista, ventana, programa]
        {
            const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Olimpo-" + juce::Uuid().toString()); dir.createDirectory(); String orden, error; juce::int64 total = 0, hecho = 0; for (auto& p : lista) total += p.bytes;
            for (auto& p : lista)
            {
                juce::MemoryBlock m; const auto antes = hecho; if (! red::bajar (p.zip, {}, m, [&] (juce::int64 n) { avance = (float) ((double) (antes + n) / (double) juce::jmax ((juce::int64) 1, total)); return ! threadShouldExit(); }, 200 << 20)) { error = "No se pudo descargar " + p.nombre + tx (". Revisa tu conexión."); break; }
                if (huella (m) != p.sha) { error = instalador::explicar (instalador::zipMalo); break; } hecho += p.bytes;
                const auto f = dir.getChildFile (p.id + ".zip"); if (! f.replaceWithData (m.getData(), m.getSize())) { error = "No queda espacio para la descarga."; break; }
                orden << "--instalar \"" << p.nombre << "\" \"" << (p.antes.isEmpty() ? String ("-") : p.antes) << "\" " << p.codigo << " " << p.sha << " \"" << f.getFullPathName() << "\" ";
            }
            int r = 0; if (error.isEmpty() && ! threadShouldExit()) { decir (tx ("Acepta el permiso de Windows para instalar.")); r = conPermiso (programa.getFullPathName().toWideCharPointer(), orden.toWideCharPointer(), ventana, cancelar); error = instalador::explicar (r); }
            dir.deleteRecursively(); fin ([this, error, n = lista.size(), nombre = lista[0].nombre] { mensaje = error.isNotEmpty() ? error : n == 1 ? nombre + tx (" instalado. Ya puedes usarlo en Olimpo y en tu DAW.") : tx ("Todo instalado."); revivir(); });
        }; startThread();
    }
    void quitar (const Producto& p, void* ventana)
    {
        if (p.delPc()) return; if (p.propio) { mensaje = propios::archivo (p.id).moveToTrash() ? p.nombre + tx (" está en la papelera.") : tx ("Está en uso. Quítalo de la canción y vuelve a intentarlo."); return; }
        if (isThreadRunning()) return; const auto programa = ayudante(); if (! programa.existsAsFile()) { mensaje = tx ("Falta el instalador de Olimpo. Vuelve a descargar Olimpo."); return; }
        trabajando = true; mensaje = tx ("Acepta el permiso de Windows para borrarlo."); const String orden = "--quitar \"" + p.nombre + "\" \"" + (p.antes.isEmpty() ? String ("-") : p.antes) + "\" " + p.codigo;
        trabajo = [this, orden, programa, ventana, nombre = p.nombre] { const int r = conPermiso (programa.getFullPathName().toWideCharPointer(), orden.toWideCharPointer(), ventana, cancelar); fin ([this, r, nombre] { mensaje = r == 0 ? nombre + " borrado." : instalador::explicar (r); }); }; startThread();
    }
    // Si faltaba un plugin en la cancion y ahora esta, vuelve con su sonido
    void revivir()
    {
        auto falta = [this] (UnidadPtr& u) { const auto p = e.producto (u->tipo); return u->falta() && p.id.isNotEmpty() && e.cargador.disponible (p); };
        std::vector<std::pair<UnidadPtr*, UnidadPtr>> v; auto ver = [&] (std::vector<UnidadPtr>& l) { for (auto& u : l) if (falta (u)) v.push_back ({ &u, e.despertar (*u) }); };
        for (auto& p : e.c.pistas) if (p->congelada == nullptr) { ver (p->instrumentos); ver (p->efectos); } ver (e.c.master);
        if (! v.empty()) e.cambiar ([&] { for (auto& x : v) *x.first = x.second; }, false);
    }
    static juce::File ayudante()
    {
        const auto yo = juce::File::getSpecialLocation (juce::File::currentExecutableFile); if (yo.hasFileExtension ("exe")) return yo;
        return yo.getParentDirectory().getSiblingFile ("Resources").getChildFile ("Instalador de Olimpo.exe");
    }
    String mensaje; bool trabajando = false; std::atomic<float> avance { 0 };

private:
    void run() override { trabajo(); }
    void decir (const String& s) { juce::MessageManager::callAsync ([this, s, v = vivo] { if (*v) mensaje = s; }); }
    void fin (std::function<void()> f) { juce::MessageManager::callAsync ([this, f, v = vivo] { if (! *v) return; stopThread (5000); trabajando = false; f(); ++e.revision; }); }
    Estudio& e; std::function<void()> trabajo; std::shared_ptr<bool> vivo = std::make_shared<bool> (true); std::atomic<bool> cancelar { false };
};
}

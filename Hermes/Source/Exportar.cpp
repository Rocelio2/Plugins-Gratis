#include "Exportar.h"
#include <juce_audio_devices/juce_audio_devices.h>

#if JUCE_WINDOWS
#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#pragma comment (lib, "mfplat.lib")
#pragma comment (lib, "mf.lib")
#pragma comment (lib, "mfreadwrite.lib")
#pragma comment (lib, "mfuuid.lib")
#pragma comment (lib, "ole32.lib")

namespace
{
template <typename T> struct Com { T* p = nullptr; ~Com() { if (p != nullptr) p->Release(); } T** operator&() { return &p; } T* operator->() const { return p; } };
struct Media { HRESULT com, mf; Media() : com (CoInitializeEx (nullptr, COINIT_MULTITHREADED)), mf (MFStartup (MF_VERSION, MFSTARTUP_LITE)) {} ~Media() { if (SUCCEEDED (mf)) MFShutdown(); if (SUCCEEDED (com)) CoUninitialize(); } };

bool mp3 (const juce::File& f, const juce::AudioBuffer<float>& b, int sr, int kbps)
{
    Media media; if (FAILED (media.mf)) return false; const int canales = 2, n = b.getNumSamples();
    // De lo que ofrece Windows, la calidad mas cercana a la pedida para esta frecuencia
    Com<IMFCollection> lista; if (FAILED (MFTranscodeGetAudioOutputAvailableTypes (MFAudioFormat_MP3, MFT_ENUM_FLAG_ALL, nullptr, &lista))) return false;
    DWORD cuantos = 0; lista->GetElementCount (&cuantos); Com<IMFMediaType> sale; UINT32 mejor = 0;
    auto distancia = [kbps] (UINT32 bytes) { return std::abs ((int) bytes * 8 - kbps * 1000); };
    for (DWORD i = 0; i < cuantos; ++i)
    {
        Com<IUnknown> u; Com<IMFMediaType> t; if (FAILED (lista->GetElement (i, &u)) || FAILED (u->QueryInterface (IID_PPV_ARGS (&t)))) continue; UINT32 q = 0, c = 0, bytes = 0; t->GetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, &q); t->GetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, &c); t->GetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, &bytes);
        if ((int) q == sr && (int) c == canales && bytes > 0 && (mejor == 0 || distancia (bytes) < distancia (mejor))) { mejor = bytes; if (sale.p != nullptr) sale.p->Release(); sale.p = t.p; t.p = nullptr; }
    }
    if (mejor == 0) return false;
    Com<IMFMediaType> entra; if (FAILED (MFCreateMediaType (&entra))) return false; entra->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio); entra->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_PCM); entra->SetUINT32 (MF_MT_AUDIO_BITS_PER_SAMPLE, 16); entra->SetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, (UINT32) sr);
    entra->SetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, canales); entra->SetUINT32 (MF_MT_AUDIO_BLOCK_ALIGNMENT, canales * 2); entra->SetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, (UINT32) sr * canales * 2); entra->SetUINT32 (MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
    Com<IMFSinkWriter> w; DWORD pista = 0; if (FAILED (MFCreateSinkWriterFromURL (f.getFullPathName().toWideCharPointer(), nullptr, nullptr, &w)) || FAILED (w->AddStream (sale.p, &pista)) || FAILED (w->SetInputMediaType (pista, entra.p, nullptr)) || FAILED (w->BeginWriting())) return false;
    juce::Random azar (1); const int trozo = 4608;
    for (int i = 0; i < n; i += trozo)
    {
        const int k = juce::jmin (trozo, n - i); Com<IMFMediaBuffer> m; Com<IMFSample> s; BYTE* d = nullptr; const DWORD bytes = (DWORD) (k * canales * 2);
        if (FAILED (MFCreateMemoryBuffer (bytes, &m)) || FAILED (m->Lock (&d, nullptr, nullptr))) return false; auto* o = reinterpret_cast<juce::int16*> (d);
        for (int j = 0; j < k; ++j) for (int c = 0; c < canales; ++c) { const float v = b.getSample (juce::jmin (c, b.getNumChannels() - 1), i + j) * 32766.f + azar.nextFloat() - azar.nextFloat(); *o++ = (juce::int16) juce::jlimit (-32768, 32767, juce::roundToInt (v)); }
        m->Unlock(); m->SetCurrentLength (bytes); if (FAILED (MFCreateSample (&s)) || FAILED (s->AddBuffer (m.p))) return false; s->SetSampleTime ((LONGLONG) i * 10000000 / sr); s->SetSampleDuration ((LONGLONG) k * 10000000 / sr); if (FAILED (w->WriteSample (pista, s.p))) return false;
    }
    return SUCCEEDED (w->Finalize());
}
}
#endif

namespace exportar
{
static juce::AudioBuffer<float> aFrecuencia (const juce::AudioBuffer<float>& b, double de, double a)
{
    juce::AudioBuffer<float> copia (b); juce::MemoryAudioSource m (copia, false, false); juce::ResamplingAudioSource r (&m, false, b.getNumChannels()); r.setResamplingRatio (de / a);
    juce::AudioBuffer<float> o (b.getNumChannels(), (int) std::ceil (b.getNumSamples() * a / de)); r.prepareToPlay (4096, a); for (int i = 0; i < o.getNumSamples(); i += 4096) r.getNextAudioBlock ({ &o, i, juce::jmin (4096, o.getNumSamples() - i) }); return o;
}

bool guardar (const juce::File& f, const juce::AudioBuffer<float>& b, double sr, juce::String& error, Calidad calidad)
{
    error = juce::String::fromUTF8 ("No se pudo guardar ahí. Prueba con otra carpeta."); if (b.getNumSamples() < 1 || ! f.getParentDirectory().createDirectory()) return false;
    const auto tipo = f.getFileExtension().toLowerCase(); juce::TemporaryFile t (f);
    if (tipo == ".mp3")
    {
       #if JUCE_WINDOWS
        const int q = std::abs (sr - 44100) < 1 ? 44100 : std::abs (sr - 32000) < 1 ? 32000 : 48000; const bool ok = std::abs (sr - q) < 1 ? mp3 (t.getFile(), b, q, calidad.kbps) : mp3 (t.getFile(), aFrecuencia (b, sr, q), q, calidad.kbps);
        if (! ok) { error = juce::String::fromUTF8 ("Este Windows no pudo crear el MP3. Expórtalo en WAV o FLAC."); return false; }
       #else
        return false;
       #endif
    }
    else
    {
        std::unique_ptr<juce::AudioFormat> a; if (tipo == ".flac") a = std::make_unique<juce::FlacAudioFormat>(); else if (tipo == ".ogg") a = std::make_unique<juce::OggVorbisAudioFormat>(); else if (tipo == ".aiff" || tipo == ".aif") a = std::make_unique<juce::AiffAudioFormat>(); else a = std::make_unique<juce::WavAudioFormat>();
        auto o = std::make_unique<juce::FileOutputStream> (t.getFile()); if (! o->openedOk()) return false; const auto calidades = a->getQualityOptions();
        const int bits = tipo == ".ogg" ? 16 : tipo == ".wav" ? calidad.bits : juce::jmin (24, calidad.bits); int cual = juce::jmax (0, calidades.size() - 2); if (calidad.kbps < 320) { int cerca = 100000; for (int i = 0; i < calidades.size(); ++i) if (const int d = std::abs (calidades[i].getIntValue() - calidad.kbps); d < cerca) { cerca = d; cual = i; } }
        std::unique_ptr<juce::AudioFormatWriter> w (a->createWriterFor (o.get(), sr, (unsigned) b.getNumChannels(), bits, {}, tipo == ".ogg" ? cual : 0)); if (w == nullptr) return false; o.release();
        if (bits == 16 && tipo != ".ogg") // un ruido inaudible evita la distorsion al bajar a 16 bits
        {
            juce::AudioBuffer<float> d; juce::Random azar (1); for (int i = 0; i < b.getNumSamples(); i += 8192) { const int n = juce::jmin (8192, b.getNumSamples() - i); d.setSize (b.getNumChannels(), n, false, false, true); for (int c = 0; c < b.getNumChannels(); ++c) { const auto* x = b.getReadPointer (c, i); auto* y = d.getWritePointer (c); for (int k = 0; k < n; ++k) y[k] = juce::jlimit (-1.f, 1.f, x[k] + (azar.nextFloat() - azar.nextFloat()) / 32768.f); } if (! w->writeFromAudioSampleBuffer (d, 0, n)) return false; }
        }
        else if (! w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples())) return false;
    }
    if (! t.overwriteTargetFileWithTemporary()) return false; error.clear(); return true;
}
}

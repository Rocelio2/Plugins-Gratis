#pragma once
#include <string>
#include <vector>

// Sonidos para lo que se graba: una cadena de Polytheist por instrumento y genero. En la voz se ajusta ademas a hombre o mujer
namespace olimpo
{
enum Fuente { fGeneral, fVoz, fElectrica, fAcustica, fBajo, fBajoSynth, fSynth, fTeclado, fPiano, kFuentes };
struct InfoFuente { const char* id; const char* nombre; const char* ayuda; bool mono, midi; const char* orden; };
inline const InfoFuente& fuente (int i)
{
    static const InfoFuente l[kFuentes] {
        { "general", "General", "Solo grabar, sin efectos y sin pensar", false, false, "" },
        { "voz", "Voz", "Cantada, rapeada o hablada", true, false, "A2EKSXCDR" },
        { "electrica", "Guitarra eléctrica", "Conectada por cable o interfaz", true, false, "KXSOECHVDR" },
        { "acustica", "Guitarra acústica", "Con micrófono o por cable", true, false, "EKSCVDR" },
        { "bajo", "Bajo", "Eléctrico o contrabajo", true, true, "EKXSOCR" },
        { "bajosynth", "Bajo synth", "Graves de sintetizador", false, true, "XSFEKCPR" },
        { "synth", "Sintetizador", "Leads, pads y arpegios", false, true, "XSFECHPDR" },
        { "teclado", "Teclado", "Piano eléctrico, órgano y otros", false, true, "SOEVHCKDR" },
        { "piano", "Piano", "Acústico o digital", false, true, "EKSOWDR" },
    };
    return l[i];
}

inline constexpr int kGeneros = 16;
inline const char* genero (int i)
{
    static const char* l[kGeneros] { "Pop", "Reguetón", "Trap", "Rap", "R&B", "Balada", "Rock", "Metal", "Electrónica", "House", "Funk y disco", "Lo-fi", "Indie", "Bachata y salsa", "Regional mexicano", "Jazz" };
    return l[i];
}

struct Cadena { const char* activos; const char* valores; };
inline const Cadena& cadena (int f, int g)
{
    static const Cadena l[kFuentes - 1][kGeneros] {
        { // Voz. A: afinador (atmode 0 natural, 1 con efecto)
            { "A2EKSDR", "atmode=0 atnspeed=70 atamt=85 mid=2 high=3.5 comp=48 cmod=1 sdrive=14 smix=30 sync=2 dfb=18 dlevel=16 dcut=350 dduck=60 rtype=1 rmix=18 decay=1.7 pre=40 lowcut=280 rduck=35" },
            { "A2EKSDR", "atmode=1 atspeed=12 atamt=100 mid=2.5 high=4 comp=56 cmod=1 sdrive=20 smix=40 sync=3 dfb=22 dlevel=20 dcut=400 dduck=65 ping=1 rtype=1 rmix=14 decay=1.3 pre=30 lowcut=320 rduck=40" },
            { "A2EKSDR", "atmode=1 atspeed=0 atamt=100 mid=2 high=4.5 comp=60 cmod=1 sdrive=24 smix=45 sync=2 dfb=30 dlevel=26 dcut=400 dtone=35 dduck=70 ping=1 rtype=1 rmix=20 decay=2.2 pre=25 lowcut=300 highcut=8000 rduck=45" },
            { "2EKSR", "mid=3 high=2.5 comp=60 cmod=1 sdrive=26 smix=45 rtype=2 rmix=8 decay=0.6 pre=10 lowcut=300 rduck=20" },
            { "A2EKSDR", "atmode=0 atnspeed=55 atamt=90 mid=1 high=3 comp=46 cmod=2 sdrive=16 smix=35 sync=3 dfb=25 dlevel=18 dcut=350 dtone=40 dduck=60 rtype=1 rmix=24 decay=2.4 pre=45 warmth=55 lowcut=260 rduck=35" },
            { "A2EKR", "atmode=0 atnspeed=130 atamt=65 mid=1.5 high=2.5 comp=40 cmod=2 rtype=0 rmix=30 decay=3.2 pre=60 size=50 warmth=50 lowcut=240 rduck=28" },
            { "2EKSDR", "mid=3 high=2 comp=58 cmod=1 sdrive=34 smix=50 sync=0 dtime=115 dfb=6 dlevel=18 dcut=300 rtype=1 rmix=14 decay=1.4 pre=20 lowcut=260 rduck=20" },
            { "2EKXR", "mid=3.5 high=2.5 comp=66 cmod=1 xtype=3 xdrive=26 xmix=30 rtype=1 rmix=10 decay=1.1 pre=15 lowcut=300 rduck=25" },
            { "A2EKSCDR", "atmode=1 atspeed=20 atamt=95 mid=2 high=4.5 comp=54 cmod=1 sdrive=18 smix=35 cmode=1 cmix=22 sync=3 dfb=34 dlevel=28 dcut=400 dduck=70 ping=1 rtype=1 rmix=26 decay=3 pre=30 lowcut=320 rduck=50" },
            { "A2EKDR", "atmode=0 atnspeed=60 atamt=85 mid=2 high=3 comp=52 cmod=5 sync=4 dfb=28 dlevel=18 dcut=450 dduck=60 rtype=1 rmix=18 decay=1.6 pre=25 lowcut=350 rduck=45" },
            { "2EKSDR", "mid=2.5 high=2 comp=50 cmod=1 sdrive=26 smix=45 stype=1 sync=0 dtime=95 dfb=0 dlevel=14 dcut=300 rtype=1 rmix=15 decay=1.5 pre=20 warmth=50 lowcut=250 rduck=18" },
            { "2EKSR", "mid=1 high=-4 eqlp=7000 comp=50 cmod=7 sdrive=38 smix=60 stype=1 rtype=2 rmix=14 decay=0.9 lowcut=250 highcut=5000 warmth=75" },
            { "2EKSCDR", "mid=1.5 high=2 comp=46 cmod=2 sdrive=24 smix=45 stype=1 cmix=16 cmode=0 sync=0 dtime=130 dfb=14 dlevel=22 dtone=35 rtype=5 rmix=20 decay=1.8 lowcut=280 rduck=18" },
            { "2EKDR", "mid=2 high=3 comp=50 cmod=2 sync=4 dfb=16 dlevel=16 dcut=350 dduck=50 rtype=0 rmix=20 decay=1.8 size=32 pre=35 lowcut=280 rduck=28" },
            { "2EKDR", "mid=3 high=2 comp=52 cmod=3 sync=0 dtime=150 dfb=12 dlevel=18 dcut=300 rtype=0 rmix=18 decay=1.8 size=34 pre=30 lowcut=260 rduck=22" },
            { "2EKR", "mid=0.5 high=1.5 comp=30 cmod=7 rtype=3 rmix=16 decay=1.4 size=30 pre=20 warmth=60 lowcut=200" } },
        { // Guitarra electrica. X: distorsion, S con stype=7: ampli, O con otype=5: altavoz del ampli
            { "KSOECDR", "comp=42 cmod=1 stype=7 sdrive=22 otype=5 odrive=12 eqhp=110 mid=1.5 high=3 cmode=1 cmix=26 sync=3 dfb=20 dlevel=18 rtype=1 rmix=16 decay=1.6 lowcut=250" },
            { "KSOEDR", "comp=46 cmod=1 stype=7 sdrive=18 otype=5 odrive=10 eqhp=180 mid=2 high=3 sync=3 dfb=28 dlevel=24 ping=1 rtype=1 rmix=18 decay=1.6 lowcut=300" },
            { "KSOECDR", "comp=44 cmod=1 stype=7 sdrive=20 otype=5 odrive=10 eqhp=200 high=-1 cmix=30 cdepth=55 sync=2 dfb=34 dlevel=26 dtone=30 rtype=1 rmix=28 decay=2.8 lowcut=300 highcut=6500" },
            { "KSOER", "comp=48 cmod=7 stype=1 sdrive=36 otype=5 odrive=16 eqhp=150 eqlp=6500 mid=1 rtype=2 rmix=12 decay=0.9 lowcut=250" },
            { "KSOECR", "comp=44 cmod=2 stype=7 sdrive=14 otype=5 odrive=8 eqhp=100 high=2 cmode=2 cmix=28 rtype=1 rmix=20 decay=1.9 warmth=55 lowcut=220" },
            { "KSOECDR", "comp=36 cmod=2 stype=7 sdrive=12 otype=5 odrive=6 eqhp=100 high=2 cmode=1 cmix=30 sync=2 dfb=22 dlevel=20 rtype=0 rmix=28 decay=3 lowcut=220" },
            { "XSOER", "xtype=6 xdrive=48 xtone=62 stype=7 sdrive=42 otype=5 odrive=22 eqhp=90 mid=2 midf=1400 high=2 rtype=2 rmix=12 decay=1 lowcut=200" },
            { "XSOER", "xtype=2 xdrive=62 xtone=62 xlow=130 stype=7 sdrive=38 otype=5 odrive=18 eqhp=90 eqhps=3 low=2 lowf=120 mid=-2.5 midf=650 high=2.5 eqlp=8500 rtype=2 rmix=6 decay=0.7 lowcut=250" },
            { "KSOECDR", "comp=52 cmod=1 stype=7 sdrive=20 otype=5 odrive=10 eqhp=200 high=3.5 cmode=1 cmix=30 sync=3 dfb=40 dlevel=34 ping=1 rtype=1 rmix=28 decay=2.8 lowcut=300" },
            { "KSOEHR", "comp=54 cmod=5 stype=7 sdrive=14 otype=5 odrive=8 eqhp=200 mid=1.5 high=3 htype=1 hmix=40 hdepth=45 rtype=1 rmix=12 decay=1 lowcut=300" },
            { "KSOEHR", "comp=56 cmod=1 stype=7 sdrive=12 otype=5 odrive=6 eqhp=140 mid=2 midf=2200 high=3 htype=1 hmix=50 hrate=0.5 rtype=5 rmix=9 decay=1 lowcut=250" },
            { "KSOEVR", "comp=42 cmod=7 stype=1 sdrive=34 otype=5 odrive=16 eqhp=130 eqlp=5000 high=-2 vdepth=30 vrate=3.2 rtype=2 rmix=20 decay=1.3 lowcut=250 highcut=5000" },
            { "KSOECDR", "comp=36 cmod=2 stype=7 sdrive=32 otype=5 odrive=18 eqhp=110 mid=1 high=1.5 cmode=5 cmix=30 sync=0 dtime=140 dfb=18 dlevel=24 dtone=40 rtype=5 rmix=26 decay=2 lowcut=220" },
            { "KSOECDR", "comp=46 cmod=1 stype=7 sdrive=8 otype=5 odrive=5 eqhp=150 mid=1.5 midf=2500 high=4 cmode=2 cmix=40 sync=4 dfb=20 dlevel=20 rtype=0 rmix=20 decay=1.8 lowcut=280" },
            { "KSOER", "comp=44 cmod=3 stype=7 sdrive=20 otype=5 odrive=12 eqhp=120 mid=2.5 high=2.5 rtype=5 rmix=16 decay=1.5 lowcut=240" },
            { "KSOER", "comp=26 cmod=7 stype=5 sdrive=14 smix=45 otype=5 odrive=6 eqhp=80 mid=-1 high=-3 rtype=3 rmix=14 decay=1.3 warmth=60 lowcut=180" } },
        { // Guitarra acustica
            { "EKSR", "eqhp=110 low=-2 lowf=220 mid=1 midf=3500 high=4 highf=10000 comp=42 cmod=1 sdrive=10 smix=25 rtype=1 rmix=14 decay=1.5 lowcut=260" },
            { "EKDR", "eqhp=180 low=-3 lowf=250 mid=2 midf=3200 high=4 comp=50 cmod=1 sync=3 dfb=22 dlevel=18 ping=1 rtype=1 rmix=16 decay=1.5 lowcut=320" },
            { "EKCDR", "eqhp=180 low=-3 lowf=250 high=1.5 comp=48 cmod=1 cmix=24 sync=2 dfb=30 dlevel=22 dtone=35 rtype=1 rmix=26 decay=2.6 lowcut=300 highcut=8000" },
            { "EKSR", "eqhp=150 low=-1 lowf=250 mid=1 high=-1 comp=50 cmod=7 stype=1 sdrive=30 smix=50 rtype=2 rmix=10 decay=0.8 lowcut=250" },
            { "EKCR", "eqhp=100 low=-2 lowf=250 mid=0.5 high=3 comp=40 cmod=2 cmode=1 cmix=20 rtype=1 rmix=20 decay=2 warmth=55 lowcut=240" },
            { "EKCR", "eqhp=85 low=-1.5 lowf=220 mid=0.5 midf=3500 high=3.5 comp=34 cmod=2 cmode=1 cmix=16 rtype=0 rmix=26 decay=2.8 lowcut=220" },
            { "EKSR", "eqhp=110 low=-2.5 lowf=220 mid=2 midf=2800 high=3 comp=52 cmod=1 sdrive=20 smix=35 rtype=2 rmix=12 decay=1 lowcut=250" },
            { "EKR", "eqhp=90 low=-2 lowf=250 mid=1 midf=3200 high=4 comp=42 cmod=3 rtype=4 rmix=22 decay=3.2 lowcut=280" },
            { "EKDR", "eqhp=200 low=-3 lowf=280 mid=2 midf=3500 high=4.5 comp=54 cmod=5 sync=3 dfb=34 dlevel=28 ping=1 rtype=1 rmix=24 decay=2.6 lowcut=320" },
            { "EKDR", "eqhp=200 low=-3 lowf=280 mid=2 midf=3000 high=3.5 comp=54 cmod=5 sync=4 dfb=20 dlevel=16 rtype=1 rmix=12 decay=1.1 lowcut=320" },
            { "EKSR", "eqhp=160 low=-3 lowf=250 mid=2.5 midf=2600 high=3 comp=54 cmod=1 sdrive=14 smix=30 rtype=2 rmix=9 decay=0.8 lowcut=280" },
            { "EKSR", "eqhp=130 eqlp=6000 low=-1 high=-3 comp=44 cmod=7 stype=1 sdrive=34 smix=55 rtype=2 rmix=16 decay=1.1 highcut=5000 lowcut=240" },
            { "EKSR", "eqhp=95 low=-2 lowf=220 mid=1 midf=2500 high=2 comp=38 cmod=2 stype=1 sdrive=18 smix=35 rtype=5 rmix=16 decay=1.6 lowcut=240" },
            { "EKDR", "eqhp=120 low=-2.5 lowf=230 mid=2.5 midf=3500 high=5 comp=46 cmod=1 sync=4 dfb=16 dlevel=16 rtype=0 rmix=18 decay=1.7 lowcut=280" },
            { "EKR", "eqhp=100 low=-2 lowf=230 mid=3 midf=3000 high=3.5 comp=48 cmod=3 rtype=0 rmix=12 decay=1.3 lowcut=260" },
            { "EKR", "eqhp=75 low=-1.5 lowf=250 mid=0.5 midf=2500 high=1 comp=24 cmod=7 rtype=3 rmix=13 decay=1.3 warmth=55 lowcut=200" } },
        { // Bajo
            { "EKS", "eqhp=35 low=2 lowf=90 mid=1.5 midf=900 high=1 comp=54 cmod=1 sdrive=20 smix=40" },
            { "EKS", "eqhp=30 low=3 lowf=70 mid=-1 midf=400 high=-1 comp=58 cmod=5 sdrive=26 smix=45" },
            { "EKS", "eqhp=28 low=3.5 lowf=60 mid=-1.5 midf=350 high=-2 comp=58 cmod=1 stype=5 sdrive=40 smix=50" },
            { "EKS", "eqhp=32 low=2.5 lowf=75 mid=1 midf=700 high=-1.5 comp=56 cmod=7 stype=1 sdrive=32 smix=50" },
            { "EKS", "eqhp=32 low=2.5 lowf=80 mid=0.5 midf=700 high=-1 comp=50 cmod=2 sdrive=18 smix=40" },
            { "EK", "eqhp=35 low=2 lowf=85 mid=1 midf=800 high=-1 comp=48 cmod=2" },
            { "EKXO", "eqhp=45 low=1.5 lowf=90 mid=2 midf=900 high=2 comp=58 cmod=1 xtype=6 xdrive=36 xmix=38 otype=5 odrive=14 omix=30 odry=70" },
            { "EKX", "eqhp=45 low=2 lowf=80 mid=1.5 midf=1500 high=3 comp=66 cmod=1 xtype=2 xdrive=50 xmix=45 xband=1 xbl=0 xbm=90 xbh=70 xcl=220" },
            { "EKS", "eqhp=30 low=2.5 lowf=70 mid=1 midf=1000 high=2 comp=62 cmod=5 sdrive=28 smix=50" },
            { "EKS", "eqhp=32 low=2.5 lowf=80 mid=1.5 midf=900 high=0.5 comp=60 cmod=5 sdrive=18 smix=40" },
            { "EKC", "eqhp=38 low=2 lowf=90 mid=2 midf=1200 high=4 comp=60 cmod=1 cmode=1 cmix=14" },
            { "EKS", "eqhp=32 low=2 lowf=90 eqlp=2800 high=-4 comp=50 cmod=7 stype=1 sdrive=36 smix=55" },
            { "EKSC", "eqhp=36 low=1.5 lowf=90 mid=1.5 midf=800 high=1 comp=48 cmod=2 sdrive=28 smix=45 cmix=16" },
            { "EK", "eqhp=38 low=2 lowf=85 mid=2.5 midf=700 high=-1 comp=54 cmod=2" },
            { "EKS", "eqhp=36 low=2 lowf=85 mid=2.5 midf=800 high=1 comp=56 cmod=3 sdrive=14 smix=35" },
            { "EKR", "eqhp=38 low=1 lowf=90 mid=1.5 midf=700 high=-1.5 comp=30 cmod=7 rtype=2 rmix=7 decay=0.7 lowcut=250" } },
        { // Bajo synth
            { "SEK", "sdrive=22 smix=45 eqhp=28 low=2 lowf=80 mid=1 midf=1200 high=2 comp=46 cmod=5" },
            { "SEK", "stype=1 sdrive=32 smix=55 eqhp=26 low=3 lowf=62 mid=-1 midf=350 comp=54 cmod=5" },
            { "XEK", "xtype=3 xdrive=34 xmix=45 eqhp=24 low=2 lowf=52 mid=-1.5 midf=300 comp=46 cmod=1" },
            { "SEK", "stype=1 sdrive=36 smix=55 eqhp=28 low=2.5 lowf=65 eqlp=5000 comp=50 cmod=7" },
            { "SEK", "sdrive=20 smix=40 eqhp=28 low=2.5 lowf=70 eqlp=6000 high=-1 comp=44 cmod=2" },
            { "EK", "eqhp=28 low=1.5 lowf=75 eqlp=5000 high=-2 comp=38 cmod=2" },
            { "XEK", "xtype=0 xdrive=40 xmix=45 eqhp=32 low=2 lowf=80 mid=2 midf=1100 comp=52 cmod=1" },
            { "XEK", "xtype=2 xdrive=52 xmix=50 xband=1 xbl=0 xbm=90 xbh=60 xcl=160 eqhp=30 low=2 lowf=70 comp=58 cmod=1" },
            { "XEKP", "xtype=3 xdrive=36 xmix=45 eqhp=26 low=1.5 lowf=60 mid=1.5 midf=1500 high=3 comp=52 cmod=5 pdiv=2 pdepth=55" },
            { "SEKP", "sdrive=24 smix=45 eqhp=28 low=2 lowf=70 mid=1 midf=1000 comp=50 cmod=5 pdiv=2 pdepth=45" },
            { "SEK", "sdrive=28 smix=50 eqhp=30 low=2 lowf=80 mid=2.5 midf=1300 high=2 comp=56 cmod=1" },
            { "SEK", "stype=1 sdrive=40 smix=60 eqhp=28 low=2 lowf=80 eqlp=2600 high=-3 comp=46 cmod=7" },
            { "SEKC", "stype=1 sdrive=26 smix=45 eqhp=30 low=1.5 lowf=80 mid=1 midf=900 comp=42 cmod=2 cmode=2 cmix=24" },
            { "EK", "eqhp=32 low=2 lowf=80 mid=1.5 midf=800 comp=50 cmod=2" },
            { "EKS", "eqhp=32 low=2 lowf=80 mid=2 midf=800 comp=52 cmod=3 sdrive=16 smix=35" },
            { "EK", "eqhp=30 low=1 lowf=85 eqlp=4000 high=-2 comp=28 cmod=7" } },
        { // Sintetizador
            { "SECDR", "sdrive=14 smix=30 eqhp=130 mid=1 midf=2500 high=3 cmode=1 cmix=26 sync=3 dfb=24 dlevel=20 ping=1 rtype=1 rmix=18 decay=1.8 lowcut=280" },
            { "SEDR", "sdrive=20 smix=40 eqhp=180 mid=2 midf=2200 high=3 sync=3 dfb=30 dlevel=26 ping=1 dduck=35 rtype=1 rmix=18 decay=1.7 lowcut=320" },
            { "SECDR", "stype=1 sdrive=26 smix=50 eqhp=180 high=-1 cmix=30 sync=2 dfb=34 dlevel=28 dtone=30 rtype=1 rmix=30 decay=3 lowcut=300 highcut=7000" },
            { "SER", "stype=1 sdrive=34 smix=55 eqhp=150 eqlp=8000 mid=1 rtype=2 rmix=12 decay=1 lowcut=250" },
            { "SECR", "sdrive=16 smix=35 eqhp=120 high=1.5 cmode=3 cmix=36 rtype=1 rmix=24 decay=2.2 warmth=55 lowcut=250" },
            { "ECR", "eqhp=120 high=1.5 cmode=1 cmix=34 rtype=4 rmix=32 decay=4 lowcut=280 warmth=50" },
            { "XEDR", "xtype=0 xdrive=30 xmix=40 eqhp=130 mid=2 midf=1800 high=1.5 sync=4 dfb=18 dlevel=16 rtype=2 rmix=14 decay=1.2 lowcut=250" },
            { "XER", "xtype=2 xdrive=40 xmix=40 eqhp=160 mid=1.5 midf=2000 high=2 rtype=4 rmix=24 decay=3 lowcut=320" },
            { "SECPDR", "sdrive=24 smix=45 eqhp=180 mid=1.5 midf=2800 high=4 cmode=1 cmix=30 pdiv=2 pdepth=50 sync=3 dfb=38 dlevel=30 ping=1 rtype=1 rmix=28 decay=3 lowcut=320" },
            { "SEPDR", "sdrive=20 smix=40 eqhp=200 mid=1.5 midf=2200 high=2.5 pdiv=2 pdepth=40 sync=4 dfb=24 dlevel=20 rtype=1 rmix=16 decay=1.4 lowcut=350" },
            { "SEHR", "sdrive=24 smix=45 eqhp=160 mid=2.5 midf=2000 high=2.5 htype=1 hmix=40 rtype=1 rmix=12 decay=1.2 lowcut=300" },
            { "SECR", "stype=1 sdrive=38 smix=60 eqhp=130 eqlp=5000 high=-2 cmix=34 crate=0.4 rtype=2 rmix=22 decay=1.6 highcut=5000 lowcut=250" },
            { "SECDR", "stype=1 sdrive=26 smix=45 eqhp=130 high=1 cmode=5 cmix=36 sync=0 dtime=160 dfb=28 dlevel=26 dtone=35 rtype=5 rmix=24 decay=2.4 lowcut=260" },
            { "EDR", "eqhp=180 mid=2 midf=2500 high=3 sync=4 dfb=18 dlevel=18 rtype=0 rmix=18 decay=1.7 lowcut=300" },
            { "ER", "eqhp=150 mid=2.5 midf=2000 high=2 rtype=0 rmix=14 decay=1.4 lowcut=280" },
            { "SER", "stype=5 sdrive=14 smix=35 eqhp=110 high=-1 rtype=3 rmix=16 decay=1.5 warmth=60 lowcut=220" } },
        { // Teclado: piano electrico, organo
            { "SECR", "sdrive=12 smix=30 eqhp=90 mid=1 midf=2500 high=2.5 cmode=1 cmix=24 rtype=1 rmix=14 decay=1.5 lowcut=260" },
            { "SEKDR", "sdrive=16 smix=35 eqhp=150 mid=1.5 midf=2200 high=2 comp=44 cmod=1 sync=3 dfb=24 dlevel=20 rtype=1 rmix=16 decay=1.5 lowcut=300" },
            { "SECDR", "stype=1 sdrive=24 smix=50 eqhp=150 high=-1.5 cmix=28 sync=2 dfb=28 dlevel=22 dtone=30 rtype=1 rmix=26 decay=2.4 lowcut=300 highcut=6500" },
            { "SEKR", "stype=1 sdrive=36 smix=55 eqhp=120 eqlp=7000 mid=1 comp=48 cmod=7 rtype=2 rmix=10 decay=0.9 lowcut=240" },
            { "SEVCR", "stype=5 sdrive=18 smix=40 eqhp=80 high=2 vpan=100 vdepth=30 vrate=2.4 cmode=2 cmix=26 rtype=1 rmix=18 decay=1.9 lowcut=220" },
            { "ECR", "eqhp=80 mid=0.5 high=2 cmode=1 cmix=28 rtype=0 rmix=26 decay=2.8 lowcut=220" },
            { "SOEKR", "stype=7 sdrive=34 smix=60 otype=5 odrive=18 omix=60 odry=30 eqhp=100 mid=2 midf=1500 high=1 comp=46 cmod=1 rtype=2 rmix=12 decay=1 lowcut=220" },
            { "SOER", "stype=7 sdrive=46 smix=70 otype=5 odrive=26 omix=80 odry=15 eqhp=130 mid=1.5 midf=1800 rtype=4 rmix=18 decay=2.4 lowcut=300" },
            { "SECDR", "sdrive=18 smix=40 eqhp=160 mid=1.5 midf=2800 high=3.5 cmode=1 cmix=28 sync=3 dfb=32 dlevel=26 ping=1 rtype=1 rmix=24 decay=2.4 lowcut=300" },
            { "SEKR", "sdrive=22 smix=45 eqhp=180 mid=2 midf=2000 high=2.5 comp=54 cmod=5 rtype=1 rmix=14 decay=1.2 lowcut=320" },
            { "SEHKR", "stype=5 sdrive=26 smix=50 eqhp=130 mid=2 midf=1800 high=2.5 htype=2 hmix=50 hrate=0.5 comp=52 cmod=1 rtype=2 rmix=9 decay=0.8 lowcut=240" },
            { "SEVR", "stype=1 sdrive=36 smix=60 eqhp=110 eqlp=4800 high=-2 vdepth=28 vrate=3 rtype=2 rmix=18 decay=1.3 highcut=5000 lowcut=240" },
            { "SECDR", "stype=5 sdrive=28 smix=50 eqhp=100 high=1 cmode=5 cmix=30 sync=0 dtime=140 dfb=18 dlevel=18 dtone=40 rtype=5 rmix=20 decay=1.8 lowcut=230" },
            { "EKR", "eqhp=130 mid=2.5 midf=2500 high=2.5 comp=46 cmod=2 rtype=0 rmix=16 decay=1.5 lowcut=260" },
            { "EKR", "eqhp=120 mid=2.5 midf=2000 high=2 comp=48 cmod=3 rtype=0 rmix=13 decay=1.3 lowcut=250" },
            { "SEVR", "stype=5 sdrive=16 smix=38 eqhp=65 high=-1 vpan=100 vdepth=22 vrate=2.8 rtype=3 rmix=13 decay=1.3 warmth=60 lowcut=200" } },
        { // Piano
            { "EKR", "eqhp=60 low=-1 lowf=250 mid=1.5 midf=3000 high=3.5 comp=44 cmod=1 rtype=1 rmix=14 decay=1.6 lowcut=250" },
            { "EKDR", "eqhp=140 low=-2 lowf=280 mid=2 midf=2800 high=3 comp=50 cmod=1 sync=3 dfb=24 dlevel=18 rtype=1 rmix=16 decay=1.7 lowcut=300" },
            { "EKSDR", "eqhp=140 low=-2 lowf=280 high=-2 comp=46 cmod=1 stype=1 sdrive=22 smix=45 sync=2 dfb=28 dlevel=20 dtone=30 rtype=4 rmix=26 decay=3 lowcut=300 highcut=6000" },
            { "EKSR", "eqhp=110 low=-1 lowf=280 mid=1 midf=1800 eqlp=8000 comp=52 cmod=7 stype=1 sdrive=32 smix=50 rtype=2 rmix=10 decay=0.9 lowcut=240" },
            { "EKR", "eqhp=70 low=-1 lowf=250 mid=0.5 high=2 comp=38 cmod=2 rtype=1 rmix=20 decay=2.1 warmth=55 lowcut=230" },
            { "EKR", "eqhp=45 low=-0.5 lowf=250 mid=0.5 midf=3000 high=2.5 comp=26 cmod=2 rtype=0 rmix=28 decay=3 size=52 lowcut=200" },
            { "EKSR", "eqhp=80 low=-1.5 lowf=250 mid=2.5 midf=2500 high=3 comp=56 cmod=1 sdrive=18 smix=35 rtype=2 rmix=13 decay=1.1 lowcut=230" },
            { "EKR", "eqhp=70 low=-1 lowf=250 mid=1.5 midf=2800 high=3 comp=42 cmod=3 rtype=4 rmix=26 decay=3.6 lowcut=280" },
            { "EKDR", "eqhp=150 low=-2.5 lowf=280 mid=2 midf=3000 high=4 comp=54 cmod=5 sync=3 dfb=30 dlevel=24 ping=1 rtype=1 rmix=24 decay=2.6 lowcut=300" },
            { "EKSR", "eqhp=170 low=-2 lowf=280 mid=2.5 midf=2200 high=3 comp=60 cmod=5 sdrive=18 smix=35 rtype=1 rmix=12 decay=1.1 lowcut=320" },
            { "EKSR", "eqhp=120 low=-2 lowf=260 mid=2.5 midf=2400 high=2.5 comp=54 cmod=1 sdrive=18 smix=35 rtype=2 rmix=9 decay=0.8 lowcut=250" },
            { "EKSWR", "eqhp=110 eqlp=4500 low=-1 high=-3 comp=44 cmod=7 stype=1 sdrive=36 smix=60 wdepth=16 rtype=2 rmix=18 decay=1.3 highcut=5000 lowcut=230" },
            { "EKSR", "eqhp=80 low=-1 lowf=250 mid=1 midf=1800 high=0.5 comp=40 cmod=2 stype=1 sdrive=22 smix=40 rtype=5 rmix=16 decay=1.7 lowcut=230" },
            { "EKR", "eqhp=100 low=-2 lowf=260 mid=3 midf=2800 high=3.5 comp=52 cmod=1 rtype=0 rmix=13 decay=1.3 lowcut=260" },
            { "EKR", "eqhp=90 low=-1.5 lowf=260 mid=2.5 midf=2400 high=2.5 comp=48 cmod=3 rtype=0 rmix=13 decay=1.3 lowcut=250" },
            { "EKR", "eqhp=40 low=-0.5 lowf=250 mid=0.5 midf=2500 high=0.5 comp=20 cmod=7 rtype=3 rmix=13 decay=1.4 warmth=55 lowcut=190" } },
    };
    return l[f - 1][g];
}

// Volumen de salida de cada sonido, en dB, para que ponerlo no suba ni baje lo grabado. Filas: voz de hombre, voz de mujer y el resto en orden
inline float compensar (int f, int g, bool mujer)
{
    static const float l[kFuentes][kGeneros] {
        { -0.5f, -1.0f, -1.0f, -1.0f, -3.0f, -2.5f, -0.5f, -0.5f, 0.0f, -6.0f, -1.0f, -3.0f, -3.0f, -4.0f, -5.0f, -2.0f },
        { -1.0f, -1.5f, -1.0f, -1.5f, -4.0f, -3.5f, -2.0f, -1.0f, -0.5f, -6.5f, -2.5f, -3.0f, -3.0f, -4.0f, -4.5f, -2.5f },
        { -6.0f, -5.5f, -4.0f, -5.0f, -6.0f, -9.0f, -8.0f, -7.0f, -3.0f, -4.5f, -5.0f, -3.5f, -6.0f, -7.5f, -8.5f, -3.5f },
        { -0.5f, 1.0f, 1.5f, -2.0f, -2.5f, -1.5f, 0.0f, -2.5f, -4.0f, -4.0f, 0.5f, -2.0f, -2.5f, 1.0f, -3.0f, -1.5f },
        { -2.5f, -7.5f, -3.0f, -4.5f, -5.5f, -5.5f, 4.0f, -2.0f, -7.5f, -7.5f, -1.5f, -4.5f, -3.5f, -5.5f, -5.5f, -3.0f },
        { -7.5f, -8.0f, -2.0f, -5.5f, -5.5f, -5.0f, -2.0f, -3.5f, -5.5f, -6.0f, -2.5f, -5.5f, -6.0f, -5.5f, -5.5f, -3.5f },
        { 0.0f, -1.0f, -2.0f, -1.5f, 0.0f, 1.5f, -2.0f, -2.0f, 2.5f, 1.0f, 0.5f, 0.0f, -2.0f, 0.0f, -0.5f, -0.5f },
        { -1.0f, -2.5f, -1.5f, -5.0f, 0.5f, 0.5f, -4.0f, -5.0f, -1.5f, -8.0f, -1.5f, 0.0f, 0.0f, -4.5f, -4.5f, 1.0f },
        { -2.5f, -1.5f, -2.0f, -4.0f, -5.0f, -2.0f, -2.0f, -3.5f, -7.5f, -7.0f, -1.5f, -4.0f, -4.5f, -1.0f, -4.0f, -2.5f } };
    return l[f == fVoz ? (mujer ? 1 : 0) : f][g];
}

struct Receta { std::string activos, orden, valores; float volumen = 0; };
inline Receta receta (int f, int g, bool mujer)
{
    Receta r { cadena (f, g).activos, fuente (f).orden, cadena (f, g).valores, compensar (f, g, mujer) };
    // La voz grave junta barro mas abajo y sus eses tambien caen mas abajo que las de una voz aguda
    if (f == fVoz) r.valores = std::string (mujer ? "eqhp=125 eqhps=2 low=-1.5 lowf=330 midf=4300 highf=11500 esshz=7200 essthr=-13 essamt=9 " : "eqhp=80 eqhps=2 low=-2.5 lowf=230 midf=3100 highf=9500 esshz=5600 essthr=-13 essamt=8 ") + r.valores;
    return r;
}
}

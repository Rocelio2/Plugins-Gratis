// DeepFilterNet3 para Hermes: entran y salen trozos de 480 muestras a 48 kHz, un canal detras de otro.
use df::tract::{DfParams, DfTract, RuntimeParams};
use ndarray::{ArrayView2, ArrayViewMut2};
use std::panic::{catch_unwind, AssertUnwindSafe};

const TROZO: usize = 480;

pub struct Ia {
    red: DfTract,
    canales: usize,
    callados: u32,
    azar: u32,
    entra: Vec<f32>,
}

/// Nulo si no se pudo crear.
#[no_mangle]
pub extern "C" fn hermes_ia_crear(canales: u32) -> *mut Ia {
    catch_unwind(|| {
        let canales = canales as usize;
        // Sin umbrales: si se salta pasos cuando la voz suena limpia, su memoria se descoloca y se come trozos de voz.
        let ajustes = RuntimeParams::default_with_ch(canales).with_thresholds(-1e3, 1e3, 1e3);
        let red = DfTract::new(DfParams::default(), &ajustes).ok()?;
        if red.hop_size != TROZO || red.sr != 48000 {
            return None;
        }
        Some(Box::into_raw(Box::new(Ia { red, canales, callados: 0, azar: 1, entra: vec![0.; TROZO * canales] })))
    })
    .ok()
    .flatten()
    .unwrap_or(std::ptr::null_mut())
}

/// # Safety
/// `ia` viene de `hermes_ia_crear`; `entra` y `sale` tienen 480 muestras por canal.
#[no_mangle]
pub unsafe extern "C" fn hermes_ia_pasar(ia: *mut Ia, entra: *const f32, sale: *mut f32) -> bool {
    let ia = &mut *ia;
    let n = TROZO * ia.canales;
    let sale = std::slice::from_raw_parts_mut(sale, n);
    ia.entra.copy_from_slice(std::slice::from_raw_parts(entra, n));
    // La red se salta los trozos casi mudos sin avanzar y lo que venia detras saldria descolocado.
    // Un siseo a -69 dB en los primeros la mantiene en marcha hasta que se vacia.
    let fuerza = ia.entra.iter().map(|x| x * x).sum::<f32>() / n as f32;
    ia.callados = if fuerza < 1.2e-7 { ia.callados.saturating_add(1) } else { 0 };
    if ia.callados > 0 && ia.callados <= 8 {
        for x in ia.entra.iter_mut() {
            ia.azar = ia.azar.wrapping_mul(1664525).wrapping_add(1013904223);
            *x = if ia.azar >> 31 == 0 { 3.6e-4 } else { -3.6e-4 };
        }
    } else if ia.callados > 8 {
        sale.fill(0.);
        return true;
    }
    catch_unwind(AssertUnwindSafe(|| {
        let e = ArrayView2::from_shape((ia.canales, TROZO), &ia.entra).unwrap();
        let s = ArrayViewMut2::from_shape((ia.canales, TROZO), sale).unwrap();
        ia.red.process(e, s).is_ok()
    }))
    .unwrap_or(false)
}

/// # Safety
/// `ia` viene de `hermes_ia_crear` y no se vuelve a usar.
#[no_mangle]
pub unsafe extern "C" fn hermes_ia_soltar(ia: *mut Ia) {
    if !ia.is_null() {
        let _ = catch_unwind(AssertUnwindSafe(|| drop(Box::from_raw(ia))));
    }
}

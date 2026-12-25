#pragma once
#include "Modelo.h"
#include <set>

namespace olimpo
{
inline String nombreNota (int n) { static const char* t[] { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" }; return t[((n % 12) + 12) % 12]; }
inline String notaConOctava (int n) { return nombreNota (n) + String (n / 12 - 2); }

struct Progresion { const char* nombre; const char* grados; const char* nota; }; // grados separados por espacios; 7 detras = con septima
struct Escala
{
    const char* nombre; const char* grupo; std::vector<int> pasos; const char* armonia; // de que escala salen sus acordes
    const char* caracter; const char* uso; const char* color; const char* evita; const char* generos; std::vector<Progresion> prog;
};

inline const std::vector<Escala>& escalas()
{
    static const std::vector<Escala> l {
    { "Mayor", "Básicas", { 0,2,4,5,7,9,11 }, "Mayor", "Alegre, clara y estable. Es la referencia con la que se comparan todas las demás.",
      "Úsala cuando la canción deba sentirse abierta, optimista o heroica. Las notas 1, 3 y 5 son puntos de descanso: termina ahí las frases. Las notas 2, 4, 6 y 7 son de paso y piden moverse. Para una melodía fácil de recordar, avanza por notas vecinas y guarda un solo salto grande para el momento importante.",
      "La 7 está a un semitono de la raíz y tira hacia ella: ponla justo antes de volver a casa.", "La 4 sostenida sobre el acorde I choca con su 3. Úsala de paso o resuélvela bajando a la 3.", "Pop, rock, house, gospel, country, infantil, cine",
      { { "Pop universal", "1 5 6 4", "La más usada del pop. Funciona en estrofa y en estribillo." }, { "Años 50", "1 6 4 5", "Dulce y nostálgica." }, { "Jazz básico", "2:7 5:7 1:7", "Tensión y descanso completos. Sirve para cerrar cualquier sección." }, { "Emotiva", "4 1 5 6", "Empieza lejos de casa: ideal para un estribillo que levanta." }, { "Canon", "1 5 6 3 4 1 4 5", "Larga y ceremonial, con un bajo que baja casi por pasos." } } },
    { "Menor natural", "Básicas", { 0,2,3,5,7,8,10 }, "Menor natural", "Triste, seria o íntima, sin llegar a ser dramática.",
      "Es la menor de partida para casi toda la música moderna. Apóyate en 1, b3 y 5. La b6 da el suspiro melancólico y la b7 suena suave porque no obliga a volver a la raíz: por eso sirve para bucles que giran sin fin.",
      "La b6 bajando a la 5 es el gesto más triste de la escala.", "Si el final te suena flojo, cambia a la menor armónica solo en el acorde V.", "Reguetón, trap, pop, rock, techno, lo-fi, EDM",
      { { "Himno menor", "1 6 3 7", "La versión oscura del pop universal." }, { "Descenso", "1 7 6 7", "Movimiento de rock y electrónica: fuerte y sencillo." }, { "Reguetón", "1 6 7 1", "Vuelta corta, deja mucho sitio a la voz." }, { "Melancólica", "1 4 6 5", "El iv suaviza y el v menor deja la frase abierta." }, { "Trance", "6 7 1 1", "Sube hacia la raíz y se queda: perfecta para un drop." } } },
    { "Menor armónica", "Básicas", { 0,2,3,5,7,8,11 }, "Menor armónica", "Dramática, clásica, con un punto oriental.",
      "Es la menor natural con la 7 subida. Existe para que el acorde V sea mayor y empuje con fuerza hacia la raíz. Úsala en finales de frase, puentes tensos y solos con carácter.",
      "El salto de b6 a 7 es su firma: enséñalo entero si quieres sonar exótico.", "Si toda la melodía usa ese salto, cansa. Combínala con la menor natural en los tramos tranquilos.", "Clásica, metal, tango, flamenco, balcánica, trap oscuro",
      { { "Cadencia clásica", "1 4 5:7 1", "La forma más firme de cerrar en menor." }, { "Drama", "1 6 4 5:7", "Crece hasta un V que exige volver." }, { "Jazz menor", "2:7 5:7 1", "El ii-V-i, base del jazz en menor." } } },
    { "Menor melódica", "Básicas", { 0,2,3,5,7,9,11 }, "Menor melódica", "Menor, pero elegante y luminosa por arriba.",
      "Sube la 6 y la 7 para que la melodía llegue a la raíz sin el salto raro de la armónica. En la música clásica se usa al subir y se vuelve a la natural al bajar. En jazz se usa igual en los dos sentidos.",
      "La 6 mayor sobre un acorde menor: sofisticada, de cine negro.", "Necesita acordes que la acompañen. Sobre un bucle menor de pop la 6 mayor puede parecer un error.", "Jazz, bossa nova, cine, neo soul",
      { { "Cine negro", "1 4:7 1 5:7", "Un IV mayor dentro de un tono menor." }, { "Paseo", "1 2 5:7 1", "Fluida, buena para líneas de bajo que caminan." } } },
    { "Pentatónica mayor", "Pentatónicas y blues", { 0,2,4,7,9 }, "Mayor", "Abierta, amable. Es casi imposible fallar una nota.",
      "Es la mayor sin las dos notas que chocan. Úsala para melodías pegadizas, solos rápidos y para improvisar sin miedo: cualquier nota encaja con casi todos los acordes del tono.",
      "La 6 y la 2 dan el aire campestre y soul.", "Sin semitonos no hay mucha tensión: si suena plana, añade la 4 o la 7 de paso.", "Country, pop, soul, folk, música asiática",
      { { "Soul feliz", "1 6 2 5", "Rueda clásica, se repite sin cansar." }, { "Campo", "1 4 1 5", "Directa, para melodías que se cantan." } } },
    { "Pentatónica menor", "Pentatónicas y blues", { 0,3,5,7,10 }, "Menor natural", "Directa, con fuerza y algo de calle.",
      "Es la escala más útil para riffs, bajos y solos. Repite un dibujo corto de 3 o 4 notas y cambia solo el final. En el funk, juega con la raíz, la b7 y la octava.",
      "De b7 a raíz: el movimiento que hace que un bajo camine.", "Subir y bajar la escala entera suena a ejercicio. Deja silencios.", "Rock, blues, funk, hip hop, trap, metal",
      { { "Riff", "1 7 4 1", "Deja espacio a un bajo protagonista." }, { "Rock menor", "1 3 7 4", "Empuja hacia delante sin descanso." } } },
    { "Blues", "Pentatónicas y blues", { 0,3,5,6,7,10 }, "Menor natural", "Áspera y expresiva.",
      "Es la pentatónica menor más la nota blue (b5). Esa nota no es para quedarse: resbala desde la 4 o hacia la 5. Funciona incluso encima de acordes mayores con séptima; ese roce es el sonido del blues.",
      "La b5 breve, con prisa por llegar a la 5.", "Mantener la b5 larga sobre un acorde estable.", "Blues, rock, funk, jazz, R&B",
      { { "Vuelta menor", "1 1 4 1 5 4 1 5", "Ocho compases con sabor a blues menor." }, { "Groove", "1 4 1 7", "Para tocar encima sin parar." } } },
    { "Blues mayor", "Pentatónicas y blues", { 0,2,3,4,7,9 }, "Mayor", "Sonriente y pícara.",
      "Pentatónica mayor con la b3 de paso hacia la 3. Perfecta para pianos de gospel, metales de funk y solos alegres con algo de barro.",
      "b3 resbalando a 3: un gesto que suena a gospel al instante.", "Descansar en la b3 sobre el acorde I.", "Gospel, country, funk, rock and roll",
      { { "Gospel", "1 4 1 5", "Llena los huecos con respuestas cortas." }, { "Rueda", "1 6 2 5", "Para solos juguetones." } } },
    { "Dórica", "Modos", { 0,2,3,5,7,9,10 }, "Dórica", "Menor con luz: tranquila, con swing.",
      "Es la menor natural con la 6 subida. Ideal para grooves largos sobre uno o dos acordes. Alterna i con IV mayor y ya tienes funk o deep house. Haz que la 6 se oiga: es lo que la distingue.",
      "La 6 mayor, sobre todo encima del acorde IV.", "Usar b6 en el acompañamiento: borra el color dórico.", "Funk, deep house, jazz, soul, lo-fi",
      { { "Funk eterno", "1 4:7", "Dos acordes y todo el groove del mundo." }, { "Deep house", "1:7 2:7", "Acordes con séptima que respiran." }, { "Soul", "1 3 4 1", "Menor que no se pone triste." } } },
    { "Frigia", "Modos", { 0,1,3,5,7,8,10 }, "Frigia", "Oscura, tensa, amenazante.",
      "La b2, a un semitono de la raíz, crea peligro inmediato. Úsala en riffs graves e insistentes. Con poco basta: raíz, b2 y b3.",
      "b2 cayendo en la raíz.", "Muchos acordes: funciona mejor casi sin moverse de la raíz.", "Trap, drill, metal, techno, flamenco",
      { { "Amenaza", "1 2 1 2", "El bII es su acorde estrella." }, { "Caída", "4 3 2 1", "Descenso con aire andaluz." } } },
    { "Lidia", "Modos", { 0,2,4,6,7,9,11 }, "Lidia", "Flotante, mágica, de asombro.",
      "Es la mayor con la 4 subida, así que desaparece la nota que chocaba. Da sensación de volar o descubrir algo. Mantén un bajo fijo en la raíz y mueve los acordes encima.",
      "La #4 sobre el acorde I.", "Un V-I muy marcado: devuelve el oído a la mayor normal.", "Cine, videojuegos, ambient, synthwave, dream pop",
      { { "Asombro", "1 2 1 2", "I y II mayores: el sonido del cielo." }, { "Viaje", "1 2 6 1", "Mantén el mismo bajo todo el rato." } } },
    { "Mixolidia", "Modos", { 0,2,4,5,7,9,10 }, "Mixolidia", "Alegre pero terrenal, con actitud.",
      "Es la mayor con la 7 bajada. No tira hacia casa, por eso sirve para bucles festivos y para tocar sobre un acorde con séptima sin resolverlo.",
      "La b7, en el bajo o en la melodía.", "La 7 mayor: suena a nota equivocada en este contexto.", "Funk, rock clásico, blues, música celta, afrobeat",
      { { "Rock clásico", "1 7 4 1", "Tres acordes mayores con mucha pegada." }, { "Funk", "1:7 4", "Un solo acorde con séptima puede llenar toda la parte." } } },
    { "Locria", "Modos", { 0,1,3,5,6,8,10 }, "Locria", "Inestable, enferma, sin suelo.",
      "Su quinta está bajada, así que ni el acorde de raíz descansa. Úsala a ratos, para tensión pura o riffs extremos.",
      "La b5 insistente contra la raíz.", "Pretender que una canción entera descanse aquí.", "Metal extremo, terror, experimental",
      { { "Tensión", "1 2 1 5", "Mejor corta y como transición." } } },
    { "Frigia dominante", "Del mundo", { 0,1,4,5,7,8,10 }, "Frigia dominante", "Pasional, española y oriental a la vez.",
      "Quinto modo de la menor armónica: b2 con 3 mayor. Brilla sobre un acorde mayor fijo. El hueco de b2 a 3 es lo que la hace reconocible.",
      "El giro 3, b2, 1.", "Mezclarla con acordes del tono mayor normal.", "Flamenco, metal, árabe, psytrance, trap",
      { { "Andaluza", "4 3 2 1", "Descenso que termina en acorde mayor." }, { "Danza", "1 2 1 7", "Para bases de percusión marcadas." } } },
    { "Doble armónica", "Del mundo", { 0,1,4,5,7,8,11 }, "Doble armónica", "Muy exótica, solemne.",
      "Tiene dos saltos de tono y medio. Sirve para melodías principales con personalidad sobre un bajo fijo. Adórnala con notas rápidas vecinas.",
      "1, b2, 3: tres notas y ya se reconoce.", "Llenarla de acordes: con una nota de bajo sostenida gana mucho.", "Árabe, balcánica, surf rock, cine de aventuras",
      { { "Misterio", "1 2 1", "Dos acordes mayores a un semitono." } } },
    { "Húngara menor", "Del mundo", { 0,2,3,6,7,8,11 }, "Húngara menor", "Gitana, teatral y tensa.",
      "Menor armónica con la 4 subida. Muy expresiva para violines, plomos y melodías de villano.",
      "b3, #4, 5 seguidas.", "Acompañarla con un iv menor normal: la #4 chocará.", "Centroeuropea, metal, cine de terror y vampiros",
      { { "Villano", "1 5:7 1 6", "Marcha oscura." } } },
    { "Japonesa hirajoshi", "Del mundo", { 0,2,3,7,8 }, "Menor natural", "Delicada, melancólica y espaciosa.",
      "Cinco notas con saltos grandes. Toca pocas notas y deja que resuenen. Queda muy bien en campanas, cuerdas pulsadas y plomos suaves.",
      "El semitono 2-b3 y el semitono 5-b6.", "Tocar rápido y sin silencios.", "Tradicional japonesa, lo-fi, ambient, trap melódico",
      { { "Jardín", "1 6 1 5", "Acordes largos y pocos golpes." } } },
    { "Japonesa in sen", "Del mundo", { 0,1,5,7,10 }, "Frigia", "Misteriosa, casi inmóvil.",
      "No tiene tercera, por eso no es alegre ni triste. Perfecta para introducciones y paisajes sobre una nota grave.",
      "La b2 suave, como una sombra.", "Forzarla sobre acordes mayores.", "Ambient, cine, meditación",
      { { "Niebla", "1 2 1", "Notas largas con mucha reverb." } } },
    { "Bebop dominante", "Color y jazz", { 0,2,4,5,7,9,10,11 }, "Mixolidia", "Fluida, conversadora.",
      "Añade una nota de paso para que, tocando en corcheas, las notas del acorde caigan siempre en los tiempos fuertes. Úsala bajando desde la raíz.",
      "Las dos séptimas seguidas, de paso.", "Parar la frase en la 7 mayor.", "Jazz, swing, funk",
      { { "Vuelta", "2:7 5:7 1", "Donde más luce es sobre el V." } } },
    { "Tonos enteros", "Color y jazz", { 0,2,4,6,8,10 }, "Tonos enteros", "De sueño, sin dirección.",
      "Todas las distancias son iguales, así que nada pesa más que lo demás. Úsala un momento: transiciones, recuerdos, efectos de caída.",
      "Subidas rápidas de arpa o campana.", "Una sección larga: el oído se pierde.", "Cine, impresionismo, jazz",
      { { "Sueño", "1 2 3 4", "Acordes aumentados que suben por tonos." } } },
    { "Disminuida", "Color y jazz", { 0,2,3,5,6,8,9,11 }, "Disminuida", "Suspense mecánico.",
      "Alterna tono y semitono. Los dibujos se repiten cada tres semitonos: mueve cualquier idea +3 y sigue encajando. Úsala sobre acordes disminuidos.",
      "Repetir una frase subiendo de 3 en 3 semitonos.", "Usarla sobre acordes tranquilos.", "Jazz, terror, metal, música clásica moderna",
      { { "Escalera", "1 3 5 7", "Cuatro disminuidos seguidos, tensión creciente." } } },
    { "Cromática", "Color y jazz", { 0,1,2,3,4,5,6,7,8,9,10,11 }, "Mayor", "Todas las notas: libre, sin color propio.",
      "No se usa como tono sino como pegamento: rellena huecos entre notas de otra escala. Una nota cromática suena bien si dura poco y llega a una buena.",
      "Llegar a una nota importante desde un semitono por debajo.", "Caer en notas al azar en los tiempos fuertes.", "Transiciones, bajos de jazz, efectos",
      { { "Libre", "1 5 6 4", "Acordes mayores normales; el cromatismo va en la melodía." } } },
    };
    return l;
}
inline const Escala& escala (int i) { return escalas()[(size_t) juce::jlimit (0, (int) escalas().size() - 1, i)]; }
inline const Escala& armoniaDe (const Escala& e) { for (auto& x : escalas()) if (tx (x.nombre) == tx (e.armonia)) return x; return escalas()[0]; }
inline bool enEscala (int nota, int raiz, const Escala& e) { const int p = ((nota - raiz) % 12 + 12) % 12; for (int x : e.pasos) if (x == p) return true; return false; }
inline int ajustarAEscala (int nota, int raiz, const Escala& e) { for (int d = 0; d < 7; ++d) { if (nota - d >= 0 && enEscala (nota - d, raiz, e)) return nota - d; if (nota + d < 128 && enEscala (nota + d, raiz, e)) return nota + d; } return nota; }

struct Acorde { const char* nombre; const char* simbolo; const char* grupo; std::vector<int> notas; const char* suena; const char* uso; const char* consejo; };
inline const std::vector<Acorde>& acordes()
{
    static const std::vector<Acorde> l {
    { "Quinta", "5", "Básicos", { 0,7 }, "Neutro y potente: ni alegre ni triste.", "Con distorsión, donde los acordes completos se embarran. También para doblar un bajo.", "Añade la octava para darle más cuerpo." },
    { "Mayor", "", "Básicos", { 0,4,7 }, "Estable y luminoso.", "Es el punto de llegada por excelencia. Sirve en cualquier estilo.", "Si suena infantil, abre las notas: pon la 3 una octava más arriba." },
    { "Menor", "m", "Básicos", { 0,3,7 }, "Estable y sombrío.", "Base de casi toda la música urbana y electrónica.", "En graves suena turbio: tócalo de Do3 hacia arriba." },
    { "Disminuido", "dim", "Básicos", { 0,3,6 }, "Tenso, incómodo.", "De paso entre dos acordes separados por un tono.", "Resuélvelo subiendo un semitono." },
    { "Aumentado", "aug", "Básicos", { 0,4,8 }, "Suspendido, extraño.", "Entre un acorde mayor y el siguiente, para dar impulso.", "Mueve solo la quinta: 5, #5, 6. La línea se canta sola." },
    { "Suspendido 2", "sus2", "Suspendidos y añadidos", { 0,2,7 }, "Abierto, moderno.", "Sustituye a mayores y menores cuando no quieras definir el ánimo.", "Muy bueno para capas largas y arpegios." },
    { "Suspendido 4", "sus4", "Suspendidos y añadidos", { 0,5,7 }, "Espera algo.", "Justo antes del mismo acorde en mayor.", "Retrasa la resolución uno o dos tiempos y ganarás emoción." },
    { "Séptima suspendida", "7sus4", "Suspendidos y añadidos", { 0,5,7,10 }, "Tensión blanda.", "En lugar del V7 cuando ese suena demasiado clásico.", "Muy usado en house y neo soul." },
    { "Novena añadida", "add9", "Suspendidos y añadidos", { 0,4,7,14 }, "Mayor con brillo.", "Para dar aire a un pop sencillo sin volverlo jazz.", "Pon la 9 arriba del todo." },
    { "Menor con novena añadida", "m add9", "Suspendidos y añadidos", { 0,3,7,14 }, "Triste y bonito.", "Baladas, lo-fi y trap melódico.", "El roce entre 2 y b3 es parte de su encanto." },
    { "Sexta", "6", "Suspendidos y añadidos", { 0,4,7,9 }, "Retro y amable.", "Final de canción swing o bossa.", "Sustituye al mayor con séptima si la melodía está en la raíz." },
    { "Menor sexta", "m6", "Suspendidos y añadidos", { 0,3,7,9 }, "De cine negro.", "Como i en tonos menores elegantes.", "Encaja con la escala dórica y la menor melódica." },
    { "Mayor séptima", "maj7", "Séptimas", { 0,4,7,11 }, "Cálido, soñador.", "Grados I y IV en mayor. Básico en lo-fi, house y bossa.", "Evita la raíz en la melodía: choca con la 7." },
    { "Séptima (dominante)", "7", "Séptimas", { 0,4,7,10 }, "Pide moverse.", "Grado V. En blues y funk también puede ser el acorde de casa.", "Resuelve una quinta por debajo: Sol7 va a Do." },
    { "Menor séptima", "m7", "Séptimas", { 0,3,7,10 }, "Suave, relajado.", "Grados ii, iii y vi. En funk y deep house, un solo m7 basta.", "Muévelo en bloque dos semitonos y tendrás un groove." },
    { "Menor con séptima mayor", "m(maj7)", "Séptimas", { 0,3,7,11 }, "Misterio, espionaje.", "Como color de paso entre menor y menor séptima.", "Baja solo la nota de arriba: 1, 7, b7, 6." },
    { "Semidisminuido", "m7b5", "Séptimas", { 0,3,6,10 }, "Triste y tenso.", "Grado ii en tono menor, antes del V7.", "Es un acorde menor con el bajo una tercera más abajo." },
    { "Disminuido séptima", "dim7", "Séptimas", { 0,3,6,9 }, "Suspense total.", "Lleva a cualquier acorde que esté un semitono por encima.", "Se repite igual cada 3 semitonos: solo existen tres distintos." },
    { "Aumentado séptima", "7#5", "Séptimas", { 0,4,8,10 }, "Dominante exagerado.", "Un V7 que quiere llegar con más fuerza.", "Va muy bien hacia un acorde menor con novena." },
    { "Mayor novena", "maj9", "Extendidos", { 0,4,7,11,14 }, "Lujoso y calmado.", "Neo soul, lo-fi, house elegante.", "Deja la raíz al bajo y toca solo las cuatro de arriba." },
    { "Novena", "9", "Extendidos", { 0,4,7,10,14 }, "Funk puro.", "Golpes cortos de guitarra o teclado.", "Acércate desde un semitono por debajo o por encima." },
    { "Menor novena", "m9", "Extendidos", { 0,3,7,10,14 }, "Nocturno, profundo.", "Deep house, R&B, lo-fi.", "Con la 5 fuera sigue sonando completo y ocupa menos." },
    { "Séptima bemol nueve", "7b9", "Extendidos", { 0,4,7,10,13 }, "Oscuro, urgente.", "V hacia un acorde menor.", "Muy flamenco y muy de tango." },
    { "Séptima sostenida nueve", "7#9", "Extendidos", { 0,4,7,10,15 }, "Mayor y menor a la vez: agresivo.", "Rock psicodélico y funk sobre el acorde de casa.", "Sin la quinta se entiende mejor." },
    { "Menor once", "m11", "Extendidos", { 0,3,7,10,14,17 }, "Amplio, flotante.", "Capas de sintetizador, jazz modal.", "Reparte las notas en dos octavas." },
    { "Mayor nueve con #11", "maj9#11", "Extendidos", { 0,4,7,11,14,18 }, "Mágico, de cine.", "Acorde final o grado IV.", "Trae todo el color de la escala lidia." },
    { "Séptima trece", "13", "Extendidos", { 0,4,10,14,21 }, "Rico, con swing.", "V en jazz, soul y gospel.", "Lo esencial: 3, b7 y 13. Lo demás se puede quitar." },
    { "Menor trece", "m13", "Extendidos", { 0,3,7,10,14,21 }, "Sofisticado, dórico.", "Sobre un groove de un solo acorde.", "La 13 pide la escala dórica, no la menor natural." },
    { "Alterado", "7alt", "Complejos", { 0,4,10,13,15,20 }, "Máxima tensión.", "V7 en jazz moderno, justo antes de resolver.", "Que dure poco: su gracia es cómo descansa después." },
    { "Por cuartas", "4as", "Complejos", { 0,5,10,15 }, "Moderno, sin centro.", "Muévelo en paralelo por la escala.", "Típico del jazz modal y del house de los 90." },
    { "So what", "m11 abierto", "Complejos", { 0,5,10,15,19 }, "Sereno y amplio.", "Alterna dos separados por un tono sobre un bajo dórico.", "Tres cuartas y una tercera: cópialo tal cual en otras alturas." },
    { "Racimo", "cluster", "Complejos", { 0,1,2,5 }, "Choque puro.", "Terror, golpes de efecto, texturas.", "Con volumen bajo y mucha reverb se vuelve una niebla." },
    { "Poliacorde", "II/I", "Complejos", { 0,4,7,14,18,21 }, "Dos acordes mayores a la vez: épico.", "Finales y momentos de revelación en el cine.", "Separa las dos manos al menos media octava." },
    };
    return l;
}
// Nombre corto de unas notas, si es un acorde conocido
inline String simboloDe (std::vector<int> n)
{
    std::set<int> a; for (int x : n) a.insert (((x - n[0]) % 12 + 12) % 12);
    for (auto& c : acordes()) { std::set<int> b; for (int x : c.notas) b.insert (x % 12); if (a == b) return tx (c.simbolo); } return "*";
}
// Acorde de un grado (1..) apilando terceras de la escala
inline std::vector<int> delGrado (const Escala& e, int raiz, int grado, bool septima)
{
    std::vector<int> r; const int n = (int) e.pasos.size(); for (int i = 0; i < (septima ? 4 : 3); ++i) { const int k = grado - 1 + i * 2; r.push_back (raiz + e.pasos[(size_t) (k % n)] + 12 * (k / n)); } return r;
}
inline std::vector<std::vector<int>> acordesDe (const Progresion& p, const Escala& e, int raiz)
{
    std::vector<std::vector<int>> r; const auto& a = armoniaDe (e); for (auto& t : juce::StringArray::fromTokens (p.grados, " ", "")) r.push_back (delGrado (a, raiz, t.getIntValue(), t.contains (":7"))); return r;
}
// Acerca cada acorde al anterior para que las notas se muevan poco
inline std::vector<int> acercar (std::vector<int> n, const std::vector<int>& antes)
{
    if (antes.empty()) return n; auto centro = [] (const std::vector<int>& v) { double s = 0; for (int x : v) s += x; return s / (double) v.size(); }; const double c = centro (antes);
    for (int i = 0; i < 12; ++i) { auto m = n; std::sort (m.begin(), m.end()); if (centro (m) > c) m.back() -= 12; else m.front() += 12; if (std::abs (centro (m) - c) >= std::abs (centro (n) - c)) break; n = m; } std::sort (n.begin(), n.end()); return n;
}

struct Tema { const char* titulo; const char* texto; };
inline const std::vector<Tema>& guia()
{
    static const std::vector<Tema> l {
    { "Qué es una escala", "Una escala es un grupo de notas que suenan bien juntas, elegido entre las doce que existen. La primera es la raíz: la nota que se siente como casa. Al elegir raíz y escala en Olimpo, las notas del grupo se iluminan en el piano roll. Lo que cambia el ánimo no es la raíz sino las distancias entre notas: Do menor y La menor se sienten igual, solo que una suena más aguda. Elige la raíz por comodidad de la voz o por dónde suena mejor el bajo: entre Mi y La los graves tienen mucho peso." },
    { "Cómo elegir la escala", "Piensa primero en la emoción. Alegre y claro: mayor. Serio o triste: menor natural. Con groove: dórica o pentatónica menor. Amenazante: frigia. Mágico: lidia. Festivo con actitud: mixolidia. Dramático: menor armónica. Si dudas, empieza por una pentatónica: casi no se puede fallar. Luego prueba a añadir una nota de la escala completa y escucha qué cambia." },
    { "Qué es un acorde", "Un acorde son tres o más notas a la vez. Se construye saltando de dos en dos por la escala: la 1, la 3 y la 5. La tercera decide si es mayor (4 semitonos) o menor (3). Si sigues saltando aparecen la séptima, la novena, la once y la trece. Cuantas más notas, más color y menos claridad: reparte el trabajo y deja la raíz al bajo." },
    { "Los grados y su trabajo", "Los acordes de un tono se numeran del I al VII. Hay tres trabajos. Reposo: I, vi y iii. Salida: IV y ii, alejan de casa. Tensión: V y vii, quieren volver. Una progresión no es más que un paseo entre esos tres lugares. Reposo, salida, tensión, reposo funciona siempre. Terminar en tensión deja la frase abierta, ideal para el final de una estrofa." },
    { "Cambiar acordes sin saltos", "Un acorde puede tocarse en distinto orden: eso es una inversión. Busca siempre la posición más cercana al acorde anterior y deja quietas las notas que se repiten. Suena más profesional que mover el bloque entero. Las progresiones que inserta Olimpo ya vienen así." },
    { "Hacer una melodía", "Empieza con un ritmo hablado y ponle notas después. En los tiempos fuertes usa notas del acorde que esté sonando; en los débiles, cualquiera de la escala. Repite la idea: igual, igual con otro final, y algo nuevo. Coloca la nota más aguda una sola vez, cerca del final. Y respira: los silencios hacen que se recuerde." },
    { "Hacer un bajo", "La raíz de cada acorde en el primer tiempo es suficiente para empezar. Después añade la octava y la quinta. Para llegar al siguiente acorde usa la nota que esté un semitono o un tono antes. En funk importa más dónde callas que lo que tocas. Haz que el bajo y el kick no peguen exactamente encima todo el rato: o se turnan, o van juntos a propósito." },
    { "Construir la batería", "Kick en los tiempos 1 y 3, caja en 2 y 4: ya hay ritmo. En house, kick en los cuatro. En reguetón la caja va a contratiempo sobre un kick constante. Los hats llevan la velocidad: baja la fuerza de uno de cada dos para que respire. Cambia algo pequeño cada 4 compases y algo grande cada 8. Las subidas terminan justo donde empieza la parte nueva." },
    { "Ordenar una canción", "Una estructura que funciona: intro 8 compases, estrofa 16, subida 8, estribillo 16, estrofa 16, subida 8, estribillo 16, final 8. Piensa en energía: cada parte añade o quita algo. Un truco sencillo es construir primero el estribillo con todo sonando y hacer las demás partes quitando pistas." },
    { "Tensión y sorpresa", "La tensión sale de tres sitios: notas fuera de los acordes, silencios inesperados y repetición. Presta un acorde del modo menor dentro de un tono mayor (el iv menor es el más bonito). Quita el kick un compás antes del estribillo. Sube toda la última repetición uno o dos semitonos. Una sorpresa por sección es suficiente." },
    { "Combinar instrumentos", "Cada instrumento necesita su sitio. En altura: bajo hasta Do2, acordes alrededor de Do3, melodía por encima. En volumen: decide quién manda en cada momento. En los lados: bajo, kick y voz al centro, lo demás repartido. Si juntas dos sintetizadores en la misma pista, dale a uno el ataque y al otro la cola. Con el reparto por notas una sola pista puede tener bajo a la izquierda y piano a la derecha." },
    { "Errores comunes", "Acordes muy graves que se vuelven barro: súbelos una octava. Demasiadas pistas haciendo lo mismo: quita la que menos se eche de menos. Todo al máximo volumen: baja todo y sube solo lo importante. Una escala bien elegida pero una melodía que nunca descansa en 1, 3 o 5. Y el más frecuente: no terminar. Congela las pistas, exporta y pasa a la siguiente canción." },
    };
    return l;
}
}

// Retro Perceptual: sistemas, monitores, teles y ajustes.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ sistemas y ajustes
enum Sys { SYS_SNES = 0, SYS_PC = 1, SYS_PS1 = 2, SYS_N64 = 3, SYS_PS2 = 4, SYS_MD = 5, SYS_NES = 6, SYS_SAT = 7, SYS_GC = 8, SYS_ARC = 9, SYS_DC = 10, SYS_A26 = 11, SYS_PCE = 12, SYS_32X = 13, SYS_C64 = 14, SYS_NAO = 15, SYS_VID = 16, SYS_COUNT };
// Arcade (monitor RGB, sin tele): FinalBurn Neo a 15 kHz y Naomi/Atomiswave a 31 kHz
static bool isArcadeSys(int s) { return s == SYS_ARC || s == SYS_NAO; }
static bool isTV(int s) { return s != SYS_PC; }
struct CoreDef { const wchar_t* dll; const wchar_t* name; const wchar_t* exts; };
static const CoreDef CORES[SYS_COUNT] = {
    { L"snes9x_libretro.dll", L"Super Nintendo", L" sfc smc swc fig " },
    { L"dosbox_pure_libretro.dll", L"PC con DOS", L" zip dosz exe com bat iso ins img ima vhd jrc m3u8 conf " },
    { L"mednafen_psx_libretro.dll", L"PlayStation", L" cue chd pbp toc ccd m3u " },
    { L"parallel_n64_libretro.dll", L"Nintendo 64", L" n64 v64 z64 ndd " },
    { L"pcsx2_libretro.dll", L"PlayStation 2", L" iso chd cso zso gz elf m3u cue " },
    { L"genesis_plus_gx_libretro.dll", L"Mega Drive / Genesis", L" md gen smd bin 68k sgd sms " },
    { L"fceumm_libretro.dll", L"Nintendo (NES)", L" nes fds unf unif " },
    // Saturn y GameCube comparten extensiones con PS1, PS2 y DOS: se reconocen por el contenido del disco (discKind)
    { L"mednafen_saturn_libretro.dll", L"Sega Saturn", L" " },
    { L"dolphin_libretro.dll", L"GameCube", L" gcm gcz rvz ciso dol " },
    // Arcade: el .zip se reconoce por su nombre (lista de FinalBurn Neo); Dreamcast: .gdi y .cdi, o un .cue cuyo
    // disco dice SEGA SEGAKATANA; Atari 2600: .a26, o un .bin de 64 KB o menos
    { L"fbneo_libretro.dll", L"Arcade", L" " },
    { L"flycast_libretro.dll", L"Dreamcast", L" gdi cdi " },
    { L"stella_libretro.dll", L"Atari 2600", L" a26 " },
    { L"mednafen_pce_fast_libretro.dll", L"PC Engine / TurboGrafx-16", L" pce sgx cue chd ccd " },   // los CD, desde su carpeta
    { L"picodrive_libretro.dll", L"Sega 32X", L" 32x " },
    { L"vice_x64sc_libretro.dll", L"Commodore 64", L" d64 t64 prg crt tap g64 d81 " },
    // Naomi y Atomiswave: el .zip se reconoce por su nombre (lista de Flycast)
    { L"flycast_libretro.dll", L"Naomi / Atomiswave", L" " },
    // Ventana de Windows por la tele (compilación 120): no es un núcleo, la captura va dentro del programa (07b_capture)
    { L"", L"Ventana de Windows", L" " },
};
// Consolas de 2D con píxel de 1.5 veces la subportadora (o 1.875 en el modo de 320 de la Mega Drive)
static bool isRetro2D(int s) { return s == SYS_SNES || s == SYS_NES || s == SYS_MD || s == SYS_SAT || s == SYS_A26 || s == SYS_PCE || s == SYS_32X || s == SYS_C64; }   // píxel propio (no llenan 4:3 por definición)
struct Cfg {
    int cable = 0;          // 0 compuesto, 1 S-Video, 2 RGB (en PC siempre RGB: el cable VGA)
    float bwY = 4.2f;       // MHz (en RGB: ancho de banda de cada canal)
    float bwC = 1.3f;       // MHz
    float gamma = 2.4f;
    float focus = 0.25f;    // sigma horizontal del haz, en unidades de separación entre líneas físicas
    float vert = 0.45f;     // suavidad vertical (sigma en líneas físicas)
    int crawl = 1;          // desfase de la subportadora cuadro a cuadro, como en la tele
    int aspect = 0;         // 0: proporción real del sistema; 1: alternativa (4:3 en SNES, píxel cuadrado en PC)
    float peak = 1.0f;      // realce de bordes del televisor en f0, en dB (compuesto y S-Video): +1 dB = centro del control
    float bloom = 0.35f;    // ensanchamiento del haz con el brillo (estimado)
    // Tamaño mínimo del punto a corriente baja, como fracción del de blanco (estimado, D). La ley de 3/8 lo encoge sin
    // límite; los datos de Hitachi (US 5,814,930) muestran que se encoge menos (0.64 entre 100 y 500 µA, contra 0.55).
    float spotMin = 0.35f;
    int comb = 0;           // separador del televisor: 0 filtro de muesca (teles de su época), 1 filtro peine (teles de finales de los 90)
    // Peine adaptable (compilación 127): como el de Raytheon (patente US 5,663,771, 1997), en cada punto compara el color
    // que da el peine con el de un simple paso de banda, en amplitud y en fase; si el del peine es mayor o va en otra fase
    // (la línea vecina tiene otro color), pasa a la muesca. La patente no da umbrales: los de aquí son estimados.
    // Va en el perfil de cada tele (compilación 128): solo se enciende donde está documentado que el peine se adapta.
    int combAd = 0;
    float notch = 0.31f;    // trampa de color en el brillo: medio ancho a -3 dB (MHz); típico de un receptor: ±0.31
    int beam = 0;           // simulación del barrido del haz (claridad en movimiento) con monitores de 120 Hz o más
    float gain = 0.7f;      // brillo con la simulación del haz (menos brillo = menos desenfoque en movimiento)
    int scale = 1;          // resolución interna (PS1): la consola dibuja a X veces la nativa
    int color = 0;          // color del tubo: 0 neutro (tu monitor), 1 tele japonesa D93, 2 norma americana D65, 3 consumo 9300K+27MPCD,
                            // 4 fósforos y blanco medidos de una RCA ColorTrak de 1989 (ver tubeColorMatrix)
    int ilaceTv = 1;        // 480i campo a campo, como la tele (en vez de juntar los dos campos)
    float overscan = 0.0f;  // sobrebarrido de la tele: parte de la imagen que queda fuera del cristal (fracción total)
    int svm = 0;            // modulación de la velocidad del haz (bobina auxiliar de las teles de los 90): bordes más definidos
    // Desplazamiento máximo del haz por la bobina de SVM, en µs de la línea (compilación 125). El único dato documentado
    // es una bobina Thomson: ~1.7 mm/A, ~1.3 A como máximo, ~2.2 mm de desvío (en un tubo de 34" 16:9). Se pasa a µs con
    // el ancho de cada tele: 2.2 mm / (0.8 × pulgadas × 25.4 mm) × 52.6 µs; en 27" da 0.21 µs. Es una estimación (C):
    // cada fabricante usó su propia ganancia. Antes 0.12 µs con un rango de "1 a 3 mm/A × 1.4 A" que no está en las patentes.
    float svmUs = 0.21f;
    int gun = 0;            // cañón del tubo (teles): 0 típico, 1 nítido (tamaños de punto medidos, ver spotFor)
    float spotK = 1.0f;     // variación de un tubo a otro: multiplica el tamaño del punto (0.8 a 1.2)
    int dec = 2;            // decodificador de color de la tele: 0 norma, 1 chip japonés, 2 chip americano (Sony CXA2025AS)
    int abl = 0;            // limitador automático de la corriente media del haz (todas las teles lo tenían)
    int setup = 0;          // negro de la tele: 0 = 0 IRE (Japón), 1 = 7.5 IRE (EE. UU.)
    int ahead = 0;          // adelanto de cuadros (run-ahead): 0, 1 o 2
    int snes1 = 0;          // Super Nintendo: 0 placa de 2 chips (S-PPU2 con bordes lentos), 1 placa de 1 chip (1CHIP)
    int halo = 1;           // halación del vidrio frontal (luz que vuelve a la pantalla por reflexión interna)
    int tail = 1;           // cola larga del fósforo verde y azul (lo que se movió deja una estela tenue sobre lo oscuro)
    int rf = 0;             // compuesto por RF: la consola pasa por su modulador y entra por la antena de la tele
    int rfq = 0;            // relación portadora/ruido de la señal RF: 0 = 45 dB, 1 = 35, 2 = 29, 3 = 25 (los niveles de los grados TASO)
    float tint = 0.0f;      // perilla de tinte de la tele, en grados (+ hacia verde, - hacia morado); rango ±50
    float bri = 0.0f;       // perilla de brillo del sistema, en IRE (cada juego puede tener la suya)
    float con = 100.0f;     // perilla de contraste del sistema, en % (cada juego puede tener la suya)
};
// Ejes de demodulación (compuesto y S-Video). La norma demodula R-Y a 90° con 0.56 veces la ganancia de B-Y
// (1.14 / 2.03). Las teles de consumo no: cada chip da en su hoja de datos el ángulo y la ganancia de R-Y y G-Y
// relativos a B-Y. Regla común: B-Y a la ganancia de norma (2.03 U), como en la hoja del CXA2025AS (B-Y 0° × 1);
// así, con el color en su punto nominal, cada chip satura como lo diseñó su fabricante.
//   1 Sony CXA2025AS, eje de Japón: R-Y 95° × 0.78, G-Y 240° × 0.30
//   2 Sony CXA2025AS, eje de EE. UU.: R-Y 112° × 0.83, G-Y 252° × 0.30
//   3 Sanyo LA7610/LA7615/LA7625 (RCA de mediados y finales de los 90): R-Y 104° × 0.90, G-Y −122° × 0.30
//   4 Philips TDA837x/TDA884x, matriz "USA" (MAT = 1): B-Y −10°, R-Y 100° (1.14/1.14 = 1.00), G-Y 235° × 0.30/1.14
//   5 Sanyo LA76814 (NTSC de un solo chip, 1999): R-Y 105° × 0.90, G-Y −118° × 0.30
//   6 Panasonic AN5308NK: B-Y −2.5°, R-Y 88° × 0.56; G-Y no figura en la hoja: se forma con la matriz de norma
//     (G-Y = −0.509 R-Y − 0.194 B-Y) a partir de los dos ejes demodulados
//   8 RCA ColorTrak E13169GM (1989), medida con colorímetro por PlainOldPants (foro de libretro, 2024): R-Y 97° × 0.90,
//     G-Y 257° × 0.30. Los desfases que publica (R-Y 54.5°, G-Y 214.6°, B-Y 317.5°; ganancias 47.2, 15.6, 52.6) dan esos
//     ángulos; su texto dice "unos 237°" para G-Y, que no cuadra con sus propios números. Una sola tele (C).
//   7 Toshiba TB1253AN (JVC serie D, 2001), modo 4 de su matriz con las dos atenuaciones puestas: R-Y 105° × 0.89,
//     G-Y 240° × 0.34 (tabla de fase y amplitud relativas de la hoja de datos; el menú de servicio del AV-27D302 trae
//     de fábrica CD MATRIX 003, R Y GAIN 001 y G Y PHAS 001)
//   9 RCA CT-100 (1954): demoduladores I y Q de la norma de 1953 (+I a 123°, +Q a 33° de la ráfaga) y matriz a R-Y, G-Y
//     y B-Y: los ejes de la norma. Lo propio es el ancho de banda: I pasa hasta unos 1.5 MHz y Q por un pasabajos de
//     0.5 MHz (Kirkwood y Torre, RCA Review, septiembre de 1954; antiqueradio.org). El filtro de Q va en updateChain.
//  10 Sony CXA1870S (Trinitron de 13" y 20" del chasis BA-3, 1996), eje de EE. UU. (AXIS = 1): R-Y 112° × 0.80,
//     G-Y 252° × 0.30 (valores típicos de su hoja de datos; mín.-máx. ±7° y 0.7-0.9). Casi el del CXA2025AS (× 0.83).
// R = Y + m[0]U + m[1]V, G = Y + m[2]U + m[3]V, B = Y + m[4]U + m[5]V.
enum { DEC_COUNT = 11 };
static void demodMatrix(int dec, float m[8]) {
    const double d2r = 3.141592653589793 / 180, b = 2.032;
    auto ax = [&](double ang, double g, float& u, float& v) { u = (float)(g * b * cos(ang * d2r)); v = (float)(g * b * sin(ang * d2r)); };
    m[4] = (float)b; m[5] = 0; m[6] = m[7] = 0;
    switch (dec) {
    case 1: ax(95, 0.78, m[0], m[1]); ax(240, 0.30, m[2], m[3]); break;
    case 2: ax(112, 0.83, m[0], m[1]); ax(252, 0.30, m[2], m[3]); break;
    case 3: ax(104, 0.90, m[0], m[1]); ax(-122, 0.30, m[2], m[3]); break;
    case 4: ax(-10, 1.0, m[4], m[5]); ax(100, 1.0, m[0], m[1]); ax(235, 0.30 / 1.14, m[2], m[3]); break;
    case 5: ax(105, 0.90, m[0], m[1]); ax(-118, 0.30, m[2], m[3]); break;
    case 7: ax(105, 0.89, m[0], m[1]); ax(240, 0.34, m[2], m[3]); break;
    case 8: ax(97, 0.897, m[0], m[1]); ax(257.15, 0.296, m[2], m[3]); break;
    case 10: ax(112, 0.80, m[0], m[1]); ax(252, 0.30, m[2], m[3]); break;
    case 6: ax(-2.5, 1.0, m[4], m[5]); ax(88, 0.56, m[0], m[1]);
            m[2] = (float)(-0.509 * m[0] - 0.194 * m[4]); m[3] = (float)(-0.509 * m[1] - 0.194 * m[5]); break;
    default: m[0] = 0; m[1] = 1.140f; m[2] = -0.395f; m[3] = -0.581f; break;
    }
}
// Punto del haz de una tele, medido al 5 % del pico en el centro de un tubo de 27" a 4 mA (corriente de pico
// de una tele, el blanco): cañón anterior 2.30 × 3.49 mm y el mejorado 1.94 × 3.44 mm (ancho × alto; patente
// de RCA EP0443582). Más alto que ancho a propósito: compensa el enfoque vertical de más del yugo autoconvergente.
// Gaussiana: ancho al 5 % = 4.895 σ. Separación entre líneas de un campo de 240 líneas en ese tubo (alto
// visible 405.6 mm, unos 7 % de sobrebarrido): 1.81 mm. Resultado en separaciones de línea: σ ancho, σ alto.
static void spotFor(int gun, float k, float& sH, float& sV) {
    const double u = 4.895 * 1.81;
    sH = (float)((gun ? 1.94 : 2.30) / u * k); sV = (float)((gun ? 3.44 : 3.49) / u * k);
}
// Cómo se vería: tele y distancia del sofá, y tu monitor y tu distancia (sección [vista] de ajustes.ini)
struct View { int on = 0; float tvIn = 27.0f, sofaM = 2.3f, monIn = 0.0f, deskCm = 50.0f; };
static View gView;
static bool gF3Adv = false;   // F3 con todos los ajustes a la vista (compilación 139; de fábrica, la vista simple)
// PS2 y GameCube con un juego en 16:9: imagen anamórfica en una tele 4:3 con modo 16:9 (Sony WEGA FV): el barrido
// vertical se encoge a 3/4 y la imagen queda en franja, con las líneas más juntas
static bool gWide16 = false;
// Ajustes guardados por separado para la PC con tarjeta CGA por compuesto (se comporta como una tele)
enum { CFG_CGA = SYS_COUNT, CFG_COUNT };
// Monitores de la PC (versión 43). El punto de un monitor no se publicaba, pero sí cómo se ajustaba: el ancho al 50 %
// del punto (FWHM) dividido por la separación entre píxeles a la resolución que el monitor estaba hecho para mostrar
// (RAR). Medido por el NIDL en doce monitores de los 90: 1.0 a 2.1 en el centro, "en un monitor típico se ajusta entre
// 1.2 y 1.3" (ADA361066). Se usa 1.3, igual en horizontal y en vertical: FWHM = 1.3 × ancho visible / resolución.
// Ancho de banda del video: dato del fabricante cuando lo hay. Fósforos y blanco: tubo de monitor de Philips
// (M34EAQ: 9300 K + 27 MPCD, rojo 0.635/0.340, verde 0.315/0.600, azul 0.150/0.060, casi los SMPTE C de la tele de
// consumo); vidrio oscuro con 46 % de transmisión.
struct PcMonitor { const wchar_t* name; const wchar_t* shortName; int card; float wMm, hMm; int maxH; float bw; };
// card: 0 VGA (31 kHz: los modos de 200 líneas se dibujan dos veces), 1 CGA por RGBI (15.7 kHz, 200 líneas), 2 CGA por compuesto,
// 3 EGA (200 líneas a 15.7 kHz como la CGA; 350 líneas a 21.85 kHz; sin doble barrido)
enum { PCM_NEC3D = 0, PCM_8513 = 1, PCM_CGACOMP = 2, PCM_5153 = 3, PCM_SONY15 = 4, PCM_5154 = 5, PCM_SONY15H = 6, PCM_5153H = 7, PCM_COUNT };
static const PcMonitor PC_MONS[PCM_COUNT] = {
    // 14", 0.28 mm, 15.5-38 kHz, 1024 × 768; 13" visibles (el tamaño de la publicidad de las MultiSync); 45 MHz
    { L"NEC MultiSync 3D (1990, 14\", el SVGA de 0.28 mm más común; por defecto)", L"NEC MultiSync 3D", 0, 264, 198, 1024, 45 },
    // 12", 0.28 mm, solo VGA (640 × 480); área visible 212 × 155 mm (IBM); ancho de banda no publicado: 30 MHz supuesto
    { L"IBM 8513 (1987, 12\", el monitor VGA original de las PS/2)", L"IBM 8513", 0, 212, 155, 640, 30 },
    { L"Tele por compuesto (salida de la tarjeta CGA: colores de artefacto de los juegos de los 80)", L"CGA por compuesto", 2, 0, 0, 0, 0 },
    // 13", 0.38 mm, CGA digital RGBI a 15.75 kHz, 640 × 200; visible supuesto 12" (244 × 183 mm); ancho de banda
    // supuesto 16 MHz, el del monocromo IBM 5151 de la misma serie (16.27 MHz)
    { L"IBM 5153 (1983, 13\", el monitor CGA de IBM: 16 colores RGBI, líneas a 15 kHz)", L"IBM 5153 (CGA)", 1, 244, 183, 640, 16 },
    // 15", rejilla de apertura de 0.25 mm, 31.5-64 kHz; imagen 285 × 213 mm y resolución física 1024 × 768 (Sony);
    // ancho de banda no publicado: 60 MHz (el tope del ajuste; de sobra para los modos de DOS)
    { L"Sony Multiscan 15sf (1994, 15\" Trinitron, el mejor de su prueba en PC World)", L"Sony Multiscan 15sf", 0, 285, 213, 1024, 60 },
    // 13", máscara de 0.31 mm; modo 1: 16 colores, 640 × 200 a 15.75 kHz; modo 2: 64 colores, 640 × 350 a 21.85 kHz
    // (IBM). "Ancho de banda" de IBM: 14.318 MHz en el modo 1 y 16.257 MHz en el 2 (se usa el del modo 2).
    // Área visible no publicada: se supone la del 5153 (12", 244 × 183 mm), mismo tamaño de tubo.
    { L"IBM 5154 (1984, 13\", el monitor EGA de IBM: 64 colores, 350 líneas a 21.8 kHz)", L"IBM 5154 (EGA)", 3, 244, 183, 640, 16.257f },
    // Sony Multiscan 15sf hipotético (compilación 144): todos los valores del 15sf de arriba y solo la rejilla supuesta,
    // ajustada a 3 píxeles por terna con la imagen de ahora (ver grilleParams). Como la tele hipotética: el paso en mm
    // cambia con el tamaño de la imagen (SUPUESTO declarado)
    { L"Sony Multiscan 15sf hipotético: el mismo monitor, con su rejilla ajustada a tu pantalla", L"Sony 15sf hipotético", 0, 285, 213, 1024, 60 },
    // IBM 5153 hipotético (compilación 145): todos los valores del 5153 de arriba y solo la máscara supuesta: puntos de
    // 2 × 2 píxeles de un solo color, rotando en la fila y con cada fila corrida medio punto (ver grilleParams). SUPUESTOS
    // declarados: el tamaño (paso de puntos de unos 3.46 píxeles: 0.40 mm a 1600 líneas, el real es de 0.38) y el
    // triángulo un 15 % más alto (filas cada 2 píxeles en vez de 1.73)
    { L"IBM 5153 hipotético: el mismo monitor CGA, con sus puntos ajustados a tu pantalla", L"IBM 5153 hipotético", 1, 244, 183, 640, 16 },
};
static const int PCM_ORDER[PCM_COUNT] = { PCM_5153, PCM_CGACOMP, PCM_5154, PCM_8513, PCM_NEC3D, PCM_SONY15, PCM_SONY15H, PCM_5153H };   // por época
static int gPcMon = PCM_NEC3D;
static int gPcMonGen = PCM_NEC3D;   // monitor general (el de los juegos de DOS que no tienen uno guardado)
// Tarjeta SVGA que emula DOSBox (opción dosbox_pure_svga). "S3 sin búfer lineal" evita fallas de los juegos del
// motor Build (Duke Nukem 3D, Blood, Shadow Warrior) con VESA: parpadeo del arma y partes de la imagen sin redibujar.
static const char* const SVGA_KEYS[] = { "svga_s3", "vesa_nolfb", "vesa_oldvbe", "svga_et4000" };
static const wchar_t* const SVGA_NAMES[] = {
    L"Tarjeta SVGA: S3 Trio64 (la de casi todos los juegos)",
    L"Tarjeta SVGA: S3 sin búfer lineal (Duke Nukem 3D, Blood, Shadow Warrior)",
    L"Tarjeta SVGA: S3 con VESA 1.3 (juegos que fallan con VESA 2.0)",
    L"Tarjeta SVGA: Tseng ET4000" };
static const int SVGA_COUNT = 4;
static int gDosSvga = 0;
static int gSvgaNow = -1;    // tarjeta con la que arrancó el juego de DOS abierto (la suya, la automática o la general), o -1
static std::wstring gSvgaKey;  // nombre del juego para recordar su tarjeta (sección [tarjeta_por_juego] del ini)
static bool pcRgbMon(int m) { return PC_MONS[m].card != 2; }
static const char* pcMachine(int m) { return PC_MONS[m].card == 3 ? "ega" : PC_MONS[m].card ? "cga" : "svga"; }   // tarjeta que emula DOSBox
static int gCardLoaded = 0;   // tarjeta con la que arrancó el DOS: 0 VGA/SVGA, 1 o 2 CGA, 3 EGA
// Ajustes de mandos (sección [mandos] de ajustes.ini)
static float gDead = 0.12f;                          // zona muerta radial de las palancas (fracción del recorrido)
static int gStickDpad[SYS_COUNT] = { 1, 0, 0, 0, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 0 };   // la palanca izquierda también mueve la cruceta
static int gDosPad = 0;                              // tipo de mando en DOS (ver DOSPAD_*)
static void pcPreset(struct Cfg& c, int mon);
static Cfg defaultsFor(int s) {
    Cfg c;
    c.vert = 0.38f;
    // separador por época: con la NES, la Mega Drive y el Super Nintendo casi todas las teles separaban con
    // filtro de muesca; en la época de PlayStation, Nintendo 64 y PS2 el filtro peine ya era común
    if (s == SYS_PS1 || s == SYS_N64 || s == SYS_PS2 || s == SYS_SAT || s == SYS_GC || s == SYS_DC || s == SYS_VID) c.comb = 1;
    // Perfil "como se jugaba en casa" (tele americana de consumo, por compuesto), versión 31:
    // blanco 9300K+27 MPCD, decodificador americano, negro en 7.5 IRE, limitador, halación, sobrebarrido típico
    // negro: la perilla de brillo de la tele ajustada para que el negro de la consola (0 IRE) sea negro (versión 38.5;
    // antes 7.5 IRE, el de una tele calibrada para emisoras, que hundía los oscuros: los árboles del fondo de Super
    // Ghouls'n Ghosts quedaban al 5 % del blanco; sin el escalón, al 10 %, y los tonos medios como en una WEGA real)
    if (s != SYS_PC && s != CFG_CGA) { c.color = 3; c.setup = 0; c.abl = 1; c.halo = 1; c.overscan = 0.06f; }
    // ancho de banda del color en la demodulación de una tele de consumo: 0.8 MHz típico (0.5 a 1.5) en la hoja
    // de datos de una jungla (NTE7150). Con fotos de una Sony WEGA por S-Video, 1.3 MHz dejaba más color fino que
    // la tele real y 0.8 lo acerca (versión 38.2)
    if (s != SYS_PC && s != CFG_CGA) c.bwC = 0.8f;
    // teles de finales de los 90 para PS1, N64 y PS2: modulación de velocidad; la PS2, con el cañón mejorado
    if (s == SYS_PS1 || s == SYS_N64 || s == SYS_PS2 || s == SYS_SAT || s == SYS_GC || s == SYS_DC || s == SYS_VID) c.svm = 1;
    if (s == SYS_PS2 || s == SYS_GC || s == SYS_DC || s == SYS_VID) c.gun = 1;
    // ventana de Windows: la tele de la época del DVD, como la PS2 y la GameCube; sin adelanto (no hay estado que guardar)
    if (s == SYS_VID) c.ahead = 0;
    // Atari 2600: solo tenía salida de RF (el modulador va dentro de la consola)
    if (s == SYS_A26) { c.cable = 0; c.rf = 1; }
    // Arcade: monitor RGB de 15 kHz (Wells-Gardner K7000: 12 MHz a -3 dB), sin realce, sin modulación de velocidad,
    // sin limitador de las teles ni separador de color
    if (s == SYS_ARC) { c.cable = 2; c.rf = 0; c.bwY = 12.0f; c.svm = 0; c.peak = 0.0f; c.abl = 0; }
    // Naomi: monitor de 31 kHz (Naomi Universal: 29", Nanao MS-2932-S o Sanwa 29E31S); ancho de banda no publicado,
    // 30 MHz supuesto (el mismo que el VGA de 31 kHz de IBM)
    if (s == SYS_NAO) { c.cable = 2; c.rf = 0; c.bwY = 30.0f; c.svm = 0; c.peak = 0.0f; c.abl = 0; c.comb = 0; }
    // TurboGrafx-16 y Commodore 64: en casa, por la antena (la TurboGrafx-16 solo traía RF; el C64, RF además de
    // brillo y color separados para el monitor 1702)
    if (s == SYS_PCE || s == SYS_C64) { c.cable = 0; c.rf = 1; }
    // adelanto de 1 cuadro donde se puede (no en N64 ni PS2, que dibujan con la tarjeta)
    if (s == SYS_NES || s == SYS_SNES || s == SYS_MD || s == SYS_PS1 || s == SYS_ARC || s == SYS_A26 || s == SYS_PCE || s == SYS_32X) c.ahead = 1;
    if (s == SYS_PC) { c.cable = 2; c.crawl = 0; c.peak = 0.0f; c.overscan = 0; pcPreset(c, PCM_NEC3D); }
    if (s == CFG_CGA) { c.cable = 3; c.crawl = 0; c.peak = 1.0f; c.comb = 0; }
    return c;
}
// Lo que fija cada monitor: ancho de banda; blanco de 9300 K + 27 MPCD; halación (los 3.5 % de la norma IEC son de
// monitores). El punto sale de la tabla (pcSpot). Sin limitador de corriente: no hay datos del de un monitor.
static void pcPreset(Cfg& c, int mon) {
    if (!pcRgbMon(mon)) return;
    c.bwY = PC_MONS[mon].bw; c.color = 3; c.halo = 1; c.abl = 0; c.spotK = 1.0f;
}
static Cfg gCfgSys[CFG_COUNT] = { defaultsFor(SYS_SNES), defaultsFor(SYS_PC), defaultsFor(SYS_PS1), defaultsFor(SYS_N64), defaultsFor(SYS_PS2), defaultsFor(SYS_MD), defaultsFor(SYS_NES), defaultsFor(SYS_SAT), defaultsFor(SYS_GC), defaultsFor(SYS_ARC), defaultsFor(SYS_DC), defaultsFor(SYS_A26), defaultsFor(SYS_PCE), defaultsFor(SYS_32X), defaultsFor(SYS_C64), defaultsFor(SYS_NAO), defaultsFor(SYS_VID), defaultsFor(CFG_CGA) };
static int slotOf(int s) { return (s == SYS_PC && gPcMon == 2) ? (int)CFG_CGA : s; }
static Cfg cfg = gCfgSys[SYS_SNES];
// Teles por marca y modelo. Solo cambian lo que depende de la tele (decodificador, separador, blanco, cañón,
// modulación de velocidad, realce, negro, sobrebarrido y tamaño); lo de la consola (reloj, fase, filtros del
// codificador) no se toca. Datos: chip y separador de crtdatabase.com y de los manuales de servicio; ejes del
// decodificador de la hoja de datos de cada chip (ver demodMatrix). Lo que no consta se deja en lo típico
// de su época y se dice en LEEME.
// combAd: peine adaptable, solo con fuente (compilación 128); 0 = peine fijo, la matemática sola
struct TvModel { const wchar_t* name; int dec, color, comb, svm, gun; float peak, overscan, inches, bwC; int combAd; };
static const TvModel TV_MODELS[] = {
    // Tele hipotética (compilación 138; antes «Ninguna en particular»): los valores de cada consola y una rejilla de
    // apertura cuyo paso se calcula para que la terna mida 3 píxeles exactos con la imagen de ahora (ver grilleParams).
    // No es un modelo real: el paso cambia con el tamaño de la imagen (SUPUESTO declarado).
    { L"Tele hipotética: el perfil de cada consola, con la rejilla ajustada a tu pantalla", -1, 0, 0, 0, 0, 0, 0, 0, 0 },
    // monitor de estudio: decodifica con la norma (es su función), filtro peine NTSC (manual de servicio),
    // blanco D65 de fábrica, apertura de 0 a +6 dB (0 de fábrica), 7 % de sobrebarrido, sin SVM; 600 líneas de TV.
    // Serie M2: tubo con fósforos P-22 (manual del PVM-20M2U), muy cerca de los primarios Rec. 709 de tu
    // monitor: color "neutro" con blanco D65. La serie M4 lleva fósforos SMPTE C (abajo, al final).
    { L"Sony PVM-20M2U (monitor profesional, 1997): fósforos P-22, norma, peine, D65", 0, 0, 1, 0, 1, 0.0f, 0.07f, 19.0f, 1.3f },
    // Trinitron de consumo con el CXA2025AS (eje de EE. UU.) y peine digital de 2 líneas
    { L"Sony Trinitron KV-27S25 (1996): CXA2025AS, peine de 2 líneas", 2, 3, 1, 0, 0, 1.0f, 0.06f, 27.0f, 0.8f },
    // Panasonic con AN5308NK (ejes casi de norma) y modulación de velocidad que no se puede apagar. Peine (compilación 128):
    // su manual de servicio (chasis AMEDP323) trae un esquema "Comb Filter"; la CT-27SF25W, con la misma jungla, usa el
    // peine digital de 2 líneas Panasonic MN8284 (crtdatabase). Se supone el mismo (C). Antes: muesca, sin fuente.
    { L"Panasonic CT-27SF35 (1998): AN5308NK, peine de 2 líneas, modulación de velocidad", 6, 3, 1, 1, 0, 1.0f, 0.06f, 27.0f, 0.8f },
    // RCA de finales de los 90 con el chip Sanyo LA7610 (filtros internos: separa con muesca)
    { L"RCA F27676BC / G27681CK (finales de los 90): Sanyo LA7610", 3, 3, 0, 0, 0, 1.0f, 0.06f, 27.0f, 0.8f },
    // Philips-Magnavox con jungla Philips (matriz para EE. UU.)
    { L"Philips-Magnavox TP2784 (1999): Philips TDA8846, matriz de EE. UU.", 4, 3, 0, 0, 0, 1.0f, 0.06f, 27.0f, 0.8f },
    // (al final para no mover los números guardados en ajustes.ini)
    { L"Sony PVM-14M2U (monitor profesional, 13\"): fósforos P-22, norma, peine, D65", 0, 0, 1, 0, 1, 0.0f, 0.07f, 13.0f, 1.3f },
    { L"Sony PVM-20M4U (monitor profesional): fósforos SMPTE C, norma, peine, D65", 0, 2, 1, 0, 1, 0.0f, 0.07f, 19.0f, 1.3f },
    // monitor de referencia de estudio: tubo HR Trinitron con fósforos SMPTE C (folleto de la serie BVM D),
    // 900 líneas de TV en 4:3; el compuesto entra por una tarjeta de decodificación de estudio (norma), con
    // trampa o peine a elegir (manual del BVM-1911): peine. Sin SVM, apertura en 0, 7 % de sobrebarrido.
    { L"Sony BVM-20F1U / D20F1U (monitor de referencia): fósforos SMPTE C, norma, peine, D65", 0, 2, 1, 0, 1, 0.0f, 0.07f, 19.0f, 1.3f },
    // Sony WEGA de pantalla plana, serie FS (2001-2005): todas las "FS" llevan peine digital de 3 líneas (manual de
    // entrenamiento CTV-28 de Sony); jungla según el año (CXA2154AS, M65582A). Ejes: los de la norma, medidos con
    // fotos de una KV-27FS210 con SNES por S-Video y por RGB (las teles de EE. UU. de los ejes de rojo empujado dan
    // el doble de error). Tubo FD Trinitron de consumo con el blanco frío de fábrica. SVM no consta: apagada.
    { L"Sony WEGA KV-27FS (pantalla plana, 2001-2005): peine de 3 líneas, ejes de norma", 0, 3, 2, 0, 0, 1.0f, 0.06f, 27.0f, 0.8f },
    // Trinitron curva de 1997 sin S-Video (solo RF y compuesto): mismo jungla CXA2025AS y mismo tubo A68KZJ50X que la
    // KV-27S25 (crtdatabase.com), sin el chip de peine: separa con el filtro de muesca del jungla
    { L"Sony Trinitron KV-27S22 (1997): CXA2025AS, sin peine (filtro de muesca)", 2, 3, 0, 0, 0, 1.0f, 0.06f, 27.0f, 0.8f },
    // JVC serie D (2001): jungla Toshiba TB1253AN en el modo de fábrica (decodificador 7), peine digital de 3 líneas
    // Toshiba TC90A53N (crtdatabase.com). Su SVM queda en el valor de fábrica del menú: no figura en el del AV-27D302,
    // apagada (en el AV-27D502 SVM GAIN viene en 003, que en la hoja de la TB1253AN es OFF). Blanco frío de consumo:
    // supuesto. No se modela el realce de bordes verticales del peine.
    { L"JVC AV-27D302 (serie D, 2001): Toshiba TB1253AN, peine de 3 líneas", 7, 3, 2, 0, 0, 1.0f, 0.06f, 27.0f, 0.8f },
    // Sony XBR de 32" con entrada por componentes (1997): CXA2025AS (eje de EE. UU.), modulación de velocidad que no se
    // puede apagar ni en el menú de servicio (sector.sunthar.com) y peine digital 3D. El peine 3D usa el cuadro anterior;
    // con 240p la fase del color no se invierte de cuadro a cuadro y el peine adaptable trabaja en su modo de líneas:
    // SUPUESTO, peine de 3 líneas. Adaptable: un peine 3D cae a su peine de líneas cuando el cuadro cambia (manual de
    // entrenamiento de Sony, KP-43T70: peine 2D con retardos de 1H y 2H más peine de cuadro); es la única tele del
    // programa con la adaptación documentada.
    { L"Sony Trinitron KV-32XBR48 (1997, 32\"): CXA2025AS, peine 3D, modulación de velocidad", 2, 3, 2, 1, 0, 1.0f, 0.06f, 32.0f, 0.8f, 1 },
    // Monitor de Commodore (Philips CM8500, 1988), versión NTSC: decodificador Philips TDA4570 (esquema del 1084), con
    // los ejes de la norma: R-Y y B-Y a 90° y relación (R-Y)/(B-Y) 0.79, la de la norma (hoja de datos); la TDA3505 hace
    // la matriz. Sin peine (filtro de la TDA4570). Tubo Philips M34EAQ: blanco 9300 K + 27 MPCD (el de los monitores de
    // PC). Entrada de luma y croma separadas (S-Video). 13" visibles.
    { L"Commodore 1084S (monitor, 1988): Philips TDA4570, ejes de norma, 13\"", 0, 3, 0, 0, 0, 1.0f, 0.06f, 13.0f, 0.8f },
    // RCA ColorTrak Remote E13169GM (1989, 13"), medida con colorímetro (PlainOldPants, foro de libretro): sin filtro peine,
    // ejes medidos (decodificador 8), fósforos y blanco medidos (color 4: rojo 0.599/0.356, más anaranjado que el SMPTE C;
    // blanco 0.280/0.295, unos 9300 K). Máscara no publicada: supuesta de ranuras de 0.42 mm, la del 1084S de 13" (D).
    { L"RCA ColorTrak E13169GM (1989, 13\"): medida con colorímetro, sin peine", 8, 4, 0, 0, 0, 1.0f, 0.06f, 13.0f, 0.8f },
    // RCA CT-100 (1954), la primera tele a color fabricada en serie (compilación 132). Tubo 15GP22: imagen de 11½ × 8⅝"
    // (14.4" de diagonal), 195 000 ternas de puntos (National Radio Club, TM-10A; patente US 2,896,109). Decodificador I/Q
    // de la norma de 1953 con I hasta 1.5 MHz y Q a 0.5 MHz, trampa de la subportadora en el brillo (muesca) y retardo de
    // Y (Kirkwood y Torre, RCA Review, 1954). Fósforos de silicato, sulfuro y fosfato con su persistencia (color 5, ver
    // tubeColorMatrix) y blanco del iluminante C. Sin dato: el punto del haz (el típico), el realce (apagado) y la SVM
    // (apagada). Máscara de puntos de 0.62 mm: SUPUESTO, las 195 000 ternas repartidas en la imagen (ver TV_MASKS).
    { L"RCA CT-100 (1954, 15\"): la primera tele a color en serie, demodulador I/Q, fósforos de 1953", 9, 5, 0, 0, 0, 0.0f, 0.06f, 14.375f, 1.5f },
    // Sony Trinitron KV-13M20 (1996, 13"; compilación 136), la Trinitron chica de habitación: la que deja ver la rejilla a
    // 1080. Chasis BA-3, jungla CXA1870S (crtdatabase), tubo A34JBU70X o A34JBU10X (compatibles). El CXA1870S trae trampa
    // de croma (muesca) y no peine ni salida de modulación de velocidad (hoja de datos): sin peine y sin SVM. Supuestos:
    // blanco y fósforos de consumo (color 3, como las otras Sony de consumo), punto del haz y realce típicos.
    { L"Sony Trinitron KV-13M20 (1996, 13\"): CXA1870S, sin peine; rejilla visible a 1080", 10, 3, 0, 0, 0, 1.0f, 0.06f, 13.0f, 0.8f },
    // Commodore 1084S hipotético (compilación 143; en la 140 a 142, tele hipotética de ranuras con el perfil de cada
    // consola): todos los valores del 1084S de arriba (TDA4570 con los ejes de la norma, sin peine, tubo M34EAQ con
    // blanco de 9300 K + 27 MPCD, 13"), y solo la máscara supuesta: ranuras de 3 píxeles por terna y 6 de alto, el
    // doble de la terna (es lo que da el 1084S real a 1600 líneas: 0.42 mm → 3.39 px y 0.75 mm → 6.06 px). SUPUESTO
    // declarado: el tamaño de la máscara cambia con la imagen.
    { L"Commodore 1084S hipotético: el monitor con sus ranuras ajustadas a tu pantalla", 0, 3, 0, 0, 0, 1.0f, 0.06f, 13.0f, 0.8f },
};
static const int TV_MODEL_COUNT = (int)(sizeof(TV_MODELS) / sizeof(TV_MODELS[0]));
// Máscara de cada tubo (versión 93): tipo (0 rejilla de apertura, franjas continuas; 1 ranuras) y paso horizontal de
// la terna en mm. Datos: PVM-20M2U 0.40 y PVM-14M2U 0.25 (folleto de Sony de la serie), PVM-20M4U 0.31 (HR Trinitron),
// BVM-20F1U 0.30 (manual de Sony). Supuestos (paso no publicado): KV-27S25/S22, tubo A68KZJ50X, 0.75 (Trinitron curva de
// 27" posterior, KV-27S46: 0.75; PVM-2530 de 27": 0.73); WEGA KV-27FS, FD Trinitron M68LNH050X "más fina que las curvas":
// 0.70; Panasonic M68LNK161X, RCA A68ADT27X01 y Philips A68AJB82X, ranuras: 0.80 (27" de ranuras: Hitachi 27CX01B 0.80,
// tubo Samsung de la CT-27G6 0.87). Tele hipotética: rejilla de apertura con el paso ajustado a 3 píxeles por terna
// (grilleParams); el 0.75 de la tabla solo se usa antes del primer cuadro.
// JVC AV-27D302: ranuras de 0.87 (tubo Samsung A68QDN891X). KV-32XBR48: tubo A80JYV50X; supuesto 0.90, el paso
// publicado del A80JYV10X de la misma familia (PVM-3230: "AG pitch 0.9 mm"). Commodore 1084S: ranuras de 0.42.
// RCA CT-100 (tipo 2, máscara de puntos en triángulo, la de los monitores de DOS): paso no publicado; SUPUESTO 0.62 mm,
// el que dan 195 000 ternas en 292 × 219 mm (área por terna = 0.866 × paso²). La placa de fósforo puede ser algo más
// grande que la imagen: el paso real sería algo menor.
// KV-13M20: rejilla de 0.6 mm, la que publica crtdatabase para la KV-13TR28 con el mismo tubo A34JBU70X (una fuente).
struct TvMask { int slot; float pitch; };
static const TvMask TV_MASKS[] = { {0, 0.75f}, {0, 0.40f}, {0, 0.75f}, {1, 0.80f}, {1, 0.80f}, {1, 0.80f}, {0, 0.25f}, {0, 0.31f}, {0, 0.30f}, {0, 0.70f}, {0, 0.75f}, {1, 0.87f}, {0, 0.90f}, {1, 0.42f}, {1, 0.42f}, {2, 0.62f}, {0, 0.60f}, {1, 0.80f} };
static_assert(sizeof(TV_MASKS) / sizeof(TV_MASKS[0]) == sizeof(TV_MODELS) / sizeof(TV_MODELS[0]), "una máscara por tele");
static const int TV_HYPO_SLOT = TV_MODEL_COUNT - 1;   // el Commodore 1084S hipotético, el último (la tele hipotética de rejilla es la 0)
static bool tvHypo(int m) { return m == 0 || m == TV_HYPO_SLOT; }   // máscara ajustada a la pantalla
static bool tvOwn(int m) { return m == 0; }                        // sin perfil de tele: los valores propios de cada consola
static const int TV_DEFAULT = 0;   // tele por defecto (compilación 142): la tele hipotética de rejilla, la única que dibuja la
                                    // rejilla en cualquier resolución (antes la 10, Sony Trinitron KV-27S22). Solo en instalaciones nuevas
static int gTvModel = TV_DEFAULT;
// salida HDR (experimental, sin probar en un monitor HDR real; compilación 111): apagada por defecto
static bool gHdrOn = false; static float gHdrWhite = 200.0f, gHdrCap = 0.0f;   // blanco en nits; tope del pico en nits (0 = el que informa el monitor)
static int gExpResIni = 3;   // resolución del video exportado (la usa la grabadora, versión 104)
static bool gOldCrawl = false;   // reptación de antes (compilación 165): los valores de fase de la beta 4, por gusto; ver 07_gpu.inl
static const bool gBeamVrr = false;   // F8 con frecuencia variable (compilaciones 161 a 163, prueba): quitado en la 164 (el panel de prueba parpadeaba); el código queda desactivado
static bool gBeamClock = false; // F8 con reloj propio (compilación 149, prueba): el haz sigue al tiempo real y no a los refrescos
static bool gWires = true;       // hilos amortiguadores en la tele hipotética de rejilla (compilación 140)
static bool gGrilleOn = true;   // rejilla de fósforo: un solo ajuste para todos los sistemas, encendida por defecto (versión 94)
static bool gTvDefaultNew = false;
static bool isTvSlot(int s) { return s != SYS_PC && s != CFG_CGA && !isArcadeSys(s); }
// Valores de fábrica de un sistema conservando lo que no es de la tele ni del monitor (versión 95): la conexión (cable, RF
// y su nivel de ruido), la proporción, la resolución interna, el barrido del haz y su brillo, el adelanto y la placa
// del Super Nintendo, que son de tu consola o tuyos.
static void resetKeepChoices(Cfg& c, int slot) {
    Cfg d = defaultsFor(slot);
    d.cable = c.cable; d.rf = c.rf; d.rfq = c.rfq; d.aspect = c.aspect; d.scale = c.scale; d.beam = c.beam; d.gain = c.gain;
    d.ahead = c.ahead; d.snes1 = c.snes1;
    c = d;
}
static float svmForInches(float in) { return in > 0 ? std::min(2.2f / (0.8f * in * 25.4f) * 52.6f, 0.30f) : 0.21f; }   // ver Cfg::svmUs
static void applyTv(Cfg& c, int slot, int model) {
    if (model < 0 || tvOwn(model) || model >= TV_MODEL_COUNT || !isTvSlot(slot)) return;
    const TvModel& t = TV_MODELS[model];
    c.dec = t.dec; c.color = t.color; c.comb = t.comb; c.svm = t.svm; c.gun = t.gun; c.spotK = 1.0f;
    c.peak = t.peak; c.overscan = t.overscan; c.setup = 0; c.bwC = t.bwC; c.svmUs = svmForInches(t.inches); c.combAd = t.combAd;   // negro de la consola = negro (ver defaultsFor)   // teles de EE. UU.: negro en 7.5 IRE
    // Mega Drive: la fase del color se repite en cada línea, el peine no encuentra la línea opuesta y el
    // adaptable se queda en su muesca. SNES y NES (fase que avanza 1/3 de ciclo por línea) sí pasan por el
    // peine: crtdatabase documenta puntos severos con peines de 2 líneas en 240p (corregido en v38).
    if (slot == SYS_MD) c.comb = 0;
}
static int gSys = SYS_SNES;
static double gParX = 8.0 / 7.0;   // ancho de un píxel respecto al alto de una línea (consolas 2D)
static int gRaw = 0;
static std::wstring iniPath() { return gDataDir + L"\\ajustes.ini"; }
static const wchar_t* SECT[CFG_COUNT] = { L"snes", L"pc", L"ps1", L"n64", L"ps2", L"md", L"nes", L"saturn", L"gamecube", L"arcade", L"dreamcast", L"atari2600", L"pcengine", L"32x", L"c64", L"naomi", L"ventana", L"pc_cga" };
static float iniF(int s, const wchar_t* k, float d) {
    wchar_t b[64]; wchar_t dd[64]; swprintf(dd, 64, L"%g", d);
    GetPrivateProfileStringW(SECT[s], k, dd, b, 64, iniPath().c_str());
    return (float)_wtof(b);
}
// Guardado por lotes: cada WritePrivateProfileString lee, analiza y vuelve a escribir todo ajustes.ini (y el
// antivirus revisa el archivo en cada escritura). Con 17 juegos de ajustes eran unas 660 escrituras al cerrar
// la ventana de ajustes. Ahora los valores se juntan por sección y cada sección se escribe de una vez, y solo
// si algo cambió desde el último guardado.
static std::vector<std::pair<std::wstring, std::vector<std::pair<std::wstring, std::wstring>>>> gIniPend;
static std::map<std::wstring, std::vector<std::pair<std::wstring, std::wstring>>> gIniLast;
static void iniPut(const wchar_t* sec, const wchar_t* k, const wchar_t* v) {
    for (auto& p : gIniPend) if (p.first == sec) { p.second.emplace_back(k, v); return; }
    gIniPend.push_back({ sec, { { k, v } } });
}
static void iniFlush() {
    std::wstring path = iniPath();
    for (auto& [sec, kv] : gIniPend) {
        auto it = gIniLast.find(sec);
        if (it != gIniLast.end() && it->second == kv) continue;          // sin cambios: no tocar el archivo
        // se conservan las claves de la sección que no escribe este guardado
        std::vector<wchar_t> buf(65536); DWORD n = GetPrivateProfileSectionW(sec.c_str(), buf.data(), (DWORD)buf.size(), path.c_str());
        std::vector<std::pair<std::wstring, std::wstring>> all;
        for (DWORD i = 0; i < n && buf[i];) {
            std::wstring line = buf.data() + i; i += (DWORD)line.size() + 1;
            size_t e = line.find(L'='); if (e == std::wstring::npos) continue;
            all.emplace_back(line.substr(0, e), line.substr(e + 1));
        }
        for (auto& [k, v] : kv) {
            bool f = false; for (auto& a : all) if (_wcsicmp(a.first.c_str(), k.c_str()) == 0) { a.second = v; f = true; break; }
            if (!f) all.emplace_back(k, v);
        }
        std::wstring out; for (auto& [k, v] : all) { out += k; out += L'='; out += v; out += L'\0'; } out += L'\0';
        if (WritePrivateProfileSectionW(sec.c_str(), out.c_str(), path.c_str())) gIniLast[sec] = kv;
    }
    gIniPend.clear();
}
static void iniW(int s, const wchar_t* k, float v) {
    wchar_t b[64]; swprintf(b, 64, L"%g", v);
    iniPut(SECT[s], k, b);
}
static void loadCfg() {
    gPcMon = (int)iniF(SYS_PC, L"monitor", 0); if (gPcMon < 0 || gPcMon >= PCM_COUNT) gPcMon = PCM_NEC3D;
    gPcMonGen = gPcMon;
    gDosSvga = std::clamp((int)iniF(SYS_PC, L"svga", 0), 0, SVGA_COUNT - 1);
    bool pcMonOld = iniF(SYS_PC, L"monitores", 0) < 1;   // antes de la versión 43: 0 VGA nítido, 1 VGA doméstico, 2 CGA
    if (pcMonOld && gPcMon == 1) gPcMon = PCM_NEC3D;
    {   auto rd = [](const wchar_t* k, float d) { wchar_t b[32], dd[32]; swprintf(dd, 32, L"%g", d); GetPrivateProfileStringW(L"vista", k, dd, b, 32, iniPath().c_str()); return (float)_wtof(b); };
        gF3Adv = rd(L"ajustes_avanzados", 0) != 0; gView.on = rd(L"activo", 0) != 0; gView.tvIn = std::clamp(rd(L"tele_pulgadas", 27), 12.0f, 40.0f); gView.sofaM = std::clamp(rd(L"sofa_metros", 2.3f), 0.8f, 5.0f);
        gView.monIn = rd(L"monitor_pulgadas", 0); gView.deskCm = std::clamp(rd(L"escritorio_cm", 50), 25.0f, 200.0f);
        gTvModel = std::clamp((int)rd(L"modelo_tele", (float)TV_DEFAULT), 0, TV_MODEL_COUNT - 1);
        gGrilleOn = rd(L"rejilla", 1) != 0; gWires = rd(L"hilos", 1) != 0; gBeamClock = rd(L"barrido_reloj", 0) != 0; gOldCrawl = rd(L"reptacion_antigua", 0) != 0;
        gExpResIni = std::clamp((int)rd(L"video_resolucion", 3), 0, 3);
        gHdrOn = rd(L"hdr", 0) != 0; gHdrWhite = std::clamp(rd(L"hdr_blanco", 200), 80.0f, 480.0f); gHdrCap = std::clamp(rd(L"hdr_tope", 0), 0.0f, 10000.0f);
        gLang = rd(L"idioma", 1.0f) > 0.5f ? 1 : 0;   // 1 inglés (por defecto desde la versión 42), 0 español
        // versión 38.4: la Sony KV-27S25 pasa a ser la tele por defecto de todas las consolas
        // versión 44: apagado por defecto. Igualar el desenfoque por línea agranda en tu ojo el desenfoque del sofá (la
        // imagen ocupa más ángulo) y se ve más borroso que la tele; queda como opción experimental
        if (rd(L"version", 0) < 4) gView.on = 0;
        if (rd(L"version", 0) < 2) { gTvModel = TV_DEFAULT; gView.tvIn = tvOwn(TV_DEFAULT) ? 27.0f : TV_MODELS[TV_DEFAULT].inches; gTvDefaultNew = true; }
        // versión 38.6: la tele por defecto pasa a la KV-27S22 (sin peine) si seguía la KV-27S25 de la 38.4
        else if (rd(L"version", 0) < 3 && gTvModel == 2) { gTvModel = TV_DEFAULT; gTvDefaultNew = true; }
        if (rd(L"version", 0) < 1) { gView.on = 1; gView.tvIn = 27; gView.sofaM = 2.3f; gView.monIn = 16; gView.deskCm = 50; }   // Predator Helios 16 a 50 cm
        if (gView.monIn < 10 || gView.monIn > 60) {   // primera vez: el tamaño que informa Windows (si lo informa)
            HDC dc = GetDC(nullptr); int wmm = GetDeviceCaps(dc, HORZSIZE), hmm = GetDeviceCaps(dc, VERTSIZE); ReleaseDC(nullptr, dc);
            gView.monIn = (wmm > 100 && hmm > 60) ? (float)(sqrt((double)wmm * wmm + (double)hmm * hmm) / 25.4) : 24.0f;
            gView.monIn = std::clamp(roundf(gView.monIn * 2) / 2, 10.0f, 40.0f);
        } }
    {   wchar_t b[32];
        GetPrivateProfileStringW(L"mandos", L"zona_muerta", L"0.12", b, 32, iniPath().c_str()); gDead = std::clamp((float)_wtof(b), 0.0f, 0.4f);
        gDosPad = std::clamp((int)GetPrivateProfileIntW(L"mandos", L"dos", 0, iniPath().c_str()), 0, 5);
        for (int s = 0; s < SYS_COUNT; s++) { std::wstring k = std::wstring(L"cruceta_") + SECT[s]; gStickDpad[s] = GetPrivateProfileIntW(L"mandos", k.c_str(), gStickDpad[s], iniPath().c_str()) != 0; } }
    for (int s = 0; s < CFG_COUNT; s++) {
        Cfg d = defaultsFor(s), &c = gCfgSys[s];
        c.cable = (int)iniF(s, L"cable", (float)d.cable); c.bwY = iniF(s, L"banda_brillo", d.bwY); c.bwC = iniF(s, L"banda_color", d.bwC);
        c.gamma = iniF(s, L"gamma", d.gamma); c.focus = iniF(s, L"foco", d.focus); c.vert = iniF(s, L"vertical", d.vert);
        c.crawl = (int)iniF(s, L"movimiento_puntos", (float)d.crawl); c.aspect = std::clamp((int)iniF(s, L"proporcion", (float)d.aspect), 0, 2);
        c.peak = iniF(s, L"realce", d.peak); if (iniF(s, L"version", 0) < 12) c.peak = d.peak;   // versión 30: realce en dB
        c.bloom = iniF(s, L"ensanchamiento", d.bloom);
        c.comb = std::clamp((int)iniF(s, L"peine", (float)d.comb), 0, 2); c.combAd = (int)iniF(s, L"peine_adaptable", (float)d.combAd) != 0; c.notch = iniF(s, L"muesca", d.notch);
        c.beam = (int)iniF(s, L"haz_simulado", (float)d.beam); c.gain = iniF(s, L"haz_brillo", d.gain);
        c.scale = (int)iniF(s, L"resolucion_interna", (float)d.scale); if (c.scale != 2 && c.scale != 4) c.scale = 1;
        c.color = std::clamp((int)iniF(s, L"color_tubo", (float)d.color), 0, 5); c.ilaceTv = (int)iniF(s, L"entrelazado_tele", (float)d.ilaceTv) != 0;
        c.overscan = std::clamp(iniF(s, L"sobrebarrido", d.overscan), 0.0f, 0.12f);
        c.svm = (int)iniF(s, L"modulacion_velocidad", (float)d.svm) != 0;
        c.svmUs = std::clamp(iniF(s, L"svm_us", d.svmUs), 0.05f, 0.30f);
        if (iniF(s, L"version", 0) < 19) c.svmUs = d.svmUs;   // compilación 125: valor del dato documentado (2.2 mm)
        // compilación 128: el peine adaptable pasa al perfil de cada tele, y la Panasonic CT-27SF35 lleva peine de 2 líneas
        if (iniF(s, L"version", 0) < 20) { c.combAd = 0;
            if (!tvOwn(gTvModel) && gTvModel < TV_MODEL_COUNT && isTvSlot(s)) { c.combAd = TV_MODELS[gTvModel].combAd; if (s != SYS_MD) c.comb = TV_MODELS[gTvModel].comb; } }
        c.spotMin = std::clamp(iniF(s, L"punto_minimo", d.spotMin), 0.25f, 0.65f);
        c.dec = std::clamp((int)iniF(s, L"decodificador", (float)d.dec), 0, DEC_COUNT - 1);
        if (iniF(s, L"version", 0) < 11) c.dec = d.dec;   // versión 28: tele americana por defecto (la que había en América)
        c.abl = (int)iniF(s, L"limitador_corriente", (float)d.abl) != 0;
        c.setup = (int)iniF(s, L"negro_75", (float)d.setup) != 0;
        c.ahead = std::clamp((int)iniF(s, L"adelanto", (float)d.ahead), 0, 2);
        c.halo = (int)iniF(s, L"halacion", (float)d.halo) != 0;
        c.tail = (int)iniF(s, L"cola_fosforo", (float)d.tail) != 0;
        c.snes1 = (int)iniF(s, L"snes_1chip", (float)d.snes1) != 0;
        c.tint = std::clamp(iniF(s, L"tinte", d.tint), -50.0f, 50.0f);
        c.bri = std::clamp(iniF(s, L"brillo", d.bri), -20.0f, 20.0f); c.con = std::clamp(iniF(s, L"contraste", d.con), 50.0f, 150.0f);
        c.rf = (int)iniF(s, L"rf", (float)d.rf) != 0; c.rfq = std::clamp((int)iniF(s, L"rf_senal", (float)d.rfq), 0, 3);
        c.gun = std::clamp((int)iniF(s, L"canon", (float)d.gun), 0, 1); c.spotK = std::clamp(iniF(s, L"punto", d.spotK), 0.8f, 1.2f);
        if (iniF(s, L"version", 0) < 10) c.comb = d.comb;   // versión 23: separador por época (peine en PS1, N64 y PS2)
        if (iniF(s, L"version", 0) < 6) c.vert = d.vert;   // la suavidad vertical por defecto cambió en la versión 6
        if (iniF(s, L"version", 0) < 18) c.beam = d.beam;   // versión 88: F8 pasa a experimental y queda apagado por defecto
        if (iniF(s, L"version", 0) < 9) c.notch = d.notch;   // versión 16: trampa estrecha documentada (antes ±0.8)
        // versión 31 (rehecho en la 32: antes se aplicaba antes de leer varios valores y estos lo pisaban):
        // perfil "como se jugaba en casa"; va después de leer todo
        if (iniF(s, L"version", 0) < 14 && s != SYS_PC && s != CFG_CGA) {
            c.color = d.color; c.setup = d.setup; c.abl = d.abl; c.halo = d.halo; c.overscan = d.overscan; c.peak = d.peak;
            c.svm = d.svm; c.gun = d.gun; c.ahead = d.ahead; c.comb = d.comb; c.dec = d.dec; c.cable = d.cable; c.spotK = d.spotK;
        }
        // versión 38.5: sin el escalón de 7.5 IRE por defecto (la casilla sigue en F3)
        if (iniF(s, L"version", 0) < 17 && s != SYS_PC && s != CFG_CGA) c.setup = 0;
        // versión 38.2: ancho de banda del color de una tele de consumo (0.8 MHz), si no se había tocado
        if (iniF(s, L"version", 0) < 16 && s != SYS_PC && s != CFG_CGA && fabsf(c.bwC - 1.3f) < 0.01f)
            c.bwC = !tvOwn(gTvModel) ? TV_MODELS[gTvModel].bwC : d.bwC;
        // versión 38: con una tele elegida, SNES y NES usan el separador de esa tele (antes se forzaba muesca)
        if (iniF(s, L"version", 0) < 15 && (s == SYS_SNES || s == SYS_NES) && !tvOwn(gTvModel)) c.comb = TV_MODELS[gTvModel].comb;
        if (c.cable < 0 || c.cable > 3) c.cable = d.cable;
        if (s == SYS_PC) c.cable = 2;
        if (s == CFG_CGA) { c.cable = 3; c.comb = 0; }
        if (isArcadeSys(s)) { c.cable = 2; c.rf = 0; }
        if (c.cable != 0) c.rf = 0;
    }
    if (gTvDefaultNew) for (int k = 0; k < CFG_COUNT; k++) applyTv(gCfgSys[k], k, gTvModel);
    if (pcMonOld) pcPreset(gCfgSys[SYS_PC], gPcMon);     // los ajustes del monitor de antes eran estimados
    cfg = gCfgSys[slotOf(gSys)];
}
static void saveCfg() {
    gCfgSys[slotOf(gSys)] = cfg;
    iniW(SYS_PC, L"monitor", (float)gPcMonGen); iniW(SYS_PC, L"monitores", 1); iniW(SYS_PC, L"svga", (float)gDosSvga);
    {   auto wr = [](const wchar_t* k, float v) { wchar_t b[32]; swprintf(b, 32, L"%g", v); iniPut(L"vista", k, b); };
        wr(L"ajustes_avanzados", gF3Adv ? 1.0f : 0.0f); wr(L"activo", (float)gView.on); wr(L"tele_pulgadas", gView.tvIn); wr(L"sofa_metros", gView.sofaM); wr(L"monitor_pulgadas", gView.monIn); wr(L"escritorio_cm", gView.deskCm); wr(L"modelo_tele", (float)gTvModel); wr(L"rejilla", gGrilleOn ? 1.0f : 0.0f); wr(L"hilos", gWires ? 1.0f : 0.0f); wr(L"barrido_reloj", gBeamClock ? 1.0f : 0.0f); wr(L"reptacion_antigua", gOldCrawl ? 1.0f : 0.0f); wr(L"video_resolucion", (float)gExpResIni); wr(L"hdr", gHdrOn ? 1.0f : 0.0f); wr(L"hdr_blanco", gHdrWhite); wr(L"hdr_tope", gHdrCap); wr(L"idioma", (float)gLang); wr(L"version", 4); }
    {   wchar_t b[32]; swprintf(b, 32, L"%g", gDead); iniPut(L"mandos", L"zona_muerta", b);
        swprintf(b, 32, L"%d", gDosPad); iniPut(L"mandos", L"dos", b);
        for (int s = 0; s < SYS_COUNT; s++) { std::wstring k = std::wstring(L"cruceta_") + SECT[s]; swprintf(b, 32, L"%d", gStickDpad[s]); iniPut(L"mandos", k.c_str(), b); } }
    for (int s = 0; s < CFG_COUNT; s++) {
        const Cfg& c = gCfgSys[s];
        iniW(s, L"cable", (float)c.cable); iniW(s, L"rf", (float)c.rf); iniW(s, L"rf_senal", (float)c.rfq); iniW(s, L"tinte", c.tint); iniW(s, L"brillo", c.bri); iniW(s, L"contraste", c.con); iniW(s, L"banda_brillo", c.bwY); iniW(s, L"banda_color", c.bwC);
        iniW(s, L"gamma", c.gamma); iniW(s, L"foco", c.focus); iniW(s, L"vertical", c.vert);
        iniW(s, L"movimiento_puntos", (float)c.crawl); iniW(s, L"proporcion", (float)c.aspect);
        iniW(s, L"realce", c.peak); iniW(s, L"ensanchamiento", c.bloom);
        iniW(s, L"peine", (float)c.comb); iniW(s, L"peine_adaptable", (float)c.combAd); iniW(s, L"muesca", c.notch);
        iniW(s, L"haz_simulado", (float)c.beam); iniW(s, L"haz_brillo", c.gain);
        iniW(s, L"resolucion_interna", (float)c.scale);
        iniW(s, L"color_tubo", (float)c.color); iniW(s, L"entrelazado_tele", (float)c.ilaceTv); iniW(s, L"sobrebarrido", c.overscan); iniW(s, L"modulacion_velocidad", (float)c.svm); iniW(s, L"svm_us", c.svmUs); iniW(s, L"canon", (float)c.gun); iniW(s, L"decodificador", (float)c.dec); iniW(s, L"limitador_corriente", (float)c.abl); iniW(s, L"negro_75", (float)c.setup); iniW(s, L"adelanto", (float)c.ahead); iniW(s, L"halacion", (float)c.halo); iniW(s, L"cola_fosforo", (float)c.tail); iniW(s, L"snes_1chip", (float)c.snes1); iniW(s, L"punto", c.spotK); iniW(s, L"punto_minimo", c.spotMin); iniW(s, L"version", 20);
    }
    iniFlush();
}
static void switchSys(int s) {
    if (s == gSys) return;
    gCfgSys[slotOf(gSys)] = cfg; gSys = s; cfg = gCfgSys[slotOf(s)];
}

# Retro Perceptual: documento técnico

Versión 1.0.0-beta.5 · diciembre de 2026 · [English](technical.md)

## Resumen y cadena de procesamiento

Retro Perceptual (versión 1.0.0-beta.5) reproduce la cadena física que formaba la imagen en un televisor o monitor CRT: genera la señal eléctrica de cada consola, la pasa por el cable y por los circuitos del televisor y la dibuja con un haz de electrones medido. Cada etapa tiene una ecuación, una fuente o un supuesto declarado. Las versiones que cita el texto («desde la versión 52») son números de compilación; la 1.0.0-beta.1 es la compilación 115, la 1.0.0-beta.2, la 117, la 1.0.0-beta.3, la 123, la 1.0.0-beta.4, la 134, y la 1.0.0-beta.5, la 148; la 1.0.0-beta.6, en preparación, va en la 155.

El procesamiento ocurre por píxel nativo de la consola, en muestras de señal, y solo al final se lleva a los píxeles del monitor. Las etapas, en orden:

1. **Consola:** cada píxel se convierte en señal con el reloj de píxel y la fase de color reales de esa consola (compuesto), o en Y/C (S-Video) o RGB.
2. **Cable y separador:** la tele separa brillo y color con filtro de muesca o filtro peine.
3. **Decodificador:** filtros de brillo y color, corrección de apertura (realce), demodulación con los ejes del chip de la tele, nivel de negro, curva del tubo (gamma).
4. **Haz:** punto gaussiano de tamaño medido que crece con la corriente, modulación de velocidad (SVM), líneas de barrido que salen del alto del punto.
5. **Tubo:** fósforos y blanco del tubo, halación del vidrio, limitador de corriente.
6. **Tiempo:** campo a campo en 480i, barrido del haz opcional, retraso mínimo y adelanto de cuadros.

Cada etapa toma la salida de la anterior.

Unidades usadas en todo el documento: fsc = 3.579545 MHz (subportadora NTSC); "línea" = separación entre líneas de un campo de 240 líneas; L = luz lineal con el blanco = 1.

## Señal de cada consola

Cada consola se modela con su reloj de píxel y con cuántos ciclos de subportadora caben en una línea y en un cuadro; de eso sale la fase del color en cada muestra, y de la fase salen el dot crawl y los bordes de color.

**Fase de la subportadora** en la muestra k de la línea ℓ, con spc = muestras por ciclo de color, s = avance por línea (parte fraccionaria de los ciclos por línea) y φ = fase del cuadro:

```latex
\phi(k,\ell) = 2\pi\left(\frac{k}{\mathrm{spc}} + \ell\, s + \varphi_{\text{cuadro}}\right)
```

**Codificación compuesta** (consolas con RGB interno), con la matriz de la norma:

```latex
Y = 0.299R + 0.587G + 0.114B,\quad U = 0.492(B-Y),\quad V = 0.877(R-Y)\\
S = Y + U\sin\phi + V\cos\phi
```

Se usan 8 muestras por píxel nativo (4 o 2 en modos anchos); en 480i cada fila pertenece a su campo.

**Fase en 480i (compilación 135, revisión de [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88)).** Las sincronías horizontales no se interrumpen: la media línea va en la sincronía vertical, así que cada línea con imagen empieza en un número entero de líneas y su fase es 0 o 1/2 ciclo, nunca 1/4 o 3/4. El segundo campo (filas impares) va 263 líneas después del primero, y un cuadro de color de dos campos (525 líneas) avanza 525 × los ciclos por línea: 1/2 con 227.5 (cuadros A a 0° y B a 180°, [Poynton](https://poynton.ca/notes/video/Four-field_NTSC_sequence/index.html)). Antes el programa avanzaba 0.75 por cuadro y ponía el segundo campo a +1 línea; con 227.5 la diferencia era el movimiento de los puntos, y en el 480i de la Super Nintendo (227⅓) la fase de las filas impares quedaba mal (1/3 en vez de 2/3).

| Consola | Reloj de píxel | Ciclos por línea → avance s | Fase por cuadro | Fuente o supuesto |
| --- | --- | --- | --- | --- |
| Super Nintendo | 1.5 fsc (3.0 en alta resolución) | 1364/6 = 227.33 → 1/3 | alterna 0 y 1/3 (línea corta cada 2 cuadros) | Temporización del PPU (4 ciclos maestros menos en la línea 240) |
| NES | 1.5 fsc (8 pasos de reloj de color por píxel, 12 por ciclo) | 341 puntos = 227⅓ → 1/3 | alterna 0 y 2/3 | [nesdev: NTSC video](https://www.nesdev.org/wiki/NTSC_video) |
| Mega Drive / Master System | 1.875 fsc (modo de 320) o 1.5 fsc (modo de 256 y SMS) | 3420 ciclos maestros / 15 = 228 → 0 | 0 (fija) | [Hoja técnica y foro gendev](https://segaretro.org/Sega_Mega_Drive/Technical_specifications) |
| PlayStation | 15 / divisor del modo (4 a 10) × fsc | 3412.5 / 15 = 227.5 → 1/2 | 1/2 | Reloj de video 53.69 MHz = 15 fsc; 3412.5 ciclos por línea medidos en hardware (psx-spx, pcsx-redux; [Mednafen](https://grok.dragonflybsd.org/source/xref/dports/emulators/mednafen/mednafen/src/psx/gpu.cpp?a=true): 63.55456 µs por línea = 227.497 ciclos). Hasta la compilación 134, 3413 (227.53), que hacía que los puntos se arrastraran. La subportadora va amarrada al reloj del GPU: en las placas PU-7 a PU-18 la genera el propio GPU (pata 145 del de 160 patas, 154 del de 208) y en las posteriores y la PSone sale de IC204, que con un solo cristal (14.318 MHz = 4 fsc en NTSC) da los relojes del CPU, del GPU y del color ([psx-spx, pinouts](https://psx-spx.consoledev.net/pinouts/); para las PU-8 y PU-18 también [nfggames](https://nfggames.com/forum2/index.php?msg=46266)). Por eso los 227.5 son exactos y el patrón solo se invierte cada cuadro, sin caminar. Las divisiones del IC204 NTSC no están publicadas. El arrastre del que se habla en foros sale de consolas con un oscilador de color añadido, que corre libre ([psxdev](https://www.psxdev.net/forum/viewtopic.php?p=18634)); en ese hilo, nocash dice que el reloj de color de Sony no va en sincronía con el GPU, sin medidas y en contra de psx-spx, y no se toma |
| Nintendo 64 | 3.4 fsc (640) o 1.7 fsc (320) | 227.5 → 1/2 | 1/2 | Reloj de video 48.68 MHz = 13.6 fsc, un punto cada 4 |
| PlayStation 2 | ancho × 54/2560 MHz | 3432 / 15.09 = 227.5 → 1/2 | 1/2 (también en 480i, por cuadro de color) | Reloj del GS 54 MHz (4 × 13.5 MHz) |
| PC con CGA | 4 fsc (medio punto de 14.318 MHz) | 228 → 0 | 0, decodificador enganchado a la ráfaga de la CGA | Modelo medido de reenigne (el de DOSBox) |
| Sega Saturn | 2 fsc (modo de 352) o 2 × 61/65 = 1.877 fsc (modo de 320); el doble en 704 y 640 | 455 puntos (352) o 427 puntos (320) = 227.5 → 1/2 | 1/2 | Reloj de 28.636 MHz (8 fsc), y en 320 el PLL lo pasa por 1708/1820 = 61/65 = 26.874 MHz ([Spritesmind](https://gendev.spritesmind.net/forum/viewtopic.php?p=33449); [Sega Retro](https://www.segaretro.org/Sega_Saturn/Technical_specifications): 1708 relojes por línea); un punto cada 4. Hasta la compilación 134, 26.847 MHz (7.5 fsc) y 227.73 ciclos |
| GameCube | ancho × 13.5/640 MHz (3.77 fsc en nativo) | 858 muestras = 227.5 → 1/2 | 1/2 (también en 480i) | Frecuencia de muestreo de video estándar, 13.5 MHz |

**NES:** la consola no tiene RGB. El núcleo FCEUmm entrega el número de color (tono 0–15, nivel 0–3, 3 bits de énfasis) y el programa genera la onda cuadrada del chip 2C02 con los voltajes medidos de nesdev, normalizados con el negro en 0.312 V y el blanco en 1.100 V:

| Nivel | Bajo | Alto | Bajo con énfasis | Alto con énfasis |
| --- | --- | --- | --- | --- |
| 0 | −0.107 | 0.386 | −0.152 | 0.239 |
| 1 | 0.000 | 0.670 | −0.071 | 0.462 |
| 2 | 0.305 | 1.000 | 0.173 | 0.741 |
| 3 | 0.721 | 1.000 | 0.508 | 0.741 |

La onda está en alto cuando frac(x + tono/12 + 1/24) < 0.5 (tono 0 siempre alto; 13–15 siempre bajo; 14–15 a nivel 1). La ráfaga de color es el tono 8: el decodificador gira 75° para que caiga en 180°. Verificado: los 12 tonos coinciden con el decodificador de referencia de nesdev (30° por tono).

**Control automático de color (ACC), desde la versión 64:** la tele ajusta la ganancia del color para que la ráfaga, ya filtrada (solo su fundamental), mida 40 IRE. La ráfaga de la NES es una onda cuadrada de 0.148 a 0.524 V: su fundamental mide 0.376 × 4/π = 0.479 V p-p, o 0.608 en unidades de negro a blanco (0.312 a 1.100 V). La ráfaga normal equivale a 40/92.5 = 0.432 en esas unidades (negro en 7.5 IRE, blanco en 100), así que el color de la NES se multiplica por 0.432/0.608 = 0.712 en compuesto, S-Video, RGB y píxeles crudos. El decodificador de referencia de nesdev normaliza con voltajes fijos y deja esta corrección como opcional (y la calcula sobre la onda cuadrada, no sobre su fundamental). Supuesto declarado: el contraste de la tele lleva el blanco de la NES a 1; si la tele escalara el brillo por el sincronismo, la ganancia sería otra (0.60). Pendiente de comprobar con fotos de una tele real.

**Auditoría de unidades (versión 64):** con las barras SMPTE al 75 %, el codificador da el brillo y la croma p-p de la norma con una diferencia máxima de 0.05 IRE, y fases con menos de 0.6° de diferencia (redondeo de los coeficientes). Los 16 voltajes de la NES coinciden con nesdev con una diferencia máxima de 0.0004. Los 18 sombreadores se compilan antes de cada versión con DXC, el compilador de Microsoft, con las reglas de HLSL 2018 (las mismas que FXC).

**Super Nintendo de 2 chips y 1CHIP.** En la placa SHVC-CPU-01 no hay condensadores de filtro entre el chip de video (S-PPU2) y el codificador: solo dos transistores seguidores por color. Lo lento es la salida del propio chip. Desde la compilación 135 (revisión de [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88), con las capturas de osciloscopio de [Chris Covell](https://www.chrismcovell.com/gotRGB/snesblur.html)), lo lento depende del nivel al que se va, no de si sube o baja: los saltos a negro, blanco o un primario puro son rápidos (de negro a blanco ~113 ns, de blanco a negro ~90 ns, salir del gris 87–120 ns, del 10 al 90 %) y los que terminan en un nivel intermedio, lentos (de negro a gris 335–382 ns, de blanco a gris 277–337 ns; Covell: de negro a gris medio, unos 0.6 µs hasta asentarse). Las placas de un solo chip, unos 20 ns. Un píxel dura 186 ns. El programa lo modela por color, antes del codificador, como un primer orden con la constante del nivel de destino; la forma de la curva entre los extremos y el gris medio es supuesta:

```latex
o_{k} = o_{k-1} + (c_k - o_{k-1})\,\bigl(1 - e^{-\Delta t/\tau(c_k)}\bigr),\qquad \tau(c) = \tfrac{1}{2.197}\bigl[100 + (330 - 100)\cdot 4c(1-c)\bigr]\ \mathrm{ns}
```

Resultado: 100 ns del 10 al 90 % hacia los extremos y 330 ns hacia el gris medio (93 y 326 ns medidos en el programa, por el muestreo); un píxel después queda el 1.7 % o el 29 % del salto. Hasta la compilación 134: 100 ns de subida y 250 de bajada fijos (lo que suavizaba de más los bordes a negro y de menos los que llegan a un gris). La casilla «Super Nintendo de 1 chip» quita esta estela. El codificador de la 1CHIP no tiene datos publicados: se usa el mismo de la de 2 chips.

**Sega Saturn.** Codificador Sony CXA1645M; por compuesto, con trampa en el brillo (ver abajo). En 352 de ancho, el reloj es justo 2 fsc: una trama de un píxel cae en la subportadora y sale como un color fijo, sin arcoíris. En 320 (1.877 fsc, casi como la Mega Drive en 320) la trama hace arcoíris.

**Trampa del CXA1645 (Saturn y PlayStation, por compuesto).** La [hoja de datos](https://wiki.console5.com/tw/images/2/2f/CXA1645P-M.pdf) pide, cuando se usa la salida compuesta, un condensador o un condensador y una bobina en serie entre el pin YTRAP (17) y tierra; no afecta a la salida Y del S-Video. Valores recomendados para NTSC: L = 68 µH, C = 28 pF (los que se usan en la Saturn). Con una resistencia de fuente supuesta de 1.5 kΩ (la hoja de datos no da la del pin YTRAP: los 1.5 kΩ que lista son del pin SYNC IN; también admite un solo condensador de 30 a 68 pF en lugar del circuito LC):

```latex
H(f) = \frac{jX}{R_s + jX},\qquad X = 2\pi f L - \frac{1}{2\pi f C},\qquad R_s = 1.5\ \mathrm{k\Omega}
```

| Frecuencia | 1 MHz | 2 MHz | 3 MHz | 3.58 MHz | 5 MHz |
| --- | --- | --- | --- | --- | --- |
| Brillo | −0.3 dB | −2.0 dB | −8.4 dB | −28 dB | −5.1 dB |

Saturn: se suponen los valores recomendados (no se encontraron los de la placa). PlayStation, desde la compilación 135 (revisión de [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88)): la PU-18 (SCPH-5500/5501/5503) monta L507 = 33 µH (lista de partes de su [manual de servicio](https://archive.org/details/scph-5500-5501-5502-5503_202109)) y C523 = 62 pF (leído por beans en ese manual; en el escaneo consultado no se lee): resuena en 3.52 MHz, −3 dB en 1.41 MHz, −6.0 a 2 MHz, −16.3 a 3 MHz y −35 en la subportadora. Las PlayStation siguientes cambian de chip: la PU-22 y la PU-23 (SCPH-7500/9000) usan un ROHM BH7240AKV-E2 con L507 = 56 µH y C523 = 33 pF ([manual de la SCPH-9000](https://psx.arthus.net/docs/service_manuals/service_manual_scph_9000_3rd_ed.pdf); 47 µH en las SCPH-9002), y las últimas PU-23 y la PSone, un CXA2106R; no se modelan aparte. Hasta la versión 50 este documento decía que la Saturn no tenía trampa; eso solo vale para S-Video.

**Codificador de cada consola, por compuesto:**

| Consola | Codificador | Trampa del brillo | En el modelo |
| --- | --- | --- | --- |
| Mega Drive 1 | Sony CXA1145 | LC paralelo de la placa (100 µH, 18 pF) y condensador de 180 pF a tierra | Sí, ajustada a una captura real (ver abajo) |
| Mega Drive 2 | CXA1145, CXA1645, KA2195 o MB3514 según la revisión | Depende de la placa | Se usa la del modelo 1 |
| Saturn, PlayStation | Sony CXA1645 (PS1 posteriores: BH7240, CXA2106) | LC serie en el pin YTRAP | Saturn: valores recomendados (supuesto); PS1: los de la PU-18 (33 µH, 62 pF) |
| Nintendo 64 (NUS-CPU-01 a 04) | Rohm BA7242F (ENC-NUS) | El chip no tiene pin de trampa | Sin trampa |
| Super Nintendo | Nintendo S-ENC (BA6592F) | No documentada | Sin trampa (coincide con las fotos de la WEGA) |
| PS2, GameCube, N64 posteriores | Chips propios sin hoja de datos pública | Desconocida | Sin trampa |

**Los demás codificadores (1.0.0-beta.3).** Las hojas de datos dan como valor típico la norma. El [Sony CXA1645](https://consolemods.org/wiki/images/1/10/CXA1645.pdf) (Saturn, PlayStation) pone el color de las barras rojo, verde y azul en 104°, 241° y 347° (norma: 103.5°, 240.7° y 347.1°), con amplitudes relativas 3.16, 2.95 y 2.24 (la proporción de la norma, 0.632 : 0.589 : 0.447) y ±10° y ±10 % de tolerancia. Ese margen es de cada unidad, no de cada modelo de consola: el codificador ideal del programa es el típico de las hojas, no una simplificación. Lo que sí distinguía a cada consola (filtros, retraso entre brillo y color, componentes de la placa) no viene en esas hojas y solo se modela donde hay datos: las trampas de la Mega Drive, la Saturn y la PlayStation y los bordes de la SNES de 2 chips.

**GameCube.** La interfaz de video saca muestras a 13.5 MHz, 858 por línea. Se trata como la PS2: fase invertida en cada línea, imagen 4:3 (o 16:9 con el modo de la tele, ver «Punto del haz»).

**Resolución interna (PS1, N64, PS2):** la consola dibuja a 2× o 4× y cada bloque X×X se promedia en un píxel nativo antes del cable; el tramado de 4×4 se aplica a escala nativa (PS1 por opción del núcleo, N64 con un parche en Angrylion, PS2 "Unscaled").

**Mega Drive 1: lo que ablanda (compilación 135, revisión de [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88)).** No es el chip: la [hoja de datos del CXA1145](https://consolemods.org/wiki/images/3/3d/CXA1145.pdf) da 5.0 MHz para Y. Es el condensador de 180 pF a tierra de la placa (C32, «180PF 50V CH» para la versión NTSC-S, la del CXA1145, en la lista de partes del [manual de servicio de la Mega Drive II](https://consolemods.org/wiki/images/b/b5/Sega_Genesis_Model_2_VA0_Service_Manual.pdf) con CXA1145; que la Mega Drive 1 lleve el mismo es supuesto) con las resistencias del camino, R47 = 1.2 kΩ y R55 = 1 kΩ (misma lista): pasabajos de primer orden, R = 545 Ω, fc = 1.62 MHz. La trampa se reajusta para que el total siga dando los −19 dB a 3.36 MHz de la captura de una consola real (Rt = 4718 Ω, antes 2.1 kΩ). Total: −1.5 dB a 1 MHz, −3 dB a 1.52 MHz (beans: 1.42), −4.6 a 2 MHz, −10.9 a 3 MHz (antes −2.4 a 2 MHz y −10 a 3 MHz con la trampa sola).

**Limitaciones:** solo NTSC; el codificador de cada consola se trata como ideal, salvo las trampas del brillo de la tabla anterior y el condensador de la Mega Drive 1; el ancho visible y los bordes dependen de lo que entrega cada núcleo.

**Atari 2600 (desde la versión 56).** El chip de video (TIA) genera la señal directamente, con un desfasador digital de quince ángulos para el color. Cada punto dura un ciclo del reloj de color (3.579545 MHz) y cada línea tiene 228 ciclos exactos, así que la fase no avanza ni por línea ni por cuadro: los puntos de color quedan quietos. La consola solo tenía salida de RF, con el modulador dentro, y el programa arranca así. El núcleo (Stella) entrega cada punto dos veces (320 de ancho) con su paleta estándar, que se vuelve a codificar en la cadena. Se apagan el filtro NTSC y la mezcla de cuadros de Stella, porque el P22 se apaga en milisegundos y no mezcla un cuadro con el siguiente.

**Dreamcast (desde la versión 56).** Salía por compuesto, S-Video o RGB a 15 kHz, y por VGA a 31 kHz. El modelo usa la salida de tele a 480i. Del codificador no hay datos publicados, así que va sin trampa en el brillo, y su reloj se toma como la frecuencia de muestreo de video estándar (13.5 MHz para 640 puntos, 227.5 ciclos de color por línea), igual que la GameCube. El perfil de tele es el de finales de los 90: peine, modulación de velocidad y cañón mejorado.

**Arcade (desde la versión 56).** Las máquinas no usaban una tele, sino un monitor RGB de 15 kHz. Se toma el Wells-Gardner K7000, el más usado a finales de los 80. Según el manual del fabricante tiene fósforo P22, de 15.1 a 16.8 kHz, ancho de banda de 12 MHz típico (-3 dB) y subida en menos de 50 ns. Como solo tiene entrada RGB, no hay separador de color, realce de bordes ni modulación de velocidad.

Los juegos verticales se ven como en la máquina: el monitor iba girado dentro del mueble, así que la imagen del tubo se rota en pantalla y las líneas de barrido quedan verticales.

Supuestos del arcade:

- El punto del haz es el medido en la tele, porque los tubos de arcade eran de tele.
- La imagen llena los 52.6 µs visibles de la línea, porque el núcleo no informa el reloj de píxel de cada placa (CPS-2: 8 MHz para 384 puntos; Neo Geo: 6 MHz para 320).

**PC Engine / TurboGrafx-16 (desde la versión 57).** El chip de video (HuC6260) cuenta 1365 ciclos de un reloj maestro de 21.477 MHz por línea, o sea 227.5 ciclos de color, así que la fase se invierte en cada línea. Saca puntos a 5.37, 7.16 o 10.74 MHz (1.5, 2 o 3 veces la subportadora). Desde la compilación 135 (revisión de [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88)), cuadros de 263 líneas: el bit 2 del registro de control del HuC6260 cambia entre 262 y 263 líneas, la mayoría de los juegos usa 263 y [MAME](https://github.com/mamedev/mame/blob/master/src/devices/video/huc6260.cpp) arranca en 263. Con 263, la fase se invierte en cada cuadro. El núcleo no informa ese bit. Hasta la compilación 134, 262 líneas (fase fija). La TurboGrafx-16 solo traía salida de RF, y así arranca. El núcleo entrega la paleta RGB del chip y la codificación la hace la cadena.

**Sega 32X (desde la versión 57).** Sigue los tiempos de la Mega Drive. La 32X mezcla su imagen con el RGB de la consola y lo pasa por su propio codificador, un Rohm hecho a medida sin hoja de datos, así que va sin trampa en el brillo.

**Commodore 64 (desde la versión 57).** El VIC-II NTSC tiene un reloj de puntos de 8.18 MHz (16/7 de la subportadora), 520 puntos por línea (227.5 ciclos de color) y 263 líneas, así que la fase avanza medio ciclo por cuadro. En los modos anchos el núcleo entrega cada punto dos veces: 32/7 de la subportadora por píxel entregado (hasta la compilación 134 se usaba 8/7, un error de 4×). Además de RF y compuesto, tenía brillo y color separados para el monitor 1702, equivalentes a S-Video. Arranca por RF.

**Naomi y Atomiswave (desde la versión 57).** Corren en el mismo núcleo del Dreamcast. La Naomi saca 640 × 480 progresivo a 31 kHz, y su interruptor DIP 1 elige 15 o 31 kHz. El mueble Naomi Universal traía un monitor de 29" a 31 kHz. El punto se calcula como en los monitores de PC: FWHM = 1.3 × la separación entre píxeles.

Supuestos de la Naomi:

- Ancho de banda del monitor: 30 MHz.
- Área visible: 520 × 390 mm.
- Tiempos: los de VGA (25.175 MHz).

**Ventana de Windows (compilación 120; Archivo → «Pasar una ventana por la tele…»).** No es una consola: cualquier ventana abierta (un navegador con YouTube, un reproductor de video, otro programa) entra a la cadena como si lo fuera. Se captura con Windows.Graphics.Capture (Windows 10 1903 o posterior), aunque otra ventana la tape, y se entrega como la salida de un reproductor de DVD: 704 muestras activas por línea a 13.5 MHz (la frecuencia de muestreo de video estándar, imagen 4:3), 480 líneas entrelazadas y 59.94 campos por segundo. Cada muestra promedia el área de la ventana que le cae, como un escalador; una ventana que no es 4:3 queda con franjas negras, como un DVD en una tele 4:3. Un video de 24 o 30 cuadros se reparte solo en los campos, como hacían los reproductores. El color no se convierte: entra en RGB y el codificador NTSC aplica sus coeficientes, como en un reproductor real. Tiene ajustes propios y parte con los mismos valores de fábrica que la PS2 y la GameCube. Límites: el sonido lo da el programa capturado y llega uno o dos cuadros antes que la imagen; el video con protección anticopia y, en muchos equipos, el video a pantalla completa del navegador salen en negro, porque Windows no los entrega a la captura.

## Cable y separación de brillo y color

Con compuesto, brillo y color viajan mezclados y la tele los separa; cómo los separa decide cuánto dot crawl y cuántos bordes de color se ven. Con S-Video llegan separados (Y y C) y con RGB llegan los tres colores directos: no hay separador ni decodificador.

**Filtro de muesca (teles de la época de NES, Mega Drive y Super Nintendo).** El color se toma con un paso de banda de 2 a 4 MHz centrado en 3.0 MHz (ganancia 1 en fsc). Al brillo se le quita solo una trampa estrecha de ±0.31 MHz alrededor de fsc (ancho tomado de una patente de RCA):

```latex
C = \mathrm{BP}_{2\text{–}4\,\mathrm{MHz}}(S),\qquad Y = S - \mathrm{BP}_{\pm 0.31\,\mathrm{MHz}}(S)
```

Lo que la trampa deja pasar de las bandas laterales del color queda en el brillo: son los puntos del dot crawl en los bordes. Los pasos de banda son gaussianas moduladas a fsc (σ = 0.1325 / ancho en µs, corte de −3 dB en ±ancho).

**Filtro peine de 2 líneas (teles de gama alta de los 90).** El color sale de la diferencia con la línea anterior del mismo campo:

```latex
C = \tfrac12\left(S_\ell - S_{\ell-1}\right),\qquad Y = S - C,\qquad g = \tfrac12\left(1 - e^{-i2\pi s}\right)
```

La ráfaga de referencia pasa por el mismo filtro, así que la tele se engancha al color girado: el demodulador compensa el giro arg(g) y la ganancia 1/|g|. Lo que queda del color en el brillo es |cos(π s)| de su amplitud:

**Filtro peine de 3 líneas (teles de los 2000, como las Sony WEGA FS).** Usa la línea de arriba y la de abajo; su ganancia es real, sin giro de fase:

```latex
C = \tfrac{1}{4}\,(2S_n - S_{n-1} - S_{n+1}),\qquad \text{color que queda en el brillo} = \tfrac{1}{2}\,(1 + \cos 2\pi s)
```

| Consola | Avance s | Color en el brillo, peine de 2 líneas | Peine de 3 líneas | Separador |
| --- | --- | --- | --- | --- |
| N64, PS2, GameCube, Saturn, PlayStation, PC Engine | 1/2 | 0 % | 0 % | El de la tele elegida |
| Super Nintendo, NES | 1/3 | 50 % | 25 % | El de la tele elegida |
| Mega Drive, CGA | 0 | 100 % (el peine borraría el color) | 100 % | Muesca, sin opción |

El separador lo pone el perfil de tele elegido (sección «Perfiles de tele»). Desde la versión 38, la Super Nintendo y la NES pasan por el peine de la tele: [crtdatabase](https://crtdatabase.com/crts/sony/sony-kv-32s45) documenta muchos puntos con peines de 2 líneas en 240p por compuesto. La Mega Drive sigue con muesca: su fase se repite en cada línea y un peine adaptable se queda en su muesca. Los peines reales eran adaptables y su lógica no está publicada, así que el modelo es el peor caso.

**Peine adaptable (compilación 127).** Las teles con peine no lo usaban a ciegas: donde la línea vecina tenía otro color, pasaban a la muesca. Una lógica publicada es la de Raytheon ([US 5,663,771](https://patents.google.com/patent/US5663771A/en), 1997): en cada punto compara el color que da el peine con el de un simple paso de banda, en amplitud y en fase, y si el del peine es mayor o va en otra fase lo trata como «ilegal» y usa el otro, con un fundido entre los dos. El programa hace eso: estima amplitud y fase de los dos demodulando unos dos ciclos de subportadora (ventana de Hann, sin el brillo medio), corrige la ganancia compleja del peine y funde con k = sat((1.25 − r)·4) · sat((cos Δ − 0.5)·2), donde r es la razón de amplitudes y Δ el desfase. La patente no da umbrales: el 25 % y los 60° son estimados (D). Efecto: en un borde horizontal entre dos colores, o entre color y gris, el peine ya no deja color falso en la línea vecina; en zonas parejas el peine sigue entero, así que los puntos de la SNES y la NES en 240p (que el peine no detecta como error) se quedan, como en las teles reales. **Por tele (compilación 128):** solo se enciende donde hay fuente. Hoy es solo la KV-32XBR48: un peine 3D cae a su peine de líneas cuando la imagen cambia ([manual de entrenamiento de Sony](https://www.manualslib.com/manual/2874453/Sony-Kp-43t70.html?page=16): peine 2D con retardos de 1H y 2H, más peine de cuadro). Para las demás teles con peine no se encontró si el suyo se adaptaba, así que quedan con el peine fijo, que es la matemática sin supuestos; la casilla «Peine adaptable» permite probar la otra opción y marca la tele como modificada a mano.

**Panasonic CT-27SF35 (compilación 128).** Antes tenía muesca, sin fuente. Su [manual de servicio](https://archive.org/details/ct27sf35w) (chasis AMEDP323) trae un esquema «Comb Filter», y la [CT-27SF25W](https://crtdatabase.com/crts/panasonic/panasonic-ct-27sf25w), con la misma jungla AN5308NK, usa el peine digital de 2 líneas Panasonic MN8284. Se supone el mismo peine (C).

Comparado con fotos de una Sony WEGA KV-27FS210 con una SNES 1CHIP, el separador (muesca, peine de 2 o de 3 líneas) casi no cambia el arcoíris del pasto en Super Ghouls'n Ghosts: el exceso que quedaba venía del ancho de banda del color (abajo).

**Anchos de banda del receptor.** Brillo 4.2 MHz; color 0.8 MHz en las teles de consumo y 1.3 MHz en los monitores PVM y BVM, cada uno con dos etapas RC en cascada (respuesta causal, que arrastra en el sentido del barrido, con el retardo medio compensado):

```latex
h(t) = \frac{t}{\tau^2}e^{-t/\tau},\qquad f_c = \frac{0.6436}{2\pi\tau}
```

El 0.8 MHz es el ancho típico de demodulación de color en la [hoja de datos de un jungla, el NTE7150](https://web.archive.org/web/2023/https://www.nteinc.com/specs/7100to7199/pdf/nte7150.pdf) (de 0.5 a 1.5 MHz). Con fotos de la WEGA por S-Video, el color fino del pasto respecto al RGB era ×0.8 en la tele real; con 1.3 MHz el programa daba ×1.1 y con 0.8 MHz da ×0.84. Que un monitor de estudio deje pasar 1.3 MHz es un supuesto.

**Limitaciones:** por RF se modelan la banda del canal y la nieve (sección siguiente), pero no la pérdida de sincronía, el apagado del color ni las barras de algunos moduladores; la parte adaptable de los peines no está (peor caso); el brillo de 4.2 MHz es de norma y el color de 0.8 MHz es el típico de una hoja de datos, no de un receptor medido.

## Conexión por RF (antena o coaxial)

Desde la versión 52 el cable puede ser RF: el compuesto de la consola pasa por su modulador de RF y entra por la antena de la tele, en el canal 3 o 4 (1 o 2 en Japón). Antes de llegar al separador de brillo y color, el programa le aplica dos cosas que tienen datos: la banda del canal y la nieve.

**Banda del canal.** Los moduladores de RF limitan la entrada de video a 4.2 MHz, con una respuesta de ±1 a 1.5 dB. En la tele, la pendiente de Nyquist del filtro de frecuencia intermedia (FI) deja el video plano tras demodular, y la trampa del sonido corta a 4.5 MHz. El demodulador Philips TDA9885 da -3 dB en 3.95 MHz con su trampa de 4.5 MHz. Respuesta usada, de fase lineal, porque las teles igualaban el retardo de grupo del filtro de FI:

```latex
H(f) = \begin{cases} 1 & f < 3.8\ \mathrm{MHz} \\ \cos\!\left(\dfrac{\pi}{2}\,\dfrac{f - 3.8}{0.8}\right) & 3.8 \le f \le 4.6\ \mathrm{MHz} \\ 0 & f > 4.6\ \mathrm{MHz} \end{cases}
```

Medido en el filtro que usa el programa (ventana de Hann): 0 dB hasta 3.58 MHz, -1.5 dB en 4.08 MHz (borde superior del color), -3.1 dB en 4.2 MHz y -14 dB en 4.5 MHz.

**Nieve.** Es ruido blanco del receptor. Se suma a la señal antes del filtro del canal, se genera nuevo en cada cuadro y pasa por el separador de la tele, así que también ensucia el color. Su nivel se elige como relación portadora/ruido en RF. Los cuatro valores son los que el TASO asoció a sus grados de calidad de imagen, que aquí quedan solo como referencia de a qué recepción correspondía cada uno:

| Grado | RF | Video | Ruido eficaz (blanco = 1) |
| --- | --- | --- | --- |
| Excelente: sin nieve perceptible | 45 dB | 41 dB | 0.0089 |
| Fina: nieve apenas perceptible | 35 dB | 31 dB | 0.028 |
| Pasable | 29 dB | 25 dB | 0.056 |
| Marginal | 25 dB | 21 dB | 0.089 |

La S/N de video (negro a blanco contra ruido eficaz) se toma 4 dB por debajo de la de RF, según la equivalencia del manual de CATV de Jerrold (39 dB de video ≈ 43 dB de RF). Si σ es el ruido por muestra y h el filtro del canal:

```latex
\sigma_{\text{video}} = 10^{-S/N/20} = \sigma\,\sqrt{\textstyle\sum_n h_n^2}
```

Por defecto se usa el grado excelente: una consola conectada con un coaxial corto. Los moduladores comerciales dan de 40 a 60 dB de S/N de video, y la FCC pide 43 dB entre la portadora y el ruido en las redes de cable.

**Lo que no se modela, y por qué.**

- **Saturación del color.** El filtro de FI baja la subportadora de color entre 0.9 dB (EPCOS M3654K) y 2.4 dB (EPCOS M3568M). Pero baja igual la ráfaga de referencia, y el control automático de color de la tele lo compensa.
- **Batido de 920 kHz.** Es el sonido de 4.5 MHz contra el color de 3.58 MHz. Las hojas de datos de los demoduladores lo miden con el sonido de 10 a 24 dB bajo la portadora de imagen, y lo dan de 40 a 64 dB bajo el color: NJM2542 40 dB típico; Philips TDA9808, 64 dB. El batido crece con el nivel del sonido. Con el de un modulador real (unos 15 dB bajo la imagen) y la trampa del sonido de la FI (de 24 a 43 dB más), queda unos 60 a 80 dB bajo el color: invisible. Se veía al desafinar la sintonía fina hacia el sonido, y eso no se modela.
- **Pérdida de sincronía, apagado del color y barras verticales.** La pérdida de sincronía y el apagado del color con señal muy débil, y las barras verticales de algunos moduladores, no se modelan: no encontré mediciones.

## Decodificación de color

La tele demodula U y V con la fase de la ráfaga y los convierte a RGB con los ejes de su chip; por defecto se usan los del Sony CXA2025AS con el eje de EE. UU., que es lo que había en las teles de América.

**Demodulación** (con el giro del peine cuando corresponde):

```latex
U = 2C\sin(\phi + \theta_{\text{peine}}),\qquad V = 2C\cos(\phi + \theta_{\text{peine}})
```

**Matriz a RGB.** Cada diferencia de color se demodula en un eje de ángulo α y ganancia g relativa a B−Y (que vale 2.032 veces U):

```latex
(X - Y) = g \cdot 2.032\,(U\cos\alpha + V\sin\alpha)
```

| Decodificador | R−Y | G−Y | B−Y | Fuente |
| --- | --- | --- | --- | --- |
| Norma NTSC | 90° × 0.56 (1.140 V) | −0.395 U − 0.581 V | 0° × 1 (2.032 U) | Matriz de estudio |
| Sony CXA2025AS, Japón | 95° × 0.78 | 240° × 0.30 | 0° × 1 | [Sony CXA2025AS](https://www.alldatasheet.com/datasheet-pdf/pdf/46738/SONY/CXA2025AS.html), registro AXIS = 0 |
| Sony CXA2025AS, EE. UU. | 112° × 0.83 | 252° × 0.30 | 0° × 1 | Sony CXA2025AS, registro AXIS = 1 |
| Sanyo LA7610 / 7615 / 7625 | 104° × 0.90 | −122° × 0.30 | 0° × 1 | Hoja de datos de Sanyo |
| Philips TDA837x / 884x, matriz de EE. UU. | 100°, ganancia de B−Y | 235° × 0.30 / 1.14 | −10° × 1 | Hoja de datos de Philips (MAT = 1) |
| Sanyo LA76814 | 105° × 0.90 | −118° × 0.30 | 0° × 1 | Hoja de datos de Sanyo |
| Panasonic AN5308NK | 88° × 0.56 | −0.509 (R−Y) − 0.194 (B−Y) | −2.5° × 1 | Hoja de datos de Panasonic |
| Toshiba TB1253AN (JVC serie D), modo 4 | 105° × 0.89 | 240° × 0.34 | 0° × 1 | Hoja de datos de Toshiba (tabla de fase y amplitud), modo de fábrica del AV-27D302 |
| RCA ColorTrak E13169GM (1989), medida | 97° × 0.90 | 257° × 0.30 | 0° × 1 | Colorímetro ([PlainOldPants, foro de libretro](https://forums.libretro.com/t/plainoldpantss-shader-presets/45498/91)); el ángulo de G−Y sale de sus desfases publicados (su texto dice «unos 237°»). Una sola tele (C) |
| RCA CT-100 (1954), demodulador I/Q | 90° × 0.56 (I a 123°, Q a 33°) | −0.395 U − 0.581 V | 0° × 1 | [Kirkwood y Torre, RCA Review, 1954](https://antiqueradio.org/art/THE%20CT-100%20COMMERCIAL%20COLOR%20TELEVISION%20RECEIVER.pdf): ejes de la norma de 1953; I hasta unos 1.5 MHz, Q con un pasabajos de 0.5 MHz |
| Sony CXA1870S (KV-13M20), eje de EE. UU. | 112° × 0.80 | 252° × 0.30 | 0° × 1 | [Hoja de datos de Sony](https://manualmachine.com/sony/cxa1870s/3925000-datasheet), valores típicos con AXIS = 1 (mín. y máx.: ±7° y 0.7 a 0.9); casi el del CXA2025AS |

Regla común: B−Y con la ganancia de la norma (2.032 U); los demás ejes, relativos a él según cada hoja de datos.

Comprobación: el cielo de Super Mario Bros. (color $22 de la NES) sale A679FF con la norma y 5F91FF con el eje americano, casi igual al azul de las paletas tomadas de consolas reales (5C94FC).

**Demodulador I/Q (RCA CT-100, compilación 132).** Las primeras teles a color demodulaban en los ejes I (123°) y Q (33°) de la norma de 1953, con anchos distintos: I hasta unos 1.5 MHz y Q por un pasabajos de 0.5 MHz ([Kirkwood y Torre](https://antiqueradio.org/art/THE%20CT-100%20COMMERCIAL%20COLOR%20TELEVISION%20RECEIVER.pdf); [antiqueradio.org](https://antiqueradio.org/RCACT-100TelevisionDesign.htm)). Los ejes son los de la norma; lo propio es el filtro. El programa gira el croma a I y Q, filtra cada uno con su núcleo y vuelve a U y V; con los dos filtros iguales, el giro de ida y vuelta da exactamente lo mismo que el decodificador de norma (comprobado).

**Negro en 7.5 IRE (desactivado por defecto desde la versión 38.5).** La norma de EE. UU. ponía el negro en 7.5 IRE y una tele calibrada para las emisoras lo esperaba ahí; las consolas lo sacaban en 0 IRE, así que con la casilla activada todo lo que queda debajo se hunde:

```latex
v' = \frac{v - 0.075}{1 - 0.075}
```

En casa, la perilla de brillo se ajustaba a ojo, y los juegos se diseñaban en Japón, donde las teles no tienen ese escalón. Por eso el valor de fábrica es el negro de la consola como negro. Medido con Super Ghouls'n Ghosts contra una foto de una WEGA real, cada zona como fracción del blanco:

| Zona | Con 7.5 IRE | Sin 7.5 IRE | Tele real |
| --- | --- | --- | --- |
| Tierra | 52 % | 64 % | 68 % |
| Tronco grande | 35 % | 48 % | 60 % |
| Árboles del fondo | 5 % | 10 % | 27 % |

La diferencia que queda en lo muy oscuro se atribuye sobre todo a la cámara, que levanta las sombras.

**Curva del tubo:** L = max(v', 0)^γ con γ = 2.4 (ajustable de 2.0 a 2.8).

**Limitaciones:** ocho chips concretos; otras marcas usaban ejes parecidos pero no idénticos. No se modela la corrección de tonos de piel que traían algunos chips. En fotos de una WEGA, todo el color salía girado unos 12° hacia el rojo con S-Video; no se aplica porque su origen (tinte, chip o codificador de la SNES 1CHIP) no se puede separar.

**Perilla de tinte (desde la versión 53).** Todas las teles NTSC tenían un control de tinte para corregir el tono de piel. El circuito corre la fase de la referencia de 3.58 MHz del demodulador. Eso equivale a girar el vector (U, V) alrededor del gris, antes de la matriz del chip:

```latex
\begin{pmatrix} U' \\ V' \end{pmatrix} = \begin{pmatrix} \cos\theta & -\sin\theta \\ \sin\theta & \cos\theta \end{pmatrix} \begin{pmatrix} U \\ V \end{pmatrix},\qquad -50^\circ \le \theta \le 50^\circ
```

Con θ positivo, la piel (a unos 123°) va hacia el amarillo y el verde; con θ negativo, hacia el rojo y el morado. El rango sale de las hojas de datos: Panasonic AN5192K, ±50° típico (de 30 a 65); NTE1890, ±50° como mínimo; los chips Philips con bus I²C, ±40°. En 0 queda en el punto nominal. Se aplica en compuesto, RF y S-Video, pero no en RGB, donde no hay subportadora.

## Perfiles de tele

Cada perfil fija lo que depende de la tele: decodificador, separador, color del tubo, modulación de velocidad, cañón, realce, sobrebarrido, tamaño y ancho de banda del color. Solo se agrega un modelo si hay datos de su chip, su separador y su tubo. La tele por defecto es la Sony KV-27S22.

| Tele | Decodificador | Separador | Color del tubo | SVM | Cañón | Color (MHz) |
| --- | --- | --- | --- | --- | --- | --- |
| Sony Trinitron KV-27S22 (1997; por defecto hasta la compilación 141) | CXA2025AS, EE. UU. | Muesca | 9300 K + 27 MPCD, SMPTE C | No | Típico | 0.8 |
| Sony Trinitron KV-27S25 (1996) | CXA2025AS, EE. UU. | Peine de 2 líneas | 9300 K + 27 MPCD, SMPTE C | No | Típico | 0.8 |
| Sony WEGA KV-27FS (2001-2005) | Norma (medido con fotos) | Peine de 3 líneas | 9300 K + 27 MPCD, SMPTE C | No | Típico | 0.8 |
| Panasonic CT-27SF35 (1998) | Panasonic AN5308NK | Peine de 2 líneas (supuesto C) | 9300 K + 27 MPCD, SMPTE C | Sí | Típico | 0.8 |
| RCA F27676BC / G27681CK | Sanyo LA7610 | Muesca | 9300 K + 27 MPCD, SMPTE C | No | Típico | 0.8 |
| Philips-Magnavox TP2784 | Philips, matriz de EE. UU. | Muesca | 9300 K + 27 MPCD, SMPTE C | No | Típico | 0.8 |
| Sony PVM-20M2U | Norma | Peine de 2 líneas | P-22, D65 (neutro) | No | Mejorado | 1.3 |
| Sony PVM-14M2U (13") | Norma | Peine de 2 líneas | P-22, D65 (neutro) | No | Mejorado | 1.3 |
| Sony PVM-20M4U | Norma | Peine de 2 líneas | SMPTE C, D65 | No | Mejorado | 1.3 |
| Sony BVM-20F1U / D20F1U | Norma | Peine de 2 líneas | SMPTE C, D65 | No | Mejorado | 1.3 |
| JVC AV-27D302 (serie D, 2001) | Toshiba TB1253AN, modo 4 | Peine de 3 líneas | 9300 K + 27 MPCD, SMPTE C | No | Típico | 0.8 |
| Sony Trinitron KV-32XBR48 (1997, 32") | CXA2025AS, EE. UU. | Peine 3D, como 3 líneas | 9300 K + 27 MPCD, SMPTE C | Sí | Típico | 0.8 |
| Commodore 1084S (monitor, 1988, 13") | Philips TDA4570 (norma) | Muesca | 9300 K + 27 MPCD, SMPTE C | No | Típico | 0.8 |
| RCA ColorTrak E13169GM (1989, 13") | Medida (97°, 257°) | Muesca | Fósforos y blanco medidos | No | Típico | 0.8 |
| RCA CT-100 (1954, 15") | I/Q de 1953 (norma) | Muesca | Fósforos de 1953, iluminante C | No | Típico | 1.5 (I); Q 0.5 |
| Sony Trinitron KV-13M20 (1996, 13") | CXA1870S, EE. UU. | Muesca | 9300 K + 27 MPCD, SMPTE C | No | Típico | 0.8 |

Los ajustes se aplican por capas: la señal de la consola (fija), sus valores de fábrica, el perfil de tele encima y, al final, los retoques a mano. «Valores de fábrica» vuelve a las dos primeras capas más la tele elegida; si se toca algo del perfil, la tele aparece como «modificada a mano». Todos los perfiles dejan el negro en 0 IRE (ver «Negro en 7.5 IRE»).

La KV-27S22 tiene el mismo jungla y el mismo tubo (A68KZJ50X) que la KV-27S25, pero solo entrada de antena y compuesto, sin chip de peine. La WEGA usa ejes de norma porque, con fotos de una KV-27FS210 por S-Video y por RGB, la norma reproduce los colores con la mitad de error que los ejes americanos. Queda fuera, por falta de datos del chip, la Sony KV-34XBR960 de 1080i.

**Teles agregadas en la 1.0.0-beta.3 (compilación 119).** Cada una entra con los datos de su chip; lo que falta va como supuesto.

* **JVC AV-27D302 (serie D, 2001).** Jungla Toshiba TB1253AN, peine digital de 3 líneas Toshiba TC90A53N y tubo de ranuras de 0.87 mm (crtdatabase). La [hoja de datos de la TB1253AN](https://cdn.sunthar.com/documents/shared/6ba60dee-f5af-44d4-a7ca-c068df2883c7-TOSHIBA_1253AN_DS_JP.pdf) da cuatro matrices de color elegibles por bus, cada una con dos atenuaciones. El [menú de servicio del AV-27D302](https://www.manualslib.com/manual/772834/Jvc-Av-27d302.html?page=8) trae de fábrica CD MATRIX 003, R Y GAIN 001 y G Y PHAS 001: el modo 4 con las dos atenuaciones, R−Y a 105° × 0.89 y G−Y a 240° × 0.34. Sin modulación de velocidad, porque no figura en ese menú. Supuesto: el blanco frío de consumo. No se modela el realce de bordes verticales de su peine.
* **Sony Trinitron KV-32XBR48 (1997, 32").** El mismo CXA2025AS de la KV-27S25, con el eje de EE. UU. La modulación de velocidad no se puede apagar ni en el menú de servicio (sector.sunthar.com). Su peine digital 3D usa el cuadro anterior, pero en 240p la fase del color no se invierte de cuadro a cuadro y un peine adaptable trabaja con líneas; supuesto: peine de 3 líneas. Supuesto: rejilla de 0.90 mm, el paso publicado del tubo A80JYV10X del PVM-3230, de la misma familia que su A80JYV50X.
* **Commodore 1084S (1988, monitor de 13").** Chasis Philips CM8500. La versión NTSC decodifica con la Philips TDA4570, según el esquema del 1084. Su [hoja de datos](https://rcl-radio.ru/wp-content/uploads/2014/09/TDA4570.pdf) da ejes a 90° y una relación (R−Y)/(B−Y) de 0.79 típica (0.71 a 0.87), que es la de la norma (0.701 / 0.886): ejes de norma, documentados. Sin peine. Máscara de ranuras de 0.42 mm, que solo se ve con la lupa. Supuestos: sobrebarrido, ancho de banda del color y punto de una tele normal.
* **RCA ColorTrak Remote E13169GM (1989, 13").** Medida con colorímetro por PlainOldPants (foro de libretro): sin filtro peine, ejes de demodulación medidos (R−Y 97° × 0.90, G−Y 257° × 0.30), fósforos y blanco medidos (rojo 0.599/0.356, blanco unos 9300 K). La máscara no consta: se supone la de ranuras de 0.42 mm del 1084S, también de 13". Es la única tele del programa con datos medidos de una unidad real (C).
* **RCA CT-100 (1954, 15"), compilación 132.** La primera tele a color fabricada en serie. Tubo 15GP22 de máscara plana y placa de fósforo aparte del vidrio frontal ([Early Television](https://www.earlytelevision.org/Deksnis/the_15gp22.html)): imagen de 11½ × 8⅝" con los extremos redondeados y 195 000 ternas de puntos ([National Radio Club](https://nationalradioclub.org/articles/tm10a/); [patente US 2,896,109](https://patents.google.com/patent/US2896109A/en)). Decodificador I/Q (arriba), trampa de la subportadora en el brillo (muesca) y retardo de Y de 1 µs; banda del croma de 2.4 a 5.0 MHz ([Kirkwood y Torre](https://antiqueradio.org/art/THE%20CT-100%20COMMERCIAL%20COLOR%20TELEVISION%20RECEIVER.pdf)). Fósforos de 1953 con su persistencia (ver Color del tubo y Cola larga del fósforo) y blanco del iluminante C, el de la norma de 1953 ([Early Television](https://www.earlytelevision.org/ct-100_color_setup.html); [VideoKarma](https://videokarma.org/showthread.php?p=3094312)). Supuestos: máscara de puntos de 0.62 mm, sacada del número de ternas (D); punto del haz típico del programa (no se encontró dato); realce y SVM apagados (no constan); curva del tubo, la de las demás teles. No se modelan los extremos redondeados de la imagen ni los bordes de color por convergencia, que variaban con cada aparato. Ninguna consola se jugó en una CT-100: es una referencia histórica.
* **Sony Trinitron KV-13M20 (1996, 13"), compilación 136.** La Trinitron chica de habitación, elegida porque su rejilla se ve a pantalla completa en una pantalla de 1080 (3.27 píxeles por terna, dibujada a 3). Chasis BA-3 con jungla CXA1870S y tubo A34JBU70X o A34JBU10X ([crtdatabase](https://crtdatabase.com/crts/sony/sony-kv-13m20)). El CXA1870S trae trampa de croma, sin peine ni salida de modulación de velocidad ([hoja de datos](https://manualmachine.com/sony/cxa1870s/3925000-datasheet)): sin peine y sin SVM. Supuestos: blanco y fósforos de consumo, punto del haz y realce típicos.

**Comparación con fotos de una KV-27S22 por RGB (versión 89, sin cambios).** La [guía de Sunthar](https://sector.sunthar.com/guides/crt-rgb-mod/sony-kv-27s22.html) muestra el mod: el S-Video entra por el selector IC1261 (Mitsumi MM1311A) con brillo y color separados, sin trampa de color, y el RGB entra por las patas 17 a 20 del CXA2025AS, la entrada del menú en pantalla, después del decodificador y del realce de nitidez. Sus fotos de Super Mario World, Super Metroid, Mega Man X y Sonic, puestas junto a capturas del programa con el mismo perfil y cable, coinciden en colores, líneas de barrido y sobrebarrido. Quedan dos diferencias abiertas:

- La tele se ve más nítida de lado a lado. El programa limita el RGB a 4.2 MHz por canal, un supuesto: la hoja de datos del CXA2025AS no da respuesta en frecuencia para la entrada RGB.
- El programa marca más el espacio entre líneas en zonas claras, y el resplandor alrededor de figuras brillantes. Las fotos no sirven para medirlo: los blancos están saturados (254 de 255), lo que ensancha lo brillante.

Se necesitan fotos sin sobreexponer, idealmente del 240p Test Suite, o el ancho de banda de la entrada RGB del jungla, antes de cambiar algún valor.

**Máscara de cada perfil (datos de la rejilla).** Tipo de máscara y paso de la terna de cada tubo, los que usa la rejilla de fósforo:

| Perfil | Tubo | Máscara | Paso | Estado |
| --- | --- | --- | --- | --- |
| Sony PVM-20M2U | [M49KGH11X](https://crtdatabase.com/crts/sony/sony-pvm-20m2u) | Rejilla de apertura | 0.40 mm | Dato del folleto de Sony de la serie ([PVM-20M2MD](https://ConsoleMods.org/wiki/images/b/bb/PVM-20M2MD_PVM-14M2MD_Brochure.pdf)) |
| Sony PVM-14M2U | [M34KBE11X](https://crtdatabase.com/crts/sony/sony-pvm-14m2u) | Rejilla de apertura | 0.25 mm | Dato |
| Sony PVM-20M4U | [M49LCB20X (HR Trinitron)](https://crtdatabase.com/crts/sony/sony-pvm-20m4u) | Rejilla de apertura | 0.31 mm | Dato |
| Sony BVM-20F1U | Super fine pitch Trinitron | Rejilla de apertura | 0.30 mm | Dato del [manual de Sony](https://caraudio.manualsonline.com/manuals/mfg/sony/bvm_14f5u_14f5e.html?p=8) |
| Sony KV-27S25 y KV-27S22 | [A68KZJ50X](https://crtdatabase.com/crts/sony/sony-kv-27s22) | Rejilla de apertura | sin dato | Referencias: Trinitron curva de 27" posterior, 0.75 mm ([KV-27S46](https://crtdatabase.com/crts/sony/sony-kv-27s46)); PVM-2530 de 27" "fine pitch", 0.73 mm |
| Sony WEGA KV-27FS | [M68LNH050X (FD Trinitron)](https://crtdatabase.com/crts/sony/sony-kv-27fs210) | Rejilla de apertura | sin dato | Más fina que las Trinitron curvas de 27" ([KV-27FS12](https://crtdatabase.com/crts/sony/sony-kv-27fs12)) |
| Panasonic CT-27SF35 | [M68LNK161X](https://crtdatabase.com/crts/panasonic/panasonic-ct-27sf35) | Ranuras | sin dato | Referencias de 27" con ranuras: 0.87 mm (Samsung, [CT-27G6](https://crtdatabase.com/crts/panasonic/panasonic-ct-27g6e)), 0.80 mm ([Hitachi 27CX01B](https://crtdatabase.com/crts/hitachi/hitachi-27cx01b)) |
| RCA F27676BC | [A68ADT27X01](https://crtdatabase.com/tubes/a68adt27x01) | Ranuras | sin dato | Igual que arriba |
| Philips-Magnavox TP2784 | [A68AJB82X](https://crtdatabase.com/crts/philips-magnavox/philips-tp2784-c101) | Ranuras | sin dato | Igual que arriba |
| JVC AV-27D302 | A68QDN891X (Samsung) | Ranuras | 0.87 mm | Dato (crtdatabase) |
| Sony KV-32XBR48 | A80JYV50X | Rejilla de apertura | 0.90 mm | Supuesto: el del A80JYV10X del PVM-3230, de la misma familia |
| Commodore 1084S | Philips M34EAQ | Ranuras | 0.42 mm | Dato (crtdatabase); solo con la lupa |
| RCA ColorTrak E13169GM | sin dato | Ranuras | 0.42 mm | Supuesto: la del 1084S, también de 13" |
| RCA CT-100 | 15GP22 | Puntos en triángulo | 0.62 mm | Supuesto: 195 000 ternas ([TM-10A](https://nationalradioclub.org/articles/tm10a/)) en la imagen de 292 × 219 mm (área por terna 0.866 × paso²); a 1600 líneas de pantalla las filas reales quedan a 2.26 píxeles y se dibujan a 2 (−12 %, ver Máscara de puntos) |
| Sony KV-13M20 | A34JBU70X | Rejilla de apertura | 0.60 mm | Dato de una sola fuente: crtdatabase lo publica para la [KV-13TR28](https://crtdatabase.com/crts/sony/sony-kv-13tr28), con el mismo tubo; a 1080 líneas de pantalla da 3.27 píxeles por terna |

Los monitores profesionales tienen el paso publicado; las teles de consumo no. Las tres de ranuras necesitan otra forma: columnas de ranuras verticales cortadas por puentes horizontales y desplazadas media ranura entre columnas vecinas, así que la luz no forma franjas continuas como en el Trinitron. El paso de los tubos de consumo no está publicado: se usan los supuestos de la tabla, por confirmar con hojas de datos de los tubos o fotos macro con escala. El largo de ranura y de puente sale de patentes (abajo).

**Brillo de la rejilla (versiones 92 y 100).** En el tubo cada franja recibe la energía de toda la terna y brilla unas tres veces más; un monitor no puede subir un subpíxel por encima de su máximo. La versión 91 dejaba la imagen a un tercio del brillo. La 92 subía la ganancia de cada píxel hasta que su canal más fuerte tocaba el máximo, igual en los tres canales. Medido en capturas a pantalla completa (fila de franjas R, G, B):

| Juego | Versión 91 | Versión 92 | Ganancia |
| --- | --- | --- | --- |
| Super Mario World, cielo | 169, 190, 180 | 225, 255, 233 | \~2× (el verde toca 255) |
| Sonic, cielo | 20, 31, 195 | 28, 42, 255 | \~1.8× (el azul toca 255) |
| Mega Man X, piso verde | 18, 50, 15 | 36, 86, 33 | 2.9× (completa) |

Esa ganancia aplanaba lo claro. Con K el pico de la rejilla (unas 3 veces el promedio), todo canal por encima de 1/K salía con el mismo pico: unos 0.33 de luz lineal, un 60 % en valores de pantalla. Se perdían las degradaciones y el detalle en lo claro; eran las zonas quemadas de Street Fighter II con la rejilla de arcade.

La versión 100 baja el contraste de la rejilla en lo claro en vez de recortar. Con m la rejilla en cada píxel (promedio 1, pico K), c el canal más fuerte del píxel y d la profundidad de la rejilla:

```latex
L = c\,\bigl(1 - d + d\,m\bigr), \qquad d = \min\!\left(1,\ \frac{1/c - 1}{K - 1}\right)
```

El promedio de luz queda exacto en todos los niveles y el pico de las franjas toca justo el máximo del monitor. Hasta c = 1/K la rejilla está entera; en el blanco puro desaparece. Con la Sony (3 píxeles por terna, K = 3):

| Luz del canal más fuerte (lineal) | Profundidad de la rejilla | Luz promedio | Pico de la franja |
| --- | --- | --- | --- |
| 0.10 | 100 % | 0.10 | 0.30 |
| 0.30 | 100 % | 0.30 | 0.90 |
| 0.50 | 50 % | 0.50 | 1.00 |
| 0.70 | 21 % | 0.70 | 1.00 |
| 1.00 | 0 % | 1.00 | 1.00 |

Un CRT mostraba las franjas también sobre el blanco. Eso pide luz por encima del blanco de referencia, que solo da una salida HDR; dentro de la lupa se muestran bajando la exposición (ver «Pausa y lupa»).

**Salida HDR (compilación 111; experimental, sin probar en un monitor HDR real).** Apagada por defecto. Si está encendida y Windows tiene el HDR activo en ese monitor, la presentación pasa a scRGB (luz lineal en coma flotante, 1.0 = 80 nits). El blanco de la imagen queda en B nits (200 por defecto) y H = pico / B es cuánto más da el monitor; el pico es el que informa Windows (DXGI), con 1000 nits si no informa nada. La rejilla usa el mismo cálculo de arriba con H en lugar de 1:

```latex
d = \min\!\left(1,\ \frac{H/c - 1}{K - 1}\right)
```

Con H ≥ K (por ejemplo, 200 nits de blanco en un monitor de 1000, H = 5 y K = 3) la rejilla queda entera hasta el blanco puro: luz promedio 1.0, pico de la franja 3.0 veces el blanco. En el barrido del haz (F8), cada punto emite hasta H veces el blanco durante 1/H del tiempo, así que la luz total no cambia y la imagen no pierde brillo. Las capturas, las grabaciones y los videos exportados se calculan aparte en SDR. Estos números salen de un modelo en Python del mismo cálculo; en pantalla no se han medido.

**Qué perfiles llevan rejilla.** A pantalla completa en el panel de 16" (píxel de 0.135 mm), una imagen de 27" se reduce a ×0.52: las teles de 27" (paso de 0.73–0.87 mm) dan unos 2.9–3.4 píxeles por terna y se pueden dibujar; los monitores profesionales (0.25–0.40 mm) dan 1.6–2.1 y solo producirían moiré, y a su distancia de uso la máscara tampoco se veía. La rejilla calcula los píxeles por terna con el tamaño de la imagen en píxeles y el del tubo en mm, y se apaga por debajo de unos 2.5. Las Sony llevan franjas continuas; Panasonic, RCA y Philips, ranuras con puentes desplazadas media ranura.

**Monitores vintage del programa.** Píxeles por terna a pantalla completa en el panel de 16" (1600 píxeles de alto sobre la altura visible del tubo; en máscara de puntos, la terna horizontal es 0.87 veces el paso publicado):

| Monitor | Máscara y paso | Píxeles por terna | Rejilla |
| --- | --- | --- | --- |
| Arcade 15 kHz (Wells-Gardner K7000, 19") | Ranuras; el tubo variaba (Zenith, RCA). 19" de Zenith: 0.74 mm ([A48ACB32X](https://crtdatabase.com/crts/zenith/zenith-a19a02d)) y 0.81 mm ([A48ACB02X](https://crtdatabase.com/crts/zenith/zenith-se1911w)) | \~4.1–4.5 | Sí, la que mejor se dibuja |
| Naomi (Nanao MS-2932, 29") | Tubo Toshiba A68KJU96X, paso no publicado. El de la MS-2930/2931 (A68KZN696X): ranuras, 0.80–0.96 mm horizontal y 0.75 mm vertical ([NEC 4PG](https://crtdatabase.com/crts/nec/nec-multisync-pg-2740-4pg)) | \~3.1 | Sí, con el dato de su pariente como supuesto |
| IBM 5153 (CGA) | Puntos, 0.38 mm ([crtdatabase](https://crtdatabase.com/crts/ibm/ibm-5153)) | \~2.9 en horizontal, \~1.7 entre filas | Solo con la lupa: las filas del panal no caben a tamaño normal |
| IBM 8513 | Puntos, 0.28 mm | \~2.5 | Solo con la lupa |
| IBM 5154 (EGA) | Puntos, 0.31 mm (IBM) | \~2.3 | Solo con la lupa |
| NEC MultiSync 3D | Puntos, 0.28 mm | \~2.0 | Solo con la lupa |
| Sony Multiscan 15sf | Rejilla, 0.25 mm | \~1.9 | Solo con la lupa |
| Sony Multiscan 15sf hipotético (compilación 144) | Rejilla ajustada a la imagen (supuesto) | 3 exactos | Siempre, nítida |
| IBM 5153 hipotético (compilación 145) | Puntos de 2 × 2 píxeles en triángulo (supuesto) | 6 por terna en la fila, filas cada 2 | Siempre, nítida |

**Sony Multiscan 15sf hipotético (compilación 144).** Todos los valores del 15sf (área visible, punto, ancho de banda, blanco de 9300 K + 27 MPCD) y solo la rejilla supuesta: 3 píxeles exactos por terna con la imagen de ahora, como la tele hipotética. A 1600 líneas de imagen equivale a unos 0.40 mm de paso en un tubo de 213 mm de alto, contra los 0.25 mm reales: más gruesa, pero se ve en cualquier resolución. Ningún monitor de PC real dibuja su máscara por debajo de unas 1700 líneas de imagen. 
**IBM 5153 hipotético (compilación 145).** Todos los valores del 5153 (CGA a 15 kHz, colores RGBI, área visible, punto, ancho de banda) y solo la máscara supuesta: puntos cuadrados de 2 × 2 píxeles de un solo color, que rotan rojo, azul y verde en la fila, con cada fila de puntos corrida medio punto (1 píxel): la disposición en triángulo de un tubo de puntos. Todos los píxeles quedan encendidos de un solo color, así que es nítida y cada color concentra la luz 3 veces, como la rejilla de 3 píxeles (los puntos redondos con negro entre ellos, como los de los perfiles reales, necesitarían unas 6). El paso de puntos queda en unos 3.46 píxeles: 0.40 mm a 1600 líneas de imagen en los 183 mm de alto del 5153, contra los 0.38 mm reales (el real necesita 1676 líneas para dibujarse). Supuestos: el tamaño, que cambia con la imagen; el triángulo un 15 % más alto de lo que debe (filas cada 2 píxeles en vez de 1.73), y los puntos cuadrados en vez de redondos. Con la lupa (compilación 146) se dibujan redondos, en las mismas posiciones y con negro entre ellos (60 % del área cubierta, como los perfiles reales): los cuadros son lo que cabe de esos puntos en los píxeles de la pantalla. No se hizo un NEC hipotético: el 15sf hipotético ya cubre la VGA y el paso del NEC (0.28 mm) quedaría lejos del hipotético.

En la Naomi, las filas de ranuras (0.75 mm) quedan cerca de la separación entre líneas a 480 líneas (unos 0.86 mm): puede salir moiré vertical, que en el tubo real también podía verse.

**Geometría típica de la máscara de ranuras (supuesto común a todos los perfiles de ranuras).** De patentes de fabricantes de tubos: paso vertical de las ranuras de 0.6 a 1.0 mm en tubos de tele ([US6570310](https://patents.google.com/patent/US6570310)); puente de 0.142 mm con paso vertical de 0.595 mm, una relación puente/paso de 0.24–0.25 ([US6781301](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6781301)); columnas vecinas desplazadas media ranura ([US6570310](https://patents.google.com/patent/US6570310)). Valores elegidos: paso vertical 0.75 mm (el medido en el tubo de la Nanao MS-2930), puente 0.2 del paso (0.15 mm), desplazamiento de medio paso. En la pantalla de 16" un 27" da ranuras de unos 2.9 píxeles de alto y un puente de unos 0.6 píxeles: el puente se dibuja como oscurecimiento parcial según el área que cubre en cada píxel.

**Textura de la rejilla: matriz negra e hilos del Trinitron.** Entre franja y franja de fósforo hay grafito negro. En pantallas de franjas, el ancho del fósforo y el de la matriz negra están en una relación de aproximadamente 3:2 ([US5682079](https://patents.google.com/patent/US5682079)); en un tubo plano, 150 µm de fósforo y 103 µm de negro en el centro ([US6972515](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6972515)). Es decir, el fósforo ocupa un 60 % de cada tercio de terna. La luz total no cambia (el brillo medido de la tele ya la incluye): solo se concentra más. Con un píxel por franja, como en un panel de 16" de 2560 × 1600, el píxel promedia fósforo y negro y la imagen queda igual; la matriz negra solo se ve cuando caben unos 5 píxeles o más por terna (arcade de 19" en ese panel, o pantallas de más resolución), y entonces se dibuja por área cubierta. Otro ejemplo de ranuras: paso horizontal 0.7 mm, vertical 0.9 mm, puente 0.13 mm, con el paso vertical elegido según la separación entre líneas para evitar moiré ([US4186326](https://patentimages.storage.googleapis.com/9b/27/c0/3ebe9e34e52fa4/US4186326.pdf)). Hilos amortiguadores del Trinitron: en los tubos grandes, dos hilos horizontales a la misma distancia uno del otro y de los bordes, que frenan la vibración de la rejilla ([manual de formación Sony CTV-25](https://www.manualslib.com/manual/1173519/Sony-Ctv-25.html?page=11)); según repairfaq, que habla sobre todo de monitores, suele haber uno por debajo de 15", dos entre 15" y 21" y hasta tres por encima, y se ven como líneas muy finas en las imágenes claras ([repairfaq](https://www.repairfaq.org/sam/crtfaq.htm)). Son de tungsteno, de 10 a 30 µm de diámetro ([US5382871](https://patents.google.com/patent/US5382871), [US4682965](https://patents.google.com/patent/US4682965)). Implementados en la compilación 140, solo para la tele hipotética de rejilla (casilla «Hilos amortiguadores», activada por defecto): dos hilos a 1/3 y 2/3 del alto, de 25 µm. Su sombra se dibuja por área cubierta: con 27" a 1600 líneas quita cerca de un 10 % de luz en una sola fila, y a diferencia de la rejilla no se desvanece en el blanco. Se dibujan dos, como dice el manual de Sony para sus teles. Supuestos: la posición a tercios (el manual dice «a la misma distancia» sin medidas) y el grosor de 25 µm (dentro del rango de las patentes). No se añaden a los perfiles Sony reales porque no se encontró la posición de los hilos de cada tubo.

**Rejilla por perfil, implementada (versión 93).** Los píxeles por terna salen de la imagen en píxeles y del tubo en mm (alto visible = 0.6 × diagonal visible); no hace falta el tamaño físico del monitor. Bajo 2.5 píxeles por terna se apaga. La terna y el paso de las ranuras se redondean a píxeles enteros para no producir franjas falsas; dentro de la terna cada píxel muestra el área de fósforo que le cae encima (60 % del ancho, matriz negra entre franjas) y, en las ranuras, lo que dejan los puentes (0.2 del paso vertical de 0.75 mm, desplazados media ranura entre ternas). El promedio de la luz es el de la imagen sin rejilla; la ganancia adaptativa usa el píxel más cubierto del patrón. Resultado a pantalla completa en el panel de 16": Sony de 27", 2.9 → 3 píxeles; Panasonic, RCA y Philips, 3.1 → 3 con ranuras de 3 píxeles; arcade de 19", 4.3 → 4; Naomi, 3.1 → 3; PVM, BVM y monitores de PC, apagada. Pendiente: los hilos amortiguadores del Trinitron (posición sin confirmar).

**La rejilla en la lista de teles (compilación 137).** F3 calcula con el alto de la imagen del último cuadro (o del monitor, antes del primero) cómo sale la rejilla de cada tele con estas mismas reglas, y lo pone al final de su nombre: nítida si la terna cae en un número entero de píxeles múltiplo de 3 (cada color en píxeles enteros), visible si se dibuja sin alinear, solo con la lupa si no cabe. Las máscaras de puntos nunca dan píxeles enteros por color. Debajo, la elegida con sus píxeles por terna y el alto mínimo de imagen en que se dibuja.

**Tele hipotética (compilación 138; antes «Ninguna en particular»; por defecto desde la 142, en instalaciones nuevas, por ser la única que dibuja la rejilla en cualquier resolución).** Los valores propios de cada consola y una rejilla de apertura cuyo paso se calcula con el alto del tubo en la imagen de ahora: paso = 3 × (0.6 × diagonal) ÷ alto en píxeles, o sea 3 píxeles exactos por terna, un píxel por color. Con 27": 1.14 mm a 1080 líneas, 0.77 mm a 1600, 0.57 mm a 2160 y 0.29 mm a 4320. Es un supuesto declarado, no un modelo: el paso cambia con el tamaño de la imagen y, a 1080, queda más grueso que el de cualquier tele de 27". El control «Tamaño de la tele» sigue decidiendo solo el desenfoque del ojo. Con la lupa se ve la misma máscara, ampliada. **Commodore 1084S hipotético (compilación 143; en la 140 a 142, «tele hipotética de ranuras» con el perfil de cada consola).** Todos los valores del Commodore 1084S de la tabla (TDA4570 con los ejes de la norma, muesca sin peine, tubo M34EAQ con blanco de 9300 K + 27 MPCD, 13"), y solo la máscara supuesta: ranuras de 3 píxeles por terna y 6 de alto (el doble de la terna), con el 20 % de puente y media ranura de corrimiento en ternas alternas, el patrón de ladrillos. Es lo que dibuja el 1084S real a 1600 líneas (0.42 mm → 3.39 px, redondeado a 3; 0.75 mm → 6.06 px, a 6); el hipotético lo mantiene en cualquier resolución, también en 1080, donde la máscara del real no cabe. El paso en mm cambia con el tamaño de la imagen: es lo único supuesto. Es el último de la lista.

**Máscara de puntos (compilación 133).** La de la RCA CT-100 y la de cuatro monitores de DOS van en filas cada medio paso, mucho más juntas que el paso horizontal. Para que el dibujo no lata contra los píxeles de la pantalla se redondea a píxeles enteros. Dibujarla a su tamaño real con muestreo por área deja franjas de moiré del 5 al 7 % de brillo (calculado a 2560 × 1600), así que se dibuja redondeada si las filas quedan en 2 píxeles o más y el redondeo cambia el tamaño un 15 % como mucho, en filas y en la terna horizontal; si no, solo con la lupa. El registro anota el error de cada caso. La CT-100: a 1440 y 2160 líneas de pantalla, −2 %; a 1600, −12 %; a 1080, +31 % (apagada). Los monitores de DOS: a 2160 líneas, el 5153, el 5154 y el 8513 (de −11 a +9 %); el NEC, solo con la lupa.

**Pruebas de la rejilla por perfil (versiones 93 y 94).** Sony (franjas, 3 píxeles): igual que la versión 92. Panasonic por RGB (ranuras, 3 píxeles): cortes cada 3 filas, desplazados 1.5 filas entre ternas; sin moiré (el cielo de Super Mario World promediado en bloques de 6 filas varía solo entre 61.9 y 63.0). Arcade, Street Fighter II (ranuras, 4 píxeles): rojo, verde en dos píxeles, azul; puentes cada 4 filas, desplazados 2; los canales sumados por terna conservan el color. Brillo del blanco frente a la imagen sin rejilla: Sony 33 %, Panasonic 27 %, arcade 22 % (en la terna de 4 píxeles el rojo y el azul se concentran en un píxel y la ganancia tiene que bajar más); aceptable a la vista, con algunas zonas que se ven quemadas. Desde la versión 94 la rejilla es un solo ajuste para todos los sistemas, encendida por defecto; se apaga sola donde no aplica.

## Monitores de PC

Con los juegos de DOS la imagen no pasa por una tele sino por un monitor de PC; el programa trae cinco modelos reales y la salida compuesta de la CGA. El juego elige la resolución; el monitor decide cómo se ve: tamaño del punto, separación de las líneas, ancho de banda y tamaño de la pantalla.

**El punto.** Los fabricantes no publicaban el tamaño del punto, pero lo ajustaban con una regla medida: el ancho al 50 % del punto dividido por la separación entre píxeles a la resolución para la que está hecho el monitor (RAR). El NIDL midió doce monitores de los 90: de 1.0 a 2.1 en el centro, y "en un monitor típico se ajusta entre 1.2 y 1.3" ([NIDL ADA361066](https://web.archive.org/web/2024/https://apps.dtic.mil/sti/pdfs/ADA361066.pdf)). Se usa 1.3, igual en horizontal y en vertical, con el mismo crecimiento con la corriente que en la tele:

```latex
\mathrm{FWHM} = 1.3\,\frac{\text{ancho visible}}{N_{\text{monitor}}},\qquad \sigma = \frac{\mathrm{FWHM}}{2.3548}
```

**Doble barrido.** A 31 kHz, los modos de 200 líneas se dibujan en 400: cada fila del juego son dos líneas, a ±1/4 de fila, cada una con la mitad de su energía. El monitor CGA trabaja a 15.7 kHz y dibuja 200.

| Monitor | Pantalla visible | Resolución del monitor | Punto (FWHM) | Líneas de 320 × 200 | Hueco en blanco | Ancho de banda |
| --- | --- | --- | --- | --- | --- | --- |
| IBM 5153 (1983, CGA RGBI) | 244 × 183 mm (supuesto: 12") | 640 | 0.50 mm | 200, a 0.92 mm | 81 % | 16 MHz (supuesto) |
| IBM 5154 (1984, EGA) | 244 × 183 mm (supuesto: el del 5153) | 640 × 350 | 0.50 mm | 200, a 0.92 mm | 81 % | 16.257 MHz (el reloj del modo 2, según IBM) |
| IBM 8513 (1987, VGA) | 212 × 155 mm | 640 × 480 | 0.43 mm | 400, a 0.39 mm | 5 % | 30 MHz (supuesto) |
| NEC MultiSync 3D (1990, por defecto) | 264 × 198 mm (13") | 1024 × 768 | 0.34 mm | 400, a 0.50 mm | 56 % | 45 MHz |
| Sony Multiscan 15sf (1994, Trinitron) | 285 × 213 mm | 1024 × 768 físicos | 0.36 mm | 400, a 0.53 mm | 56 % | 60 MHz (supuesto) |

En 640 × 480 el hueco en blanco baja a 32 % en el NEC y el Sony, y a 1 % en el 8513. Un monitor hecho para más resolución que la del juego deja ver más las líneas; el 8513, hecho justo para VGA, casi no las muestra.

**Color y vidrio.** Blanco de 9300 K + 27 MPCD y fósforos de la hoja de datos de un tubo de monitor de Philips (M34EAQ: rojo 0.635, 0.340; verde 0.315, 0.600; azul 0.150, 0.060), casi los SMPTE C de la tele de consumo. Halación del 3.5 % (el límite IEC, que es de monitores), con vidrio oscuro del 46 % y el anillo a 17.4 mm del punto (vidrio de \~10 mm, supuesto) escalado al alto de cada pantalla. Sin limitador de corriente: no hay datos de uno de monitor.

**Limitaciones:** el RAR de 1.3 sale de monitores de 21" de finales de los 90 y se aplica también al 5153 y al 8513; los anchos de banda del 5153, el 8513 y el Sony no se publicaron; la máscara de puntos y la rejilla de apertura no caben a tamaño normal en un panel de 2560 × 1600 y solo se dibujan dentro de la lupa; la cámara lenta del haz no funciona con la tele por compuesto de la CGA.

**IBM 5154 (EGA, desde la versión 53).** Es un tubo de 13" con máscara de 0.31 mm y dos modos, que el monitor elige por la polaridad de la sincronía vertical:

- **Modo 1:** 16 colores, 640 × 200, a 15.75 kHz. El programa lo trata como el 5153: sin doble barrido, a 14.318 MHz.
- **Modo 2:** 64 colores, 640 × 350, a 21.85 kHz, con un reloj de 16.257 MHz.

IBM da 14.318 y 16.257 MHz como «ancho de banda». Se usa el segundo, porque IBM no publica el ancho de banda analógico. Al elegir este monitor, DOSBox arranca con una tarjeta EGA.

Tiempos de la cámara lenta en el modo 2, sacados de los registros estándar del modo 10h:

- 93 caracteres de 8 puntos por línea, o sea 45.77 µs (21.85 kHz), de los que 80 llevan imagen.
- La sincronía horizontal empieza en el carácter 82, así que la imagen llega 88 puntos (5.41 µs) después.
- 366 líneas por cuadro, que dan 59.7 Hz: la misma cifra que publican las tablas de modos.
- La sincronía vertical está en la línea 350, así que la imagen empieza 16 líneas después.

Supuesto: el área visible del 5154 no está publicada, así que se usa la del 5153 (244 × 183 mm), que tiene el mismo tamaño de tubo. Con 350 líneas en 183 mm, el punto (FWHM ≈ 0.50 mm) casi llena el paso entre líneas de 0.52 mm: las líneas se ven poco. En 200 líneas (0.92 mm de paso) se ven tanto como en el 5153.

## Realce de bordes (corrección de apertura)

El realce es el de los chips de las teles: una línea de retardo con tres tomas que sube el brillo alrededor de f0 = 2.5 MHz y no toca lo plano; el valor por defecto, +1 dB en f0, es el centro del control del Sony CXA2025AS.

```latex
h_{\text{ap}} = \left[-\tfrac{k}{2},\; 1 + k,\; -\tfrac{k}{2}\right]\ \text{con tomas a } \pm\tau,\quad \tau = \frac{1}{2f_0}\\
H_{\text{ap}}(f) = 1 + k\left(1 - \cos 2\pi f\tau\right)
```

k se elige para que la respuesta total del brillo (filtro RC de 4.2 MHz por la apertura) valga en f0 lo que pide el control: (1 + 2k) · |H\_RC(f0)| = 10^(dB/20).

| Dato del CXA2025AS | Valor |
| --- | --- |
| Control de nitidez (SHARPNESS) | −8 dB (mínimo), +1 dB (centro), +5.1 dB (máximo) |
| Frecuencia f0 (SHP-F0) | 2.5 MHz (mínimo) a 4.0 MHz |
| Trampa de color en el brillo | −37.5 dB en fsc |

Respuesta total medida en el programa con +1 dB:

| Frecuencia | 1.0 MHz | 2.0 MHz | 2.5 MHz | 3.0 MHz | 3.58 MHz | 4.2 MHz |
| --- | --- | --- | --- | --- | --- | --- |
| Ganancia | +0.6 dB | +1.2 dB | +1.0 dB | +0.3 dB | −1.0 dB | −2.6 dB |

**Limitaciones:** f0 fijo en 2.5 MHz (el chip permite hasta 4.0 MHz; el valor de fábrica no está en la hoja de datos). Relación preimpulso:sobreimpulso 1:1 (el chip permite hasta 5:1; la hoja de datos se contradice sobre el valor inicial). No hay realce en RGB, como en las teles.

## Punto del haz y líneas de barrido

El punto del haz es una gaussiana con el tamaño medido en un tubo de televisor de 27", más alto que ancho, que crece con la corriente de cada cañón; las líneas de barrido no son un ajuste aparte, salen del alto del punto.

**Alcance del modelo.** Es una aproximación del perfil de energía del haz, no una reconstrucción de la óptica electrónica. Un punto real no es exactamente gaussiano ni simétrico, y cambia con el tipo de enfoque (electrostático o magnético), la corriente de cada cañón, la geometría del tubo y la posición en la pantalla: en los bordes se deforma. El modelo usa un solo punto medido en el centro de un tubo de 27", igual para los tres cañones y en toda la pantalla. La máscara de sombra o de apertura se dibuja aparte, como rejilla de fósforo (ver Perfiles de tele).

**Tamaños medidos** en el centro de un tubo de 27" a 4 mA (la corriente de pico de una tele), ancho al 5 % del pico, de la [patente de RCA EP0443582](https://patents.google.com/patent/EP0443582A2/en):

| Cañón | Ancho × alto (mm) | σ ancho (líneas) | σ alto (líneas) |
| --- | --- | --- | --- |
| Típico (anterior) | 2.30 × 3.49 | 0.26 | 0.39 |
| Mejorado | 1.94 × 3.44 | 0.22 | 0.39 |

Conversión: para una gaussiana, el ancho al 5 % = 4.895 σ; la separación entre líneas de un campo de 240 líneas en ese tubo es 1.81 mm (alto visible de 405.6 mm, unas 225 líneas visibles). El cañón «mejorado» es la variante 3 de las cuatro que muestra la patente. El punto es más alto que ancho a propósito: compensa el enfoque vertical de más del yugo autoconvergente.

**Crecimiento con la corriente.** La corriente que cabe en un punto crece con la potencia 8/3 de su tamaño por la carga espacial (Morrell, RCA, 1974), así que el tamaño crece con la potencia 3/8 de la corriente, que es proporcional a la luz de cada cañón:

```latex
\sigma(L) = \sigma_{\text{blanco}} \cdot \max\!\left(L^{3/8},\ 0.35\right)
```

**Haz horizontal:** cada muestra reparte su luz con su propia gaussiana; se conserva la energía. **Haz vertical:** cada línea es un trazo gaussiano que conserva la energía; en lo claro el punto crece y tapa los huecos, en lo oscuro se achica y se ven. Hueco entre líneas en 240p, en luz física sobre la pantalla del tubo:

| Luz | 1.00 | 0.50 | 0.25 | 0.10 |
| --- | --- | --- | --- | --- |
| Hueco | 18 % | 50 % | 80 % | 98 % |

En 480i las líneas de los dos campos se tocan. Un control (0.8 a 1.2) multiplica el tamaño, por la variación entre tubos.

**Modo 16:9 (PS2 y GameCube).** Los juegos panorámicos mandan la misma imagen de 640 de ancho comprimida a lo ancho. Algunas teles 4:3, como las Sony WEGA FV, tenían un modo que encogía el barrido vertical a 3/4. La opción «16:9» de «Proporción» simula ese modo: la imagen queda en franja con su forma correcta, el punto es el mismo y las líneas quedan a 3/4 de su separación. Medidos en líneas, los anchos del punto crecen 4/3, y la halación usa esa geometría.

**Limitaciones:** el mínimo del 35 % es estimado y, desde la compilación 125, se ajusta en F3 (solo encontré datos de monitores: 0.45 mm a 100 µA frente a 0.70 mm a 500 µA, que se encogen menos de lo que da la ley de 3/8: 0.64 contra 0.55). La patente no aclara si los 4 mA son de un cañón o de los tres: los tamaños pueden variar en torno a ±20 %. Solo el centro de la pantalla: no se modela el punto más deformado en los bordes. La máscara de cada tubo se dibuja como rejilla de fósforo (ver Perfiles de tele); a 2560 × 1600, una tele de 27" da unos 3 píxeles por terna.

## Modulación de velocidad del haz (SVM)

Muchas teles de los 90 tenían una bobina auxiliar en el cuello del tubo, alimentada con la derivada del brillo, que mueve el haz en cada borde: se frena del lado claro y se acelera del lado oscuro, así que lo claro se estrecha y gana brillo. Está activada por defecto en PS1, N64 y PS2 (teles de finales de los 90).

**Modelo.** El desplazamiento del haz es proporcional a la derivada del brillo, con limitador; la luz de cada muestra cae donde la dejó el haz desviado, así que la energía se conserva (se redistribuye, no se agrega):

```latex
x(t) = t + D\cdot\operatorname{clamp}\!\left(T_r\,\frac{dY'}{dt},\,-1,\,1\right),\qquad T_r = \frac{0.35}{B_Y}
```

Y' es el brillo en voltaje (L^(1/γ)); T\_r es el tiempo de subida de un borde completo con el ancho de banda del brillo B\_Y, así que un borde de negro a blanco da el desplazamiento máximo.

**Magnitud.** No hay una medición publicada del desplazamiento en pantalla; sí de sus dos factores. El único dato documentado es una bobina de Videocolor/Thomson (patente US 5,223,769): unos 1.7 mm por amperio (al menos 1.7 mm/A según su reivindicación), una corriente máxima de unos 1.3 A y un desvío máximo de unos 2.2 mm, en un tubo de 34" 16:9. Desde la compilación 125 el valor por defecto sale de ese dato y del ancho de cada tele: D = 2.2 mm / ancho visible × 52.6 µs, es decir 0.21 µs en 27" y 0.18 µs en 32" (antes 0.12 µs, de una sensibilidad de "1 a 3 mm/A" y una corriente de "1.4 A" que no aparecen en las patentes). Se ajusta en F3 de 0.05 a 0.30 µs. Las mismas teles lo variaban: un Sanyo lo elige entre 4 niveles en el menú de servicio y otras lo apagan al bajar la nitidez. La patente de Philips añade retardos de unos 70 ns en cada camino de color para que la bobina y el video coincidan; el modelo los alinea exactamente.

**Trampa antes del derivador.** El circuito de Philips (patente US 5,619,279) pone una segunda trampa centrada en la subportadora, de unos −6 dB, antes del derivador, porque el residuo del color desviaba el haz en cada punto:

```latex
Y'_{\text{SVM}} = Y' - 0.5\,\mathrm{BP}_{\pm 0.31\,\mathrm{MHz}}(Y')
```

Medido en el programa: con un residuo típico de color en una zona lisa, el empuje baja de 0.23 a 0.12 (1 = borde de negro a blanco).

**Limitaciones:** D se estima con una sola bobina documentada, no con la medición de un televisor; cada modelo tenía su ganancia. La patente de Philips da la profundidad de su trampa (unos −6 dB; de −3 a −9 dB en la práctica) pero no su ancho: el modelo usa el de la trampa del separador (±0.31 MHz). No se modela la menor eficacia de la bobina en los bordes de pantallas planas.

## Color del tubo

El color del tubo convierte la luz de los fósforos de la tele a los primarios de tu monitor (sRGB), con el blanco que tenía el tubo y sin compensar la adaptación del ojo; por defecto se usa el blanco de las teles de consumo, 9300 K + 27 MPCD.

```latex
M = M_{\text{sRGB}}^{-1}\, M_{\text{fósforos}}(\text{blanco}),\qquad \text{normalizada para que el máximo del blanco sea } 1
```

| Opción | Fósforos | Blanco (x, y) | Uso |
| --- | --- | --- | --- |
| Neutro | sRGB (sin cambio) | D65 | Con luz en el cuarto o en ventana |
| Tele japonesa | SMPTE C | D93: 0.283, 0.298 | Lo que veían los artistas en Japón |
| Tele americana de norma | SMPTE C | D65: 0.3127, 0.3290 | Referencia de estudio |
| Tele de consumo (por defecto) | SMPTE C | 9300 K + 27 MPCD: 0.281, 0.311 | Muchas teles de EE. UU. y Japón |
| RCA ColorTrak de 1989, medida | Medidos: rojo 0.599, 0.356; verde 0.304, 0.594; azul 0.153, 0.066 | 0.280, 0.295 (unos 9300 K) | Una tele real medida con colorímetro (C); el rojo es más anaranjado que el SMPTE C |
| Fósforos de 1953 (RCA CT-100) | Sulfuro, silicato y fosfato: rojo Zn₃(PO₄)₂:Mn 0.674, 0.326; verde Zn₂SiO₄:Mn 0.218, 0.712; azul ZnS:Ag 0.146, 0.052 | Iluminante C: 0.3101, 0.3162 | [Boletín de fósforos de RCA, 1961](http://bitsavers.trailing-edge.com/components/rca/crt/TPM-1508A_RCA_Phosphors_Oct61.pdf); el tubo de 21" de 1955 lista los mismos ([RCA Review](http://earlytelevision.org/pdf/development_of_21_inch_metal_envelope_rca_review_3-55.pdf)). El rojo y el verde quedan fuera de sRGB: se recortan en tu monitor |

Comprobado con colores planos: el blanco D93 sale D0E2FF en sRGB, el de 9300K+27 sale CBEEFF y el D65 queda igual.

**Supuesto de visión:** en pantalla completa y con poca luz, el ojo se adapta a ese blanco en 1 o 2 minutos, como frente a la tele, así que mostrarlo tal cual es lo fiel. Con luz en el cuarto o en ventana, el ojo sigue adaptado al blanco del monitor y se ve más azul de lo que se veía.

**Limitaciones:** los fósforos son los de la norma americana (SMPTE C) para todas las opciones salvo la de la RCA medida; los tubos japoneses usaban fósforos algo distintos (no medidos aquí). No hay una opción con adaptación cromática calculada (por ejemplo con CIECAM02) para quien juega con luz. El negro de un panel IPS (unas décimas de cd/m²) es más claro que el de un CRT en un cuarto oscuro; el programa no lo puede corregir.

## Halación del vidrio y limitador de corriente

Dos efectos del tubo cambian el contraste según la imagen entera: la halación aclara el negro junto a zonas grandes y brillantes (3.5 %), y el limitador de corriente baja toda la imagen cuando la luz media pasa del 47 % del blanco. Ambos están activados por defecto.

### Halación

La luz del fósforo que entra en el vidrio con más del ángulo crítico se refleja entera en la cara de afuera y vuelve a la pantalla en un anillo; el fósforo la devuelve hacia adelante.

```latex
\theta_c = \arcsin(1/n) = 41.1^\circ\ (n = 1.52),\qquad \rho(\theta) = 2t\tan\theta\\
f(\rho) = \frac{2\sin\theta\cos\theta\; T^{\,2/\cos\theta}}{2\pi\rho\; d\rho/d\theta}\quad (\theta > \theta_c)\\
L_{\text{salida}} = \frac{L + h\,(f * L)}{1 + h},\qquad h = 0.035
```

- **Cantidad h = 3.5 %:** en la prueba de la norma IEC (un cuadro negro chico rodeado de blanco) el límite es 3.5 %; un monitor Sony GDM-F520 de 21" midió 3.88 % y uno monocromo 1.8 % ([informes NIDL](https://web.archive.org/web/2024/https://apps.dtic.mil/sti/tr/pdf/ADA415161.pdf)).
- **Forma:** anillo que empieza a 0.043 del alto de la imagen (vidrio de \~10 mm en un tubo de 27") y transmisión del vidrio semitintado T = 0.55 por pasada (patentes: 40–50 % oscuro, 50–60 % semitintado, 80–90 % claro). El 80 % de esa luz cae a menos de 0.08 del alto de la imagen.
- **Normalización:** el blanco lleno no cambia; un negro chico dentro del blanco recibe h / (1 + h), es decir, halación = h.
- **Cálculo:** sobre una copia reducida de la imagen (80 × 60) con el anillo integrado por celda.

**Validez para teles.** Que el vidrio devuelve luz por reflexión interna está demostrado, pero el 3.5 % y la forma del anillo vienen de monitores: no hay mediciones publicadas de halación en televisores de consumo. El valor puede ser distinto en cada tele según el grosor y el tinte del vidrio, y no está validado para ningún modelo concreto.

### Limitador de corriente (ABL)

La tele mide la corriente media del haz y, si pasa del límite, baja el contraste:

```latex
I_{\text{media}} \propto \overline{L}\ \ (\text{media de R, G y B}),\qquad g = \min\!\left(1,\ \frac{0.467}{\overline{L}}\right),\qquad 0.467 = \frac{1.4\ \text{mA}}{4\ \text{mA}\times 0.75}
```

- **Límite 1.4 mA** de corriente media: ejemplo de la [patente de RCA Licensing US 5,313,294](https://patents.google.com/patent/US5313294).
- **4 mA en el blanco:** corriente de pico de los tubos de televisión (3.5 a 4.0 mA).
- **0.75:** fracción del tiempo con imagen (el resto es retorno del haz).
- **Filtro en el tiempo:** constante de 55 ms desde la compilación 126 (patente de Sony US 3,980,822: de 50 a 60 ms, 3 o 4 campos). Antes, 0.1 s estimado.
- **Comprobado:** en la pantalla de selección de estrellas de Mario 64 (luz media \~0.8), el fondo pasó de 247 a 195 en valor de píxel; la luz media quedó en 0.51.

**Limitaciones:** la halación usa datos de monitores; un televisor puede diferir. El grosor del vidrio y su tinte cambian el anillo. El limitador depende de cuánta corriente gastaba el blanco con el contraste que tenía cada tele: con contraste bajo actuaba menos. No se modelan el limitador de brillo (que sube el negro) ni el "respiro" de la imagen por la caída de alta tensión.

## Desenfoque del ojo desde el sofá (experimental, fuera del modelo)

El programa trae una opción, apagada por defecto, que agrega el desenfoque del ojo para que cada línea de barrido tenga en tu retina la misma borrosidad que desde el sofá. Usa la dispersión de línea del ojo de [Westheimer (1986)](https://web.stanford.edu/~wandell/data/isetcam/optics/t_opticsImageFormation.html) y la diferencia entre 2.7 minutos de arco por línea (tele de 27" a 2.3 m) y 6.6 (monitor de 16" a 50 cm).

No forma parte del modelo porque iguala el desenfoque por línea y no por ángulo. Desde el sofá la imagen entera ocupaba en el ojo un ángulo 2.4 veces menor; repartir ese desenfoque en una imagen 2.4 veces más grande lo vuelve visible, y se ve más borroso de lo que se veía la tele. Para ver lo mismo que desde el sofá habría que mostrar la imagen al mismo tamaño angular (unas 6" de diagonal a 50 cm). De cerca se ven las líneas y el punto del haz: es lo que había en el tubo cuando uno se acercaba.

## Tiempo: entrelazado, barrido y retraso

En el tiempo, el programa muestra cada campo de 480i en su momento, puede simular el barrido del haz en monitores de 120 Hz o más, y reduce el retraso con una cola de presentación de un cuadro y, opcionalmente, con el adelanto de cuadros.

**480i campo a campo** (PS1, N64 y PS2, activado por defecto): los núcleos entregan cada campo en su posición (modos "bob"), con el haz del alto de una línea del campo. Sin peines al moverse y con el leve temblor de las líneas horizontales finas del 480i real.

**Barrido del haz (F8, experimental, apagado por defecto).** Simulador de Blur Busters y Timothy Lottes (licencia MIT): con K refrescos del monitor por cuadro del juego, cada punto se enciende cuando el haz pasa por su altura y emite durante un tiempo proporcional a su brillo:

```latex
t_b = y\,K,\qquad \text{luz en el refresco } f_0 = \max\!\big(0,\ \min(t_b + L K g,\ f_0 + 1) - \max(t_b,\ f_0)\big)
```

Con g = brillo (0.7 por defecto). Si se pierden refrescos el barrido se pausa con el mismo brillo, y cada cierto tiempo hay un período de K + 1 refrescos con la misma potencia de luz (contra la retención de imagen del panel).

**Barrido con reloj propio (1.0.0-beta.6, compilación 149, prueba; apagado por defecto).** Casilla «F8 con reloj propio» en F3 (vista avanzada). El haz deja de contar refrescos y lleva su propio reloj, al ritmo exacto de la consola; su posición se mide en cuadros del juego. La emulación sigue al haz: el cuadro siguiente se emula en la vuelta en que el haz va a entrar en él (con el hilo aparte, una vuelta antes). Cada refresco se verá desde el próximo vblank hasta el siguiente y muestra la luz que el haz emitió entre donde se quedó el refresco anterior y ese segundo vblank:

```latex
\text{brillo} = K\left[\max\big(0,\ \min(y + Lg,\ t_e) - \max(y,\ t_s)\big) + \max\big(0,\ \min(y - 1 + L'g,\ t_e) - \max(y - 1,\ t_s)\big)\right]
```

con t_s y t_e en cuadros desde que el haz empezó el cuadro actual, y K = Hz del monitor / cuadros por segundo del juego, que ya no tiene que ser entero (3.993 en 240 Hz con el SNES; 2.4 en 144 Hz). Con el ritmo enganchado la fórmula es la misma, con t_s y t_e en refrescos enteros. Qué cambia:
- El juego va a su velocidad exacta: ya no hace falta engancharlo a K refrescos (el SNES iba un 0.16 % lento).
- Funciona en monitores cuya frecuencia no es múltiplo de la del juego (144, 165 Hz).
- Un refresco perdido ya no repite una franja: el intervalo siguiente es más ancho y repone la luz que faltó.
- La relación no entera cambia sola la posición de las franjas, lo que evita la retención de imagen de los LCD; el truco del refresco extra no se usa en este modo.

Los vblanks se estiman con una rejilla: la espera de la cola termina justo después de cada uno, se redondea a la rejilla y la rejilla se corrige un 2 % por vuelta. En una simulación del ritmo (240, 165 y 144 Hz, con retraso aleatorio de 0.3 a 0.7 ms en la espera), cada refresco mostró un refresco de luz (entre 0.999 y 1.001) y el refresco que sigue a uno perdido, dos; con el hilo aparte y un refresco perdido cada 500, el haz tuvo que esperar al cuadro siguiente 3 a 5 veces en 30 s. Falta probarlo en un monitor real. Aún no compensa la luz de más de un refresco que llega tarde (la etapa 2 del plan) ni funciona con frecuencia variable (la etapa 3). Las bases (Blur Busters experimenta con CRT-VRR por escalado temporal; su especificación pide marcas de tiempo del juego y de cada refresco) están en la investigación del proyecto.

Compilación 153: la anticipación con que se pide cada cuadro se mide (cuántas vueltas tarda en llegar; con la PS1 y adelanto, 4) en vez de ser fija; en la 154 es la mayor de las últimas 60 llegadas sin contar las 2 más lentas, para que un pico suelto del núcleo no la dispare; desde la 155 solo baja si en 3 s ninguna llegada tardó lo de ahora (al bajar enseguida, el cuadro siguiente llegaba tarde y había un parpadeo suelto).

**Franjas enteras (compilaciones 154 a 157; quitadas en la 158).** Con la relación no entera, las uniones entre franjas caen cada cuadro en otra fila (con la PS1 a 59.826 en 240 Hz, 4.011 refrescos por cuadro, suben un 0.3 % de pantalla por cuadro) y se veían como líneas finas que caminan: una fila oscura cerca de la unión reparte su luz entre dos refrescos en una proporción distinta de la de su vecina, y el panel no da exactamente la misma luz total con repartos distintos. Con la casilla «F8 con franjas enteras», cada fila empieza a brillar al inicio del refresco en que pasa el haz (t₀ = t_e − ⌈(t_e − y)K⌉/K en vez de y), así que todas las filas de una franja reparten su luz igual; la luz total no cambia y los puntos claros siguen durando más. El costo: el inicio de cada fila se adelanta hasta un refresco (4.2 ms en 240 Hz) y el borde de la franja deja de ser un degradado. Falta ver en un monitor real si quita las líneas.

**Relación entera dentro del 0.3 % (compilación 156).** En el monitor real las franjas enteras no quitaron la línea (registro de la 155): la causa no es el reparto de luz sino la relación no entera misma. Con 4.011 refrescos por cuadro, las filas que caen en el límite entre franjas se encienden a veces 3 o 5 refrescos después de la vez anterior en lugar de 4, y ese tirón de tiempo se ve como una línea que sube con el límite. Por eso, si el juego está a menos del 0.3 % de un divisor del monitor (el mismo margen del ritmo enganchado), el reloj del haz va a ese divisor exacto: Doom de PS1 corre a 60.000 en vez de 59.826 (+0.29 %, lo mismo que con el ritmo enganchado de la beta 5) y el sonido lo absorbe con su corrección de ±0.5 %. Se suelta si se aleja más del 0.45 %. Fuera de ese margen (un juego PAL a 50 Hz en 240 Hz, 4.8) el juego sigue a su velocidad exacta. Desde la 156 la anticipación usa la llegada más lenta de las últimas 60 (con un tope de 6 vueltas): con la tercera mayor, las 2 más lentas de cada 60 hacían esperar al haz (7 a 24 esperas cada 10 s con Doom). Desde la 157, con la relación entera el haz cuenta refrescos en vez de medir tiempo: con la hora y una frecuencia leída una vez, un 0.01 % de diferencia con la real hacía subir despacio los límites entre franjas. Así el haz queda igual que con el F8 normal. En la prueba de la 156, las líneas claras fijas en los límites salieron con «franjas enteras» marcada; en la 157, sin esa casilla, no se ven ni con el F8 normal ni con el reloj propio (la fórmula del F8 normal es idéntica a la de la beta 5: cada fila recibe la misma luz total). Con franjas enteras, la luz de cada fila empieza de golpe al inicio del refresco, y al mover los ojos se notan los escalones entre franjas; por eso la casilla se quitó en la 158.

**Estabilidad del reloj propio (compilación 158).** Windows da a veces una lectura suelta de la frecuencia del monitor (241.7 o 238.9 Hz en el registro de la 157), y el reloj soltaba la relación entera y la retomaba enseguida: el haz se movía y se veía un parpadeo. Ahora, como el ritmo enganchado, la suelta o cambia de frecuencia solo tras 3 s seguidos fuera de rango. Abrir un menú o cambiar entre ventana y pantalla completa congela el programa unos 130 ms (Windows detiene la ventana); el haz se reinicia y durante 2 s el cuadro se pide con una vuelta más de anticipación. El registro dice la causa de cada reinicio.

**Cuenta de exposición (compilación 159, etapa 2).** Cuando Windows pierde un refresco, el monitor repite la imagen anterior y las filas del intervalo del haz que mostraba reciben su luz dos veces: es el destello suelto que todavía se veía. Cada presentación guarda la hora de la llamada y su intervalo [t_s, t_e]. Las estadísticas de presentación dicen cuándo hubo un hueco y la hora del vblank anterior (SyncQPCTime); la imagen repetida es la última presentada antes de ese vblank (no se usa el número de presentación de las estadísticas, porque Microsoft no garantiza que sea el de las llamadas). En el primer cuadro que el haz todavía no empezó, cada fila emite de menos la parte de su luz que cayó en el intervalo repetido: se multiplica por 1 − n·d/L, con d la superposición de [y − m, y − m + L] (m = 1 a 3 cuadros antes) con el intervalo repetido y n las veces que se repitió (1 o 2; un parón más largo reinicia el haz). Con la imagen quieta, cada fila recibe exactamente la luz de siempre (simulación en Python, cero error con L de 0.05 a 0.8 cuadros); con movimiento es una aproximación, porque se descuenta con la luz del cuadro nuevo. La compensación llega uno o dos cuadros después del destello (unos 17 a 33 ms): no lo borra, pero el ojo promedia y debería notarse menos. En la prueba de la 159 los compensados coincidieron casi uno a uno con los perdidos. Los refrescos que todavía se pierden no son del programa: en las trazas, la vuelta que pierde el refresco no estaba emulando ni dibujando (la tarjeta tarda 0.5 ms de 4.17), solo la espera del vblank duró dos refrescos. En la laptop de prueba (RTX 4080 Laptop) el modo solo GPU dedicada (MUX) los bajó mucho: con la gráfica integrada en medio, Windows perdía más.

**Frecuencia variable (compilación 160, etapa 3, prueba).** Con G-SYNC o FreeSync, un atraso alarga el refresco en vez de repetirlo, y el contador de refrescos de Windows (SyncRefreshCount) no sirve para medirlo. Ahora la duración de cada imagen en pantalla se mide con la hora de su vblank (SyncQPCTime) cuando avanzó una sola presentación: con frecuencia fija sale un número entero de refrescos de más, con frecuencia variable una fracción, y la cuenta de exposición descuenta esa fracción (simulación: cero error con un refresco alargado un 30 %). El registro avisa si aparecen refrescos alargados en fracciones, que solo pasan con frecuencia variable. El programa sigue presentando igual (intervalo de sincronía 1); con el juego a 4 refrescos exactos por cuadro presenta al máximo del monitor, y G-SYNC solo actúa cuando una imagen llega tarde. Probado con G-SYNC encendido (registro de la 160): parpadeo intenso. Con frecuencia variable cada refresco dura lo que hay entre dos presentaciones, y el programa presentaba «en cuanto podía» (vueltas de 1.5 a 5.4 ms) y a 4 × 60.1 = 240.4 Hz, por encima del máximo del monitor: cada franja duraba distinto (200 a 400 refrescos alargados cada 10 s, el sonido con 390 cortes).

**F8 con G-SYNC o FreeSync (compilación 161, prueba).** Casilla aparte en F3 (vista avanzada); actúa con el reloj propio y en pantalla completa. El programa marca el ritmo: elige el mayor número entero de refrescos por cuadro que quepa un 3 % por debajo del máximo del monitor (240 Hz → 3 por cuadro, 180.3 Hz; 144 o 165 Hz → 2, 120 Hz), con el juego a su velocidad exacta, y presenta sin sincronía (DXGI_PRESENT_ALLOW_TEARING, como pide Microsoft para la frecuencia variable) a horas exactas: temporizador de alta resolución y espera activa el último milisegundo. Cada imagen sale al presentarla, así que el intervalo del haz de cada refresco termina un refresco después, no dos. Si una presentación llega tarde por δ, la imagen anterior estuvo δ de más y esta δ de menos: la cuenta de exposición descuenta en una y repone en la otra (n negativo). Para no cortar la imagen si G-SYNC no está activo, durante los primeros 2.5 s se mira en las estadísticas de presentación cuánto dura cada imagen: si menos del 70 % dura el período elegido (±0.3 ms), se vuelve a la frecuencia fija. El costo en 240 Hz: 3 franjas por cuadro en vez de 4 (5.5 ms cada una en vez de 4.2), algo menos de nitidez en movimiento. En la prueba de la 161 la comprobación falló (6 y 7 de 120 imágenes con el período elegido) aunque Windows informaba que el monitor iba a 181.4 Hz, casi el ritmo pedido: con frecuencia variable SyncQPCTime no da la hora de cada imagen. Desde la 162 también confirma si la frecuencia que informa Windows (DwmGetCompositionTimingInfo) está a menos del 3 % del ritmo pedido, el máximo del monitor se toma del modo de pantalla (EnumDisplaySettings) y el registro anota cómo se repartieron las duraciones. En la prueba de la 162 Windows seguía informando 240 Hz durante la comprobación, pero solo 13 de 120 duraciones cayeron en 1 o 2 refrescos fijos (que es lo que da la presentación sin sincronía con frecuencia fija) y la media fue 6.04 ms para un período de 5.55: desde la 163 se confirma también si menos del 40 % cae en refrescos fijos y la media está a menos del 15 % del período.

**Etapa 3 quitada (compilación 164).** En la prueba de la 163 la frecuencia variable quedó confirmada y el ritmo fue limpio (180.3 presentaciones por segundo exactas, 0 refrescos perdidos, 0 a 5 presentaciones tarde cada 10 s), pero en la pantalla de prueba se veían muchos parpadeos: apunta al panel (fuera de su frecuencia nominal, con un overdrive afinado para 240 Hz), y desde el programa no se puede corregir. La casilla y el permiso de tearing en la cadena de presentación se quitaron; el código del ritmo propio queda desactivado para investigar. Además, la medición por SyncQPCTime de la 160 contaba como refrescos perdidos las fracciones sueltas que da el ruido de esa hora con frecuencia fija, y las compensaba de más (en la prueba de la 163 con frecuencia fija apareció tres veces); desde la 164 solo sirve para avisar en el registro si hay muchas (20 o más en 10 s: G-SYNC o FreeSync encendidos). Con eso el camino con frecuencia fija vuelve a ser el de la 159.

**Reptación de antes (compilación 165, estética).** Casilla en F3 (vista avanzada), apagada por defecto y guardada en la configuración. Devuelve los valores de fase de color de la 1.0.0-beta.4, sacados del código publicado (etiqueta v1.0.0-beta.4), en todo lo que cambió la revisión de beans: PlayStation, 3413 ciclos por línea (227.533 de color, avance por cuadro fmod(263 × 227.533, 1)); Saturn en 320 de ancho, 1.875 × subportadora y 427 puntos (227.733 ciclos, avance por cuadro de 263 o 262.5 líneas); PC Engine, cuadro de 262 líneas (avance 0); PS2, GameCube, Dreamcast y la ventana de Windows en 480i, avance de 0.75 por cuadro; y en 480i el segundo campo a +1 línea en lugar de 263, con el avance por cuadro de cada consola (la Super Nintendo vuelve a alternar 0 y 1/3 también en 480i). No incluye el ancho de la Commodore 64 (8/7 era un error de 4×, no un valor de fase). En 240p la Super Nintendo no cambió desde la 1.0.0-beta.1. No es fiel a la consola: la reptación lenta de la PlayStation venía de un número de ciclos que no es el medido en hardware.

**Contra la retención de imagen (compilación 166).** Tras usar F8 con 4 refrescos exactos por cuadro quedaron siluetas en la pantalla de prueba (un LCD) que se fueron al reiniciar. Los LCD invierten la polaridad en cada refresco; con un número par de refrescos por cuadro, cada fila se enciende siempre en refrescos del mismo signo y el cristal acumula carga (Blur Busters lo advierte en su simulador y suma un desvío: 4 → 4.001). Hasta la 155 el reloj propio iba a 4.011 y rompía la paridad sin querer; desde la 156 iba a 4 exactos. El F8 normal tenía un refresco extra cada ~1000 cuadros, quitado en la versión 86 por sospecha de parpadeos (nunca confirmada). Desde la 166, en los dos modos y solo con K par, uno de cada 150 cuadros dura K+1 refrescos con la misma potencia de luz (el sombreador usa K+1 en ese cuadro): la fila pasa a encenderse con el otro signo. Simulación: la conversión entre refrescos y cuadros vuelve exacta, la paridad se alterna en cada ciclo y la luz media por refresco no cambia. Costo: el juego un 1/(150·K) más lento (0.17 % con K = 4), que el sonido absorbe con su corrección de ±0.5 %. El registro lo anota al enganchar o al arrancar el reloj propio. Falta comprobar en el monitor que no se note y que la retención no vuelva.

**Jugar la ventana capturada (compilación 167).** Un usuario intentó jugar un juego de PC (una recompilación de Phantasy Star) pasado por la tele y no le respondían los controles: Windows manda el teclado y el ratón a la ventana que tiene el foco, que era Retro Perceptual, y muchos juegos ignoran también el mando cuando no tienen el foco. Archivo › Dejarle el control a la ventana (Ctrl+Alt+F11) pone la tele encima de todo (HWND_TOPMOST) sin que pueda tomar el foco (WS_EX_NOACTIVATE) y le devuelve el foco al juego, que queda tapado debajo; la captura de ventanas de Windows sigue entregando sus cuadros con la ventana tapada. Como la tele ya no recibe teclas, la salida es un atajo global (RegisterHotKey) con la misma combinación; también se sale si la tele toma el foco (Alt+Tab), si la ventana capturada se cierra o al cargar otra cosa. Límites: el juego tiene que estar en ventana o en ventana sin bordes (la pantalla completa exclusiva no se puede capturar ni tapar), y el ratón llega a la ventana real del juego, no a la imagen de la tele. Los sitios de video con DRM siguen viéndose negros: Windows bloquea su captura a propósito. Falta probarlo en Windows con un juego real.

**Recorte de bordes negros de la ventana (compilación 168).** Con un juego 4:3 en ventana sin bordes en una pantalla ancha, la ventana capturada ya trae franjas negras a los lados; al meterla entera en la imagen 4:3 de la tele aparecían además franjas arriba y abajo, y la imagen quedaba chica. Cada 15 cuadros la ventana entera se reduce a 704 × 480 en otra textura y se lee un análisis después: se busca el rectángulo donde algo supera 10/255. Se juntan 8 análisis (unos 2 s); los análisis casi negros (menos del 2 % de muestras claras, como un fundido) no cuentan. El recorte cambia cuando el mismo rectángulo se repite en dos tandas seguidas (unos 4 s), y nunca queda por debajo de un cuarto del ancho o del alto; si aparece imagen fuera del recorte, se amplía en el análisis siguiente. Se guarda en fracciones del interior de la ventana. Encendido por defecto; se apaga en Archivo › Recortar los bordes negros de la ventana. Falta probarlo en Windows. Compilación 169: quitar todo lo negro también quitaba el negro del propio juego (filas oscuras arriba o abajo de su imagen); la imagen crecía y el sobrebarrido de la tele cortaba el marcador (lo vio el usuario con Super Metroid). Ahora el rectángulo hallado se amplía alrededor de su centro hasta 4:3 en píxeles de la ventana: se quitan solo las franjas que agrega la ventana y la imagen del juego entra entera, con el mismo sobrebarrido que con la consola.

**Ritmo y refresco.** Una tele de tubo no tiene refresco propio: sigue los pulsos de sincronía de la señal. La frecuencia la pone la consola (por ejemplo, 60.10 cuadros por segundo la NES y la SNES, 59.92 la Mega Drive, 59.83 la PlayStation en 240p), y el núcleo se la informa al programa. Sin el barrido del haz, el juego corre en tiempo real a esa frecuencia y cada cuadro sale en el refresco más cercano del monitor. Con el barrido, el programa se engancha a un cuadro cada K refrescos (4 en un monitor de 240 Hz) solo si el ritmo medido está dentro de ±0.3 % del juego y se presenta en todos los refrescos; la SNES queda entonces un 0.16 % más lenta. El sonido corrige hasta ±0.5 % y agrega o salta un cuadro si el búfer se vacía o se llena.

**Por qué es experimental: refrescos perdidos.** El barrido supone que cada refresco del monitor dura lo mismo y trae un cuadro nuevo. Si Windows pierde uno, el monitor repite la franja anterior, que recibe luz doble y se ve como un destello. Las pérdidas no vienen del programa: la tarjeta dibuja cada refresco en 0.2 a 1.3 ms de los 4.17 ms que hay a 240 Hz.

Desde la versión 85 el programa no adivina las pérdidas por tiempos: lee en las estadísticas de presentación de DXGI en qué refresco salió cada cuadro. Un refresco perdido suelto no mueve el ciclo y el sonido absorbe la diferencia. Más de 5 en un segundo pausan el barrido 2 s; más de 24 en 2 s lo sueltan hasta cambiar entre ventana y pantalla completa o volver a prender F8. Una lectura suelta de la frecuencia del monitor ya no lo suelta: tiene que estar fuera de rango 3 s seguidos.

| Modo | Juego | Refrescos perdidos cada 10 s |
| --- | --- | --- |
| Pantalla completa | Super Nintendo (Donkey Kong Country 2) | 0 a 2; minutos seguidos sin ninguno |
| Ventana | Super Nintendo (Donkey Kong Country 2) | 11 a 47 |
| Pantalla completa | PlayStation (Doom), núcleo de 5 a 6 ms por cuadro | unos 10 |

Medido en la RTX 4080 de portátil con panel de 240 Hz y frecuencia fija en el panel de NVIDIA. En pantalla completa los cuadros van directo al monitor; en ventana pasan por el compositor de Windows, que usa la misma tarjeta en cada refresco. Recomendación: pantalla completa y frecuencia fija, sin G-Sync ni FreeSync, que alargan los refrescos tardíos y darían luz distinta a cada franja.

**Retraso.**

| Mecanismo | Qué hace | Efecto |
| --- | --- | --- |
| Cola de 1 cuadro (siempre) | Máximo 1 imagen en espera (Windows deja hasta 3) y espera a que haya lugar antes de leer el mando | Hasta \~12 ms menos a 240 Hz |
| Adelanto de cuadros (F3) | Emula el cuadro real sin mostrarlo, guarda el estado, emula N cuadros más con la misma entrada, muestra el último y vuelve al estado | 16.7 ms (N = 1) o 33.4 ms (N = 2) menos |

Adelanto comprobado con la NES: el cuadro adelantado coincidió con el siguiente normal en 199 de 200 cuadros, con un costo de \~0.6 ms por cuadro. Por defecto: 1 cuadro en NES, Super Nintendo, Mega Drive y PS1; no disponible en N64, PS2 (dibujan con la tarjeta) ni DOS. F4 muestra el "retraso del programa": desde la lectura del mando hasta media pantalla del monitor.

**Limitaciones:** el retraso mostrado no incluye el del mando ni el del panel. El adelanto quita también el retraso propio del juego: responde más rápido que la consola original; con más adelanto que ese retraso aparecen saltos al pulsar. En los núcleos pesados (N64, PS2) la emulación va en un hilo aparte, que suma un cuadro.

## Cámara lenta del haz

El modo de cámara lenta (Ctrl+M) congela un cuadro y lo vuelve a barrer con un reloj propio, de un octavo de línea por segundo a tiempo real, para ver el barrido de trama punto por punto. En tiempo real haría falta un refresco de unos 3.7 MHz para mostrarlo píxel a píxel. Cada punto de la imagen recibe el haz en el momento:

```latex
t_p = c\,T_f + (v_0 + j)\,T_l + h_0 + x\,T_a
```

T\_l es la duración de la línea de la consola (63.6 µs en NTSC), T\_a su parte con imagen (ancho / reloj de píxel), h\_0 = 9.4 µs (sincronía y pórtico trasero) más el centrado en los 52.6 µs con imagen, v\_0 = unas 20 líneas de borrado vertical (más el centrado si el juego usa menos de 240) y T\_f el campo. En 480i, c = 0 para las líneas pares y 1 para las impares. La luz de cada fósforo es la de la imagen por su apagado desde t\_p:

**Monitores de PC (DOS, Ctrl+Alt+M).** VGA: línea de 31.78 µs (31.47 kHz, el doble de rápido que la tele) con 25.42 µs de imagen, h₀ = 3.81 µs de sincronía + 1.91 de pórtico trasero, v₀ = 2 + 34 líneas en el modo de 400 (59 en 350, 32 en 480), de la tabla de tiempos de un manual de monitor Sony (CPD-1304). En los modos de 320 × 200 cada fila del juego son dos líneas físicas, barridas una tras otra. IBM 5153 (CGA): 912 medios puntos de 14.318 MHz por línea (63.70 µs), 640 con imagen, h₀ = 192 medios puntos (13.41 µs), 262 líneas por cuadro y v₀ = 38, de los registros estándar del 6845. Los fósforos son P22 también en los monitores (hoja de datos del IBM 8513).

| Fósforo P22 | Composición | Apagado al 10 % | Forma | En líneas |
| --- | --- | --- | --- | --- |
| Rojo | Y2O2S:Eu | 850 µs | Exponencial | Unas 13 |
| Verde | ZnS:Cu,Al,Au | 35 µs | Caída rápida y cola larga | Media línea |
| Azul | ZnS:Ag | 0.2 µs | Caída rápida y cola larga | Un píxel |

**Cámara de alta velocidad (desde la versión 68):** cada fósforo entrega en un campo la misma luz que en el cuadro normal; lo que cambia es cómo la reparte en el tiempo. La fracción emitida hasta e µs después del paso del haz es la integral normalizada de su curva: C(e) = (1 − e^(−e/τ))/(1 − e^(−P/τ)) para el rojo y C(e) = (1 − 1/(1 + e/τ))/(1 − 1/(1 + P/τ)) para el verde y el azul (P = período del barrido). Cada refresco del monitor muestra C(e) − C(e − D), la luz emitida en su ventana D = velocidad / frecuencia del monitor (16.7 µs de tele con la velocidad de fábrica a 240 Hz). Comprobado: las ventanas de un período suman 1.00000 en los tres fósforos, es decir, el cuadro normal. Antes (hasta la versión 67) cada fósforo empezaba al 100 % y se apagaba con su curva, lo que sumaba rojo : verde : azul = 23 : 1 : 0.006 y exageraba la estela roja. La exposición se puede amplificar (×2 por paso) para ver la estela, y se avisa en pantalla.

```latex
R(e) = e^{-e/\tau_R},\ \tau_R = \frac{850\ \mu s}{\ln 10};\qquad G, B(e) = \frac{1}{(1 + e/t_0)^2},\ t_0 = \frac{t_{10\%}}{\sqrt{10} - 1}
```

Detrás del punto queda una estela que termina en rojo. A 5 líneas, el rojo conserva el 42 % y el verde el 0.2 %. La «ayuda visual» (tecla G) deja lo ya dibujado al 20 % para ver la imagen formarse; no es física. El punto real brillaba miles de veces más que el promedio y aquí se muestra con el brillo de la imagen. Las fuentes no siempre dicen si el tiempo es hasta el 10 % o hasta el 37 %, y el rojo va de unos cientos de µs a 1 ms según la mezcla.

**Fósforos de 1953 (RCA CT-100, compilación 132).** Rojo Zn₃(PO₄)₂:Mn y verde Zn₂SiO₄:Mn exponenciales, al 10 % a los 28 y 25 ms; azul ZnS:Ag al 10 % en 22 µs, con la forma de los sulfuros ([RCA, 1961](http://bitsavers.trailing-edge.com/components/rca/crt/TPM-1508A_RCA_Phosphors_Oct61.pdf)). En cámara lenta, la pantalla sigue brillando en rojo y verde casi dos campos después del paso del haz. El mismo boletín da 22 µs para el azul ZnS:Ag, y el programa usa 0.2 µs para el azul de los P22 modernos (tablas secundarias); para la CT-100 se usa el valor de RCA.

**Paso «ojo» y avance del juego.** El paso más rápido expone un campo entero: cada punto recibe exactamente un encendido completo, la imagen no parpadea y el reloj va en tiempo real. En cámara lenta la consola avanza un cuadro cada vez que el barrido termina un campo. Por donde el haz ya pasó se ve el cuadro nuevo; por donde no ha llegado, la cola del anterior. Los dos solo se mezclan en la franja que el haz acaba de recorrer, sobre todo por el rojo, que tarda unos 0.85 ms en bajar al 10 %. Mientras dura la cámara lenta no hay sonido y los mandos no llegan al juego, y los refrescos que presenta de menos no cuentan como perdidos para F8.

**Pausa y lupa (versión 103).** Ctrl+P detiene el juego y deja la imagen con toda la simulación de la tele, sin el barrido de F8; Ctrl+punto avanza un cuadro. La lupa (Ctrl+L) amplía la imagen bajo el ratón 2 a 16 veces. Desde la compilación 114 no agranda los píxeles del monitor: vuelve a calcular la última etapa del tubo (perfil del haz, rejilla, cámara lenta y F8) solo para su cuadrado, con Z veces más píxeles. La rejilla se calcula con P·Z píxeles por terna, así que aparece aunque a tamaño normal no quepa (P < 2.5): una máscara de 1.6 píxeles por terna pasa a 6.4 con la lupa en 4×. Es lo que veía el ojo al acercarse al vidrio, y por eso dentro de la lupa no se aplica el desenfoque del ojo. La señal, el cable y la tele no se recalculan: la lupa lee los mismos resultados que la imagen normal. Con la lupa puesta, F12 guarda también el cuadrado aparte. Monitores de PC (compilación 115): el Sony Multiscan 15sf es Trinitron, con rejilla de apertura de 0.25 mm (franjas, como las teles Trinitron); el IBM 5153 (0.38 mm), el IBM 5154 (0.31 mm), el IBM 8513 y el NEC MultiSync 3D (0.28 mm) tienen máscara de puntos. En estos el paso de la ficha es la distancia en diagonal entre dos puntos del mismo color, y en horizontal da 0.866 de eso (0.28 mm → 0.24 mm; convención del gremio; las patentes US6342759 y US6486596 definen el paso diagonal pero no dan el 0.866). Los puntos van en triángulo regular, en filas horizontales cada medio paso, cada uno a p/√3 del siguiente en su fila, con el color rotando de modo que los del mismo color forman triángulos de lado p. Se supone el mismo 60 % de área cubierta que en las franjas. Cada píxel promedia 4 × 4 muestras; la fila se repite cada 3 puntos y el dibujo cada p en vertical, y los dos se redondean a píxeles enteros. Se dibuja cuando las filas de puntos (medio paso) quedan a 2.5 píxeles o más: a tamaño normal no pasa en ninguno de los cuatro (el 5153 tiene 2.9 píxeles por terna en horizontal, pero sus filas quedan a 1.7), así que se ve solo con la lupa. La CGA por compuesto va a una tele y no lleva máscara de monitor. Desde la compilación 121 la rejilla va entera dentro de la lupa, también sobre el blanco, como en una foto macro bien expuesta: la exposición de la lupa baja en una cantidad fija, 1/K (con HDR, min(1, H/K)), para que el fósforo más encendido del blanco toque el máximo de la pantalla. El blanco se ve como franjas puras separadas y lo oscuro guarda su proporción con el blanco; antes la rejilla se desvanecía en lo claro (ver «Brillo de la rejilla») y en la lupa un gris oscuro brillaba casi como el blanco.

**Cola larga del fósforo (compilación 118; casilla «Cola del fósforo», encendida por defecto).** Los fósforos de sulfuro de zinc del verde (ZnS:Cu,Al) y del azul (ZnS:Ag) no se apagan del todo en un cuadro: dejan una cola tenue y lenta, que se ve como una estela verde azulada detrás de lo que se mueve sobre fondo oscuro. Sony la midió en su [patente US5825124](https://patents.google.com/patent/US5825124), escrita para tubos de 120 Hz (brillo que queda tras cortar la excitación):

| Fósforo | A los 8 ms | A los 16 ms |
| --- | --- | --- |
| Rojo, Y₂O₂S:Eu | 0.25 % | 0 % |
| Verde, ZnS:Cu,Al | 0.95 % | 0.6 % |
| Azul, ZnS:Ag | 0.9 % | 0.5 % |

Pasados los 16 ms no hay medición. Supuesto: la cola sigue la ley de potencia que pasa por esos dos puntos (t^−0.66 en el verde, t^−0.85 en el azul) y se acaba hacia 1.5 s. Se aproxima con cuatro exponenciales de 15, 60, 240 y 800 ms, con un error de hasta 6.5 % (verde) y 7.4 % (azul) entre 16 y 800 ms, y de 7 a 10 % por debajo al llegar a 1 s. El rojo no lleva cola. Cada término es un filtro de primer orden por punto de la línea:

```latex
y_i \leftarrow y_i\,d_i + a_i L\,(1 - d_i),\qquad d_i = e^{-T/\tau_i},\qquad L' = L\Big(1 - \sum_i a_i\Big) + \sum_i y_i
```

Con una imagen fija L' = L: la luz total no cambia, solo se reparte en el tiempo, y al apagarse algo queda Σ aᵢ dᵢᵏ, la curva de arriba. Amplitudes: verde 0.0074, 0.0031, 0.0001 y 0.0012; azul 0.0082, 0.0021, 0.0003 y 0.0005. Detrás de algo que estuvo encendido unos cuadros queda alrededor del 0.4 al 0.5 % de su brillo (12 a 17 de 255 en una pantalla normal), que en unos 80 ms baja a 1 a 5 de 255; sobre lo claro no se nota, como en la tele. En pausa la cola no avanza. El punto de partida fue un video de una KV-27S42 por compuesto con el logo de Rare de Donkey Kong Country, que deja esa estela verde azulada; la cámara amplifica los niveles bajos, así que en persona era más corta que en el video.

**Cola de los fósforos de 1953 (RCA CT-100, compilación 132).** Con el color «Fósforos de 1953» la cola cambia: el rojo y el verde caen en exponencial al 10 % en 28 y 25 ms (τ = 12.2 y 10.9 ms), y el azul no deja cola. Cada uno es un solo término de amplitud 1; así el filtro es exactamente la luz de una caída exponencial integrada en cada campo. Pasa al campo siguiente el 25 % del rojo y el 22 % del verde, y al otro el 6.5 % y el 4.7 %. Detrás de lo blanco que se mueve queda una estela amarilla; una patente de RCA describe esa estela amarilla, «tolerable», en los tubos con verde de willemita ([US 2,991,383](https://patents.google.com/patent/US2991383)).

**Persistencia en el ojo y curiosidad de la persistencia (compilación 134).** El ojo suma la luz en ventanas cortas: según la ley de Bloch (1885), dentro de una duración crítica el brillo depende del producto de luminancia por tiempo; Bloch la midió de 1.7 a 52 ms, y es más larga con poca luz ([Webvision](https://webvision.med.utah.edu/?p=159); [Gorea, 2015](https://pmc.ncbi.nlm.nih.gov/articles/PMC4934648)). Y un destello repetido más rápido que la frecuencia de fusión se ve igual de brillante que una luz constante con la misma energía (ley de Talbot-Plateau; [Greene y Morrison, 2023](https://pmc.ncbi.nlm.nih.gov/articles/PMC10172486)). Por eso el programa no modela la retina: tu ojo integra la luz de tu monitor como integraba la del tubo, y lo que hay que reproducir es cómo emitía el tubo en el tiempo (la cola y, en movimiento, el barrido F8). Pregunta abierta: con destellos de microsegundos se midió que se ven más brillantes de lo que predice Talbot-Plateau ([Greene, 2015](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC4395448/)); no está medido en un CRT y no se aplica. En F3 hay un deslizador marcado como curiosidad que multiplica la persistencia de los fósforos (la cola y la cámara lenta) de ×0 a ×8. No es física: ×1 es el dato medido, no se guarda y vuelve a ×1 cada vez que se abre el programa.

## Líneas de barrido

Las líneas de barrido no son un efecto añadido: salen solas del perfil vertical del punto medido. Cada línea es un trazo del haz con perfil gaussiano que conserva la energía. Donde la imagen es oscura, el punto es chico y quedan huecos entre líneas. Donde es clara, el punto crece (potencia 3/8 de la corriente, por la carga espacial) y los tapa. Por eso las líneas se ven más en lo oscuro que en lo claro, y por eso dependen del tubo: un punto más grande respecto del paso entre líneas las borra.

Ensanchar el punto para tapar las líneas cuesta resolución vertical. Es el compromiso de diseño que documentó la BBC ([monográfico 45, 1962](https://worldradiohistory.com/UK/BBC/BBC-Technical/BBC-Monograph/bbc-monograph-45-OCR.pdf)) y el modelo no lo elige: usa el punto medido.

## Supuestos, limitaciones y fuentes

Los datos más firmes son los relojes de las consolas, la señal de la NES, los ejes del decodificador Sony, los tamaños de punto y la halación medida; los más débiles son el mínimo del punto, la magnitud del SVM y la constante de tiempo del limitador.

| Valor | Tipo | Margen o comentario |
| --- | --- | --- |
| Relojes y fases de las consolas | Documentado | Documentación de la comunidad (nesdev, emuladores); exacto si esos relojes son correctos |
| Voltajes de la NES | Medido (nesdev) | Medición de una consola (±2 IRE); verificado con el decodificador de referencia |
| Ejes del decodificador | Hojas de datos de cada chip | Siete chips; la WEGA, medida con fotos |
| Realce +1 dB en 2.5 MHz | Hoja de datos | f0 de fábrica no documentado |
| Trampa ±0.31 MHz | Patente de RCA | Varía por modelo |
| Tamaño del punto | Patente de RCA (medido) | ±20 % por la duda de 1 o 3 cañones |
| Crecimiento con potencia 3/8 | Ley de carga espacial | El mínimo del 35 % es estimado (ajustable en F3) |
| SVM 0.07–0.20 µs (0.12 por defecto) | Dos patentes | Orden de magnitud |
| Trampa del SVM −6 dB | Patente de Philips | Ancho aproximado |
| Halación 3.5 % | Norma IEC y mediciones NIDL | Medida en monitores |
| Anillo de halación | Física del vidrio | Grosor 10 mm y tinte 55 % supuestos |
| Limitador 0.467 | Patentes | Depende del contraste de cada tele; 55 ms (patente de Sony) |
| Fósforos SMPTE C | Norma | Los japoneses no están medidos |
| Peines de 2 y 3 líneas | Matemática del filtro | Lógica adaptable de la patente de Raytheon; sus umbrales son estimados y otras marcas usaban otras lógicas |
| RCA ColorTrak de 1989 | Mediciones con colorímetro de una tele | Una sola tele, colorímetro barato y no pensado para CRT |
| RCA CT-100 (1954) | Artículo de RCA Review, boletín de fósforos de RCA de 1961, patentes y restauradores | Paso de la máscara derivado del número de ternas; punto, realce y curva del tubo típicos; los fósforos del 15GP22, por la documentación de la época, iguales a los del 21AXP22 |
| Sony KV-13M20 (1996) | Hoja de datos del CXA1870S y crtdatabase | Paso de la rejilla de una sola fuente (otro modelo con el mismo tubo); blanco, fósforos, punto y realce de consumo supuestos |
| Color 0.8 MHz (consumo) y 1.3 MHz (estudio) | Hoja de datos y fotos de una WEGA | Los 1.3 MHz de los monitores son un supuesto |
| Bordes del chip de video de la SNES de 2 chips | Capturas de osciloscopio (Covell), desde la compilación 135 | Una sola consola; la curva entre los extremos y el gris medio es supuesta |
| Apagado de los fósforos | Tablas de fósforos P22 de tierras raras (Y₂O₂S:Eu, ZnS:Cu,Al, ZnS:Ag) | Rojo de 0.3 a 1 ms según la mezcla |
| Saturn: 427 puntos por línea en 320 | Tablas de la comunidad | Solo afecta a la fase del color |
| Cola del fósforo verde y azul | Patente de Sony US5825124 (8 y 16 ms) | Después de 16 ms, extrapolada |
| Ejes de la TB1253AN y de la TDA4570 | Hojas de datos y menú de servicio | El modo de fábrica de un solo modelo (AV-27D302) |
| Rejilla de la KV-32XBR48 | Paso del tubo hermano del PVM-3230 | Supuesto |

**Fuera del modelo:** PAL; las fallas de RF sin mediciones (pérdida de sincronía, apagado del color, barras del modulador, batido de 920 kHz al desafinar); la parte adaptable de los peines; máscara de puntos y máscaras demasiado finas para la pantalla, fuera de la lupa; geometría, convergencia y enfoque en los bordes (imperfecciones del tubo, dejadas fuera a propósito); los filtros y retrasos propios de cada codificador (las hojas de datos solo dan el típico, que es la norma), salvo las trampas de la Mega Drive, la Saturn y la PlayStation y los bordes del chip de la SNES de 2 chips; el modo 3D de los peines y el realce de bordes verticales del peine de la JVC; adaptación cromática para jugar con luz.

**Monitor recomendado:** brillo de unos 100 a 150 cd/m² (25 % en el Predator Helios 16, panel IPS de \~520 cd/m²), sin luz nocturna ni brillo automático, perfil sRGB, cuarto con poca luz.

### Proyectos relacionados

Retro Perceptual no es el único proyecto que reconstruye el CRT desde la física, y ninguna pieza suelta es nueva: lo propio es la cadena completa con datos de cada consola y de cada tele dentro de un solo programa, y la cámara lenta del haz, que vuelve a barrer el cuadro punto por punto con los tiempos de línea reales de cada consola y el decaimiento medido de cada fósforo.

- [crt-beans](https://forums.libretro.com/t/crt-beans-feedback-and-updates/44500), shader para RetroArch: también barre un punto cuyo brillo y ancho siguen a la señal limitada en banda, conserva el brillo de la imagen y tiene máscaras que redistribuyen la luz sin cambiar el promedio. Se concentra en el raster y la pantalla, no en los circuitos de cada tele.
- [Simulador de barrido CRT de Blur Busters](https://github.com/blurbusters/crt-beam-simulator) (Mark Rejhon y Timothy Lottes): el algoritmo del barrido del haz (F8), usado con su licencia MIT.
- Decodificadores y paletas de [nesdev](https://www.nesdev.org/): la señal de la NES y su decodificador de referencia.

Comparación pendiente: el mismo patrón (240p Test Suite) por crt-beans y por Retro Perceptual, sin máscara ni filtros, para medir cómo crece el punto con el brillo en cada uno.

### Fuentes

- [nesdev: NTSC video](https://www.nesdev.org/wiki/NTSC_video) — señal de la NES y decodificador de referencia
- [US 5,663,771, Raytheon](https://patents.google.com/patent/US5663771A/en) — peine adaptable con salida «legalizada»
- [PlainOldPants, mediciones con colorímetro](https://forums.libretro.com/t/plainoldpantss-shader-presets/45498/91) — RCA ColorTrak E13169GM de 1989: fósforos, blanco y ejes
- [Kirkwood y Torre, «The CT-100 Commercial Color Television Receiver», RCA Review, 1954](https://antiqueradio.org/art/THE%20CT-100%20COMMERCIAL%20COLOR%20TELEVISION%20RECEIVER.pdf) y [antiqueradio.org: diseño de la CT-100](https://antiqueradio.org/RCACT-100TelevisionDesign.htm) — demodulador I/Q, anchos de I y Q, trampa, retardo de Y
- [RCA, «Phosphors for Cathode-Ray Tubes», TPM-1508A, 1961](http://bitsavers.trailing-edge.com/components/rca/crt/TPM-1508A_RCA_Phosphors_Oct61.pdf) — fósforos P22 de sulfuro, silicato y fosfato: color y persistencia
- [National Radio Club: RCA TM-10A](https://nationalradioclub.org/articles/tm10a/) y [patente US 2,896,109](https://patents.google.com/patent/US2896109A/en) — 195 000 ternas, tamaño de la imagen del 15GP22
- [Patente US 2,991,383](https://patents.google.com/patent/US2991383) — estela amarilla del verde de willemita
- [Sega Retro: Mega Drive, especificaciones técnicas](https://segaretro.org/Sega_Mega_Drive/Technical_specifications) y [Raddad772: Genesis VDP](https://raddad772.github.io/2024/07/21/genesis-vdp-pt-3.html) — 3420 ciclos por línea
- [Sony CXA2025AS, hoja de datos](https://www.alldatasheet.com/datasheet-pdf/pdf/46738/SONY/CXA2025AS.html) — ejes de demodulación, nitidez, trampa, salida de SVM
- [Foro de libretro: ejes de los chips de consumo](https://forums.libretro.com/t/dogways-grading-shader-slang/27148?page=28)
- [RCA EP0443582](https://patents.google.com/patent/EP0443582A2/en) — tamaño del punto en un tubo de 27"
- [US 5,814,930](https://patents.google.com/patent/US5814930A/en) — punto con poca corriente y moiré
- [Morrell, RCA, Color Television Picture Tubes (1974)](https://www.worldradiohistory.com/BOOKSHELF-ARH/Color-Television-Picture-Tubes-Supplement-1-Morrell-1974.pdf) — corriente y tamaño del punto
- [US 4,641,195](https://patents.google.com/patent/US4641195A/en), [US 5,600,381](https://patents.google.com/patent/US5600381), [US 5,619,279](https://patents.google.com/patent/US5619279A/en) — modulación de velocidad y su trampa
- [US 5,223,769 (bobina SVM de Videocolor)](https://patents.google.com/patent/US5223769), [US 3,980,822 (constante del limitador, Sony)](https://patents.google.com/patent/US3980822A/en), [Thomson 29DF45E](https://obsoletetellyemuseum.blogspot.com/2011/02/thomson-29df45e-scenium-chassis-icc20_2452.html), [US 7,012,360](https://patents.google.com/patent/US7012360B2/en) — corriente de prueba
- [US 5,313,294](https://patents.google.com/patent/US5313294) — limitador de corriente; [US 4,514,659](https://patents.justia.com/patent/4514659) — corriente de pico de los tubos de TV
- [NIDL: Sony GDM-F520](https://web.archive.org/web/2024/https://apps.dtic.mil/sti/tr/pdf/ADA415161.pdf) y [NIDL: Clinton DS2100HB](https://web.archive.org/web/20181030135929/http://www.dtic.mil/dtic/tr/fulltext/u2/a406951.pdf) — halación medida
- [US 6,639,346](https://patents.google.com/patent/US6639346B2/en) — transmisión del vidrio
- [Westheimer, curso de Stanford (Wandell)](https://web.stanford.edu/~wandell/data/isetcam/optics/t_opticsImageFormation.html) — dispersión de línea del ojo
- [LaptopMedia: Predator Helios 16](https://laptopmedia.com/review/acer-predator-helios-16-ph16-71-review-liquid-metal-meets-a-huge-power-draw/p3/) — brillo medido del panel

* [crtdatabase: Sony KV-32S45](https://crtdatabase.com/crts/sony/sony-kv-32s45) (puntos de los peines de 2 líneas en 240p)
* [crtdatabase: Sony KV-27S25](https://crtdatabase.com/crts/sony/sony-kv-27s25) y [Sony KV-20V80](https://crtdatabase.com/crts/sony/sony-kv-20v80) (junglas y separadores)
* [Sony, manual de servicio KV-32FV16 / KV-36FS12](https://manualmachine.com/sony/kv32fv16/8526490-schematic) (peines de 3 líneas y 3D, modo 16:9 de las FV)
* [Hoja de datos NTE7150](https://web.archive.org/web/2023/https://www.nteinc.com/specs/7100to7199/pdf/nte7150.pdf) (ancho de banda de demodulación del color; copia del Internet Archive, NTE cerró en 2024)
* [RetroRGB: comparación de versiones de la SNES](https://www.retrorgb.com/?p=968) y [shmups: mod del filtro de la SNES 2-CHIP](https://shmups.system11.org/viewtopic.php?p=1373128)
* [nesdev: diferencias entre versiones de la SNES](https://snes.nesdev.org/wiki/Version_differences)
* [ePanorama: tiempos de apagado de los fósforos](https://www.epanorama.net/documents/video/phosphor_decay.html) y [fósforos de tubos de color (tabla de Nichia)](https://curtpalme.com/forum_archived/CRT%20Phosphors.pdf)

* [Patente de Sony US5825124](https://patents.google.com/patent/US5825124): brillo residual de los fósforos P22 a los 8 y 16 ms.
* [Hoja de datos de la Toshiba TB1253AN](https://cdn.sunthar.com/documents/shared/6ba60dee-f5af-44d4-a7ca-c068df2883c7-TOSHIBA_1253AN_DS_JP.pdf) (japonés) y [manual de servicio del JVC AV-27D302](https://www.manualslib.com/manual/772834/Jvc-Av-27d302.html?page=8).
* [Hoja de datos de la Philips TDA4570](https://rcl-radio.ru/wp-content/uploads/2014/09/TDA4570.pdf).
* [Hoja de datos del Sony CXA1645](https://consolemods.org/wiki/images/1/10/CXA1645.pdf).

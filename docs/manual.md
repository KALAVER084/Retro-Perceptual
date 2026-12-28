# Retro Perceptual: manual de uso

Versión 1.0.0-beta.5 · diciembre de 2026 · [English](manual-en.md)

Cómo usar Retro Perceptual (versión 1.0.0-beta.5): abrir juegos, controles y atajos, elegir la tele, y las herramientas de cámara lenta, pausa, lupa y grabación. Cómo funciona por dentro está en el [documento técnico](tecnico.md).

## Primeros pasos

Descomprime el zip en cualquier carpeta y abre **Retro Perceptual.exe**. No se instala nada. Los núcleos de cada consola (los archivos .dll) ya vienen al lado del programa.

1. **Abre un juego:** arrástralo a la ventana, o usa **Archivo > Abrir juego…** (Ctrl+O). Sirven sueltos o dentro de un .zip. El programa reconoce la consola por la extensión.
2. **Si la consola necesita BIOS** (PlayStation 2, Saturn, Naomi, Neo Geo, PC Engine CD), el programa avisa qué archivo falta y en qué carpeta ponerlo. Los BIOS no vienen incluidos: salen de una consola tuya.
3. **Carpetas:** en **Archivo > Carpetas de juegos y BIOS…** eliges dónde guardas los juegos y los BIOS. Por defecto están en Documentos\\Retro Perceptual.
4. **Para seguir después:** **Ctrl+R** abre el último juego donde lo dejaste. Al salir se guarda un estado automático.

Cada consola arranca con su cable y su tele típicos de la época, con los valores de fábrica ya puestos. No hace falta tocar nada para empezar.

El idioma del programa se cambia en **Language / Idioma** (español o inglés).

## Controles

Funcionan mandos de Xbox, PlayStation, Switch Pro y compatibles, hasta dos. Los botones se usan **por posición**, no por la letra que tengan:

| Botón del mando | Super Nintendo | Xbox | PlayStation |
| --- | --- | --- | --- |
| Abajo | B | A | cruz |
| Derecha | A | B | círculo |
| Izquierda | Y | X | cuadrado |
| Arriba | X | Y | triángulo |
| Gatillos superiores | L y R | LB y RB | L1 y R1 |

Las demás consolas siguen la misma idea. En la Mega Drive y la 32X, con mando de 6 botones, L y R son X y Z, y Select es Mode. En **Imagen > Mandos…** (F6) se ven los mandos detectados y se ajustan la zona muerta de las palancas, si la palanca izquierda también mueve la cruceta, y el mando en DOS.

Con teclado (Super Nintendo): flechas para moverse, **Z** = B, **X** = A, **A** = Y, **S** = X, **Q** = L, **W** = R, **Enter** = Start, **Mayús derecha** o **Retroceso** = Select.

En DOS, el teclado y el ratón son del juego. Haz clic en la imagen para que el juego tome el ratón; **Ctrl+F10** lo suelta. DOSBox Pure asigna el mando a las teclas de cada juego conocido.

## Atajos

En DOS todos los atajos llevan **Ctrl+Alt** delante (Ctrl+Alt+F3, Ctrl+Alt+M…), para no quitarle teclas al juego. Alt+Enter funciona igual.

| Atajo | Qué hace |
| --- | --- |
| **Juego** |  |
| Ctrl+O | Abrir un juego |
| Ctrl+R | Seguir donde lo dejaste (último juego) |
| Ctrl+D | Cambiar de disco (juegos de varios discos) |
| F1 | Reiniciar la consola |
| Ctrl+P o Pausa | Pausar y seguir |
| Ctrl+punto | Avanzar un cuadro (si no estaba en pausa, la pone) |
| **Estados** |  |
| F5 | Guardar estado |
| F7 | Cargar estado |
| F9 / Mayús+F9 | Espacio de guardado siguiente / anterior (0 a 9) |
| **Imagen** |  |
| F2 | Comparar con los píxeles crudos (sin tele) |
| Ctrl+K / Ctrl+Mayús+K | Siguiente / anterior cable: RGB, S-Video, compuesto y RF de 45 a 25 dB |
| F3 | Ajustes de la tele |
| F4 | Mostrar velocidad, retraso y sonido (en la barra de título; en pantalla completa, arriba a la izquierda) |
| F6 | Mandos |
| F8 | Barrido del haz (experimental) |
| F11 o Alt+Enter | Pantalla completa (Esc sale) |
| Ctrl+↑ / Ctrl+↓ | Brillo de la tele de este juego, ±1 IRE |
| Ctrl+← / Ctrl+→ | Contraste de la tele de este juego, ±5 % |
| Ctrl+L | Lupa (la rueda del ratón cambia el aumento) |
| Ctrl+M | Cámara lenta del haz (sus teclas, más abajo) |
| **Capturas y grabación** |  |
| F12 | Captura de pantalla (en Imágenes) |
| Ctrl+F12 | Grabar el juego para exportarlo después (en DOS: Ctrl+Alt+Mayús+F12) |
| Ctrl+Mayús+F12 | Grabar lo que ves en pantalla (en DOS, solo desde el menú) |
| **DOS** |  |
| Clic en la imagen | El juego toma el ratón |
| Ctrl+F10 | Soltar el ratón |

**Desde el mando**, con el botón central apretado (PS, Xbox o Home):

| Con el botón central | Qué hace |
| --- | --- |
| R1 / L1 | Guardar estado / cargar estado |
| Cruceta derecha / izquierda | Espacio de guardado siguiente / anterior |
| Cruceta abajo | Avanzar un cuadro |
| Cruceta arriba | Grabar el juego (como Ctrl+F12) |
| Gatillo izquierdo (L2 / LT) | Siguiente cable |
| Cruz (A en Xbox) | Pausa |
| Círculo (B en Xbox) | Cámara lenta del haz |
| Cuadrado (X en Xbox) | Captura de pantalla |
| Triángulo (Y en Xbox) | Cambiar de disco |
| Options (Start) | Seguir donde lo dejaste |
| Share (Back) | Pantalla completa |

La lista corta de atajos también está en el programa, en **Ayuda > Controles y atajos**.

## La tele

Lo más importante se elige en dos lugares: el **cable**, en el menú **Cable (consolas)**, y la **tele**, en los ajustes (**F3**). Todo lo demás ya viene con los valores de fábrica de esa tele.

**Cable.** Cambia mucho la imagen:

- **RF (antena / coaxial):** lo que tenía casi todo el mundo con una consola vieja. Imagen más blanda y, con poca señal, nieve. La calidad de la señal va de 45 dB (consola por coaxial, limpia) a 25 dB (canal lejano).
- **Compuesto:** el cable amarillo. Puntos de color que se arrastran en los bordes y colores que se corren un poco.
- **S-Video:** separa brillo y color. Sin puntos que se arrastran y más nítido.
- **RGB:** la señal más limpia, como en un monitor de estudio.

Para comparar rápido, **Ctrl+K** pasa por todos los cables, del más limpio al más sucio: RGB, S-Video, compuesto y RF de 45, 35, 29 y 25 dB. **Ctrl+Mayús+K** va al revés; con el mando, botón central + gatillo izquierdo. Al cambiar el cable, la tele o F2, aparece unos 4 segundos abajo a la izquierda un rótulo con la tele y el cable («Sony Trinitron KV-27S25 · RF 29 dB»), que se va solo. El rótulo también sale en «grabar lo que ves», así el video dice qué se está viendo.

**Tele.** Al elegir un modelo, se cargan sus valores de fábrica: el chip que decodifica el color, el filtro que separa brillo y color, la máscara de fósforo, el tamaño del tubo y el punto del haz. Si después cambias algo, la tele aparece como «modificada a mano». **Valores de fábrica** (abajo a la derecha en F3) vuelve a los de esa consola con la tele elegida. Desde la 1.0.0-beta.3 la lista incluye también la JVC AV-27D302 (serie D), la Sony Trinitron KV-32XBR48 y el monitor Commodore 1084S. Desde la 1.0.0-beta.4 están la RCA ColorTrak E13169GM (medida con colorímetro) y la RCA CT-100 de 1954, la primera tele a color fabricada en serie: con sus fósforos, lo que se mueve deja una estela amarilla. Desde la 1.0.0-beta.5 está la Sony Trinitron KV-13M20, la Trinitron chica de 13": su rejilla es la única de las teles de consola que se ve a pantalla completa en una pantalla de 1080. Cada tele de la lista lleva al final cómo sale su rejilla con la imagen que tienes ahora: «rejilla nítida» (píxeles enteros por color: 3 por terna o un múltiplo exacto), «rejilla visible» (se dibuja sin alinear) o «rejilla solo con lupa» (no cabe). Debajo de la lista, una línea da el detalle de la elegida: los píxeles por terna y desde qué alto de imagen se dibuja. La primera opción de la lista, la **tele hipotética** (antes «Ninguna en particular»; la tele por defecto), usa los valores propios de cada consola y una rejilla de apertura cuyo paso se calcula para que cada terna mida exactamente 3 píxeles: la rejilla sale nítida en cualquier resolución y tamaño de ventana. No es un modelo real: en 1080, por ejemplo, su rejilla es más gruesa que la de cualquier tele de ese tamaño. El **Commodore 1084S hipotético**, el último de la lista, es el monitor de Commodore con todos sus valores (decodificador, sin peine, blanco frío, 13") y su máscara de ranuras (el patrón de ladrillos) ajustada a 3 píxeles por terna, así que se ve nítida en cualquier resolución. En los monitores de DOS, el **Sony Multiscan 15sf hipotético** hace lo mismo con el 15sf: sus valores y su rejilla ajustada a 3 píxeles por terna (ningún monitor de PC real muestra su máscara por debajo de unas 1700 líneas de imagen). El **IBM 5153 hipotético** es el monitor CGA con sus valores y una máscara de puntos en triángulo, de 2 × 2 píxeles por punto, nítida en cualquier resolución. En la de rejilla, la casilla **Hilos amortiguadores** (vista avanzada) dibuja las dos líneas finas horizontales que sostenían la rejilla de los Trinitron grandes; casi no se notan, como en la tele.

**Vista simple y avanzada.** Desde la 1.0.0-beta.5, F3 abre en la **vista simple**, con lo que más cambia la experiencia: la tele (o el monitor de PC), el cable, la proporción, el brillo y el contraste, el desenfoque del ojo, el barrido del haz (F8), el adelanto de cuadros y **Valores de fábrica**. Todo lo demás está detrás de **Avanzado…**, con los valores de fábrica de la tele elegida: elegir una tele los carga igual que siempre, aunque no estén a la vista. Si cambias algo de la tele a mano en la vista avanzada, el título de la lista de teles lo dice también en la vista simple. El programa recuerda qué vista dejaste abierta.

**Ajustes de F3**, por grupos:

| Grupo | Qué se ajusta |
| --- | --- |
| Tele y cable | Modelo de tele, monitor de PC (DOS) y su tarjeta, cable, separador de brillo y color, peine adaptable |
| Color | Color del tubo (fósforos y blanco), decodificador, negro en 7.5 IRE, tinte, gamma del tubo |
| Perillas | Brillo y contraste de la tele, de este juego o de todo el sistema |
| Nitidez | Anchos de banda del brillo y del color, tamaño del punto y su mínimo con poca corriente, realce de bordes, trampa del color, modulación de velocidad (SVM) |
| Tubo | Rejilla de fósforo, halación del vidrio, cola del fósforo, limitador de corriente (ABL), sobrebarrido, arrastre del color cuadro a cuadro, entrelazado campo a campo |
| Imagen | Proporción, resolución interna (PlayStation, N64, PS2), adelanto de cuadros |
| Tamaños | Tamaño de la tele y distancia del sillón; tamaño de tu monitor y distancia a tus ojos (para el desenfoque del ojo, experimental) |
| Experimental | Barrido del haz (F8) y su brillo, desenfoque del ojo, salida HDR y su blanco (sin probar) |

**Perillas de brillo y contraste.** Sirven para compensar tu monitor, que no es un CRT. Por defecto se guardan **por juego**: Ctrl+flechas mientras juegas, o los controles de F3. **Volver a los del sistema** borra los del juego; **Usar estos en todo el sistema** los pasa a todos los juegos de esa consola.

**Rejilla de fósforo.** Viene encendida en todas las teles donde cabe en tu pantalla: se apaga sola si cada terna de fósforos ocupa menos de unos 2.5 píxeles. Por eso los monitores profesionales, con máscaras más finas, no la muestran.

**Cola del fósforo.** Viene encendida. Los fósforos verde y azul de un tubo real no se apagan del todo en un cuadro: lo que se mueve sobre un fondo oscuro deja una estela verde azulada, tenue y corta (en la intro de Donkey Kong Country, el logo de Rare al achicarse). Sobre lo claro no se nota. Se apaga en F3 con la casilla «Cola del fósforo». En la CT-100 la estela es amarilla y mucho más fuerte. Debajo hay un deslizador marcado como **curiosidad**: multiplica la persistencia de los fósforos de ×0 a ×8. No es física (×1 es el dato medido) y no se guarda: vuelve a ×1 cada vez que abres el programa.

**F2** quita la tele y muestra los píxeles tal como salen de la consola, para comparar.

**Salida HDR (experimental, sin probar).** Nadie la ha visto funcionar todavía en un monitor HDR real: se escribió sin uno para probarla. Viene apagada y se enciende en F3. Solo actúa si Windows tiene el HDR encendido en el monitor de la ventana; si no, todo sigue en SDR. Con HDR, el blanco de la imagen queda en los nits que elijas (200 por defecto) y la luz que el monitor da por encima se usa para lo que un CRT sí hacía: la rejilla entera también sobre el blanco y el barrido del haz (F8) sin perder brillo. Las capturas, las grabaciones y los videos exportados siguen saliendo en SDR. Si tienes un monitor HDR y lo pruebas, manda registro.txt y una foto de la pantalla.

## Pasar una ventana por la tele

Cualquier ventana abierta en Windows (el navegador con YouTube, un reproductor de video, otro programa) se puede ver en la tele simulada, como si fuera una consola más.

1. Abre el video o el programa y deja su ventana abierta. Puede quedar tapada por Retro Perceptual, pero no minimizada.
2. En **Archivo > Pasar una ventana por la tele…** elige la ventana en la lista.
3. Elige cable y tele como con cualquier consola. Tiene sus propios ajustes en F3, separados de los juegos.

La imagen llega como la de un reproductor de DVD: 480 líneas entrelazadas, 4:3. Se toma solo el interior de la ventana, sin la barra de título; si no es 4:3, quedan franjas negras arriba y abajo o a los lados. Funcionan la lupa, la cámara lenta, F12 y la grabación.

* **Sonido:** lo sigue dando el programa capturado, y llega uno o dos cuadros antes que la imagen.
* **YouTube sin pantalla completa:** cambia `youtube.com/watch?v=CÓDIGO` por `youtube.com/embed/CÓDIGO` y maximiza la ventana del navegador. La página muestra solo el reproductor.
* **Pantalla negra:** el video a pantalla completa del navegador (F11) suele salir en negro, porque el navegador lo manda directo a la tarjeta gráfica. Usa el truco de arriba, o desactiva en el navegador «Usar aceleración de gráficos cuando esté disponible». El video con protección anticopia (Netflix, Disney+ y parecidos) siempre sale en negro.
* **Borde amarillo:** Windows dibuja un borde amarillo alrededor de la ventana capturada, para avisar que se está capturando. No aparece en la tele.
* Hace falta Windows 10 versión 1903 o posterior. Si la ventana se cierra, queda la última imagen.

## Cámara lenta del haz

**Ctrl+M** (Ctrl+Alt+M en DOS) muestra cómo se forma la imagen en el tubo: el haz recorre la pantalla línea por línea, con los tiempos reales de cada consola, y cada fósforo se apaga con su curva medida. Es como apuntar al tubo con una cámara de alta velocidad. Sirve en todas las consolas y en los monitores de PC, menos en la tele por compuesto de la CGA.

Mientras dura, la consola avanza un cuadro cada vez que el haz termina un barrido, y los mandos no llegan al juego. Solo hay sonido en el paso más rápido.

| Tecla | Mando | Qué hace |
| --- | --- | --- |
| + / − | R1 / L1 | Velocidad ×2 o ÷2. El paso más rápido («ojo») junta un barrido entero por refresco: lo que ve el ojo, a velocidad real y con sonido |
| Espacio | Cruz (A) | Pausa / seguir |
| ← / → | Cruceta | Un octavo de línea atrás / adelante |
| ↑ / ↓ | Cruceta | Una línea entera atrás / adelante |
| E / D |  | Exposición ×2 o ÷2 (amplifica la luz) |
| A |  | Exposición automática (encendida por defecto) |
| G | Triángulo (Y) | Mostrar u ocultar lo ya dibujado |
| H | Cuadrado (X) | Mostrar u ocultar el recuadro de ayuda |
| Esc | Start, o central + círculo (B) | Salir |

**Exposición automática.** A velocidades muy bajas, cada refresco junta tan poco tiempo de tele que casi toda la luz del fósforo queda fuera, y la imagen saldría casi negra, igual que en una cámara de alta velocidad. La exposición automática sube la ganancia para que se vean el punto y su estela; la tecla A la apaga y deja la luz real.

Para grabar la cámara lenta, usa **Grabar lo que ves** (Ctrl+Mayús+F12).

## Pausa y lupa

**Pausa.** **Ctrl+P** o la tecla **Pausa** detienen el juego y dejan la imagen en pantalla con toda la simulación de la tele. **Ctrl+punto** avanza un cuadro; si el juego no estaba en pausa, primero lo pausa. Con el mando: botón central + cruz para pausar, botón central + cruceta abajo para avanzar. En pausa se pueden cambiar los ajustes de F3 y ver el resultado sobre la imagen quieta.

**Lupa.** **Ctrl+L** muestra un cuadrado que sigue al ratón con la imagen ampliada. No agranda los píxeles de tu pantalla: vuelve a dibujar esa zona del tubo con más detalle, como si acercaras el ojo al vidrio. Por eso dentro de la lupa se ve la rejilla de fósforo aunque en la imagen normal no quepa (en los monitores de máscara fina, por ejemplo), y la forma real del punto del haz. La **rueda del ratón** cambia el aumento: 2, 3, 4, 6, 8, 12 o 16 veces (empieza en 4). En DOS la lupa es Ctrl+Alt+L, y al encenderla el juego suelta el ratón para que puedas mover la lupa y usar la rueda; con un clic vuelve al juego cuando apagas la lupa. Con la lupa puesta, F12 guarda dos archivos: la captura normal y otro con solo el cuadrado de la lupa (su nombre termina en «lupa 4x», con el aumento). En los monitores de DOS la lupa muestra su máscara: puntos de fósforo en triángulo en los IBM y el NEC, y franjas en el Sony Trinitron.

Sirve para mirar de cerca:

- la rejilla de fósforo, entera también sobre el blanco: la lupa baja su brillo para que las franjas de fósforo no se saturen, así que se ve más oscura que la imagen normal;
- el perfil del haz y las líneas de barrido;
- el sangrado del color y los puntos que se arrastran en el compuesto.

Funciona jugando, en pausa y en la cámara lenta. En DOS es Ctrl+Alt+L, con el ratón suelto (Ctrl+F10).

Una forma de explorar: pausa (Ctrl+P), lupa (Ctrl+L) y recorre un borde claro sobre fondo oscuro.

## Grabar video

Hay dos grabadoras. Las dos guardan en **Videos\\Retro Perceptual** y necesitan **ffmpeg** para crear el video.

|  | Grabar el juego | Grabar lo que ves |
| --- | --- | --- |
| Atajo | Ctrl+F12 (mando: central + cruceta arriba) | Ctrl+Mayús+F12 |
| Qué guarda | La salida de la consola: cada cuadro y el sonido | La pantalla tal cual, con el sonido de los parlantes |
| Cámara lenta, lupa, pausa, F8 | No | Sí |
| Tamaño del video | El que elijas al exportar, hasta 4K | El de la ventana al empezar |
| Cambiar la tele después | Sí: se exporta otra vez con otros ajustes | No |
| Cuándo se crea el video | Al exportar | Al parar la grabación |

Las dos no corren a la vez: si empiezas una, la otra se detiene.

### Grabar el juego y exportar

1. **Ctrl+F12** empieza a grabar; el título muestra «● GRABANDO». Juega. **Ctrl+F12** otra vez para parar.
2. Con el **mismo juego abierto**, elige **Imagen > Exportar grabación…** y el archivo .rpv.
3. El tamaño se elige antes en **Imagen > Resolución del video exportado**: tamaño de la ventana, 1080p, 1440p o 4K (por defecto). La tele se calcula directamente a ese tamaño, así que la rejilla sale a su escala real.
4. Exportar es lento en 4K, unos cuantos cuadros por segundo. El avance se ve en el título y **Esc** cancela.

Para comparar ajustes con la misma partida: cambia la tele, el cable o F2 y exporta otra vez. Cada video lleva en el nombre la tele, el cable y el tamaño, así que ninguno pisa al anterior. Los ajustes se pueden cambiar en pausa, sin jugar.

La grabación ocupa de unos 2 a 20 MB por segundo de juego, según la consola (cálculo estimado).

### Grabar lo que ves

**Ctrl+Mayús+F12** empieza y termina (en DOS, solo desde el menú **Imagen**). Graba a 60 cuadros por segundo. Los avisos en pantalla no salen en el video: mientras grabas aparecen solo en el título. Con una tarjeta NVIDIA codifica con NVENC sin frenar el juego; con otras tarjetas usa libx264, que puede no alcanzar en ventanas grandes. En ese caso repite cuadros para no desfasarse del sonido.

Es la manera de grabar la cámara lenta y la lupa. Para YouTube conviene ampliar el video al doble, con vecino más cercano.

### ffmpeg

Al crear un video, el programa busca ffmpeg al lado del programa, en el PATH de Windows (winget, Chocolatey, Scoop) y en los lugares típicos. Si no encuentra uno con el codificador libx264, ofrece:

- **Descargarlo ahora:** la versión «essentials» de gyan.dev, unos 110 MB. Se comprueba con la suma SHA-256 publicada antes de usarlo.
- **Abrir la página** para bajarlo a mano y poner ffmpeg.exe (de la carpeta bin) al lado del programa.
- **Exportar como imágenes PNG** y el sonido en WAV (solo para la grabación del juego).

Nunca descarga nada sin que lo elijas.

Los videos salen en MP4, H.264 4:4:4, que no pierde resolución de color y conserva la rejilla. Se ven con VLC o mpv, y YouTube los acepta; el reproductor de Windows puede no abrirlos.

## Archivos y problemas comunes

| Qué | Dónde |
| --- | --- |
| Juegos y BIOS (por defecto) | Documentos\\Retro Perceptual\\Juegos y \\BIOS |
| Partidas, estados, ajustes y registro.txt | %APPDATA%\\RetroPerceptual |
| Capturas (F12) | Imágenes\\Retro Perceptual |
| Grabaciones y videos | Videos\\Retro Perceptual |

**Si algo falla, el primer paso es registro.txt**, en %APPDATA%\\RetroPerceptual. Anota la versión, la tarjeta de video, el núcleo y sus opciones, los tiempos de la cadena y cada error. Es lo que hay que mandar al reportar un problema, junto con el juego, la tele y el cable que usabas.

- **La pantalla queda negra:** prueba con F2 (píxeles crudos). Si con F2 se ve, el problema está en la simulación; si tampoco, en el núcleo o la tarjeta. En los dos casos, manda registro.txt.
- **El juego pide un BIOS:** el aviso dice qué archivo falta y dónde va. Tiene que ser exactamente ese archivo, de la región del juego.
- **No responde el mando:** mira en F6 si aparece detectado. Si no, desconéctalo y vuelve a conectarlo con el programa abierto.
- **Va lento o a tirones:** F4 muestra la velocidad del juego, el tiempo de la tarjeta y los cortes de sonido. El barrido del haz (F8) necesita una pantalla de 120 Hz o más, a frecuencia fija, y un ritmo muy estable. Si el monitor usa G-SYNC, FreeSync o la frecuencia dinámica de Windows, el barrido pierde refrescos: ponlo en frecuencia fija (en el panel de NVIDIA o AMD, o en Configuración › Pantalla › Pantalla avanzada). Si aun así parpadea, apágalo. Funciona mejor en consolas 2D (NES, Super Nintendo, Mega Drive, PC Engine), que emulan cada cuadro en 1 a 2 ms. En las 3D (PlayStation, Nintendo 64, PlayStation 2, GameCube) la emulación tarda más y varía de un cuadro a otro (la PlayStation con Doom, 5 a 6 ms), y la PlayStation 2 y la GameCube además dibujan con la misma tarjeta que tiene que entregar cada refresco: se pierden más refrescos y se ven destellos (en las pruebas, unos 10 cada 10 segundos en PlayStation, contra 0 a 2 en Super Nintendo). En 3D conviene dejarlo apagado. **F8 con reloj propio (prueba, desde la 1.0.0-beta.6):** en la vista avanzada de F3. El haz lleva su propio reloj en vez de contar refrescos: el juego va a su velocidad exacta, funciona también en monitores de 144 o 165 Hz, y un refresco perdido ya no repite una franja. Si lo pruebas, cuenta si ves más o menos destellos que sin él.
- **La imagen se ve muy oscura o muy clara:** ajusta el brillo y el contraste con Ctrl+flechas. Tu monitor no es un CRT y cada pantalla responde distinto.
- **No se crea el video:** revisa el archivo «… ffmpeg.txt» que queda junto a la grabación. Hace falta un ffmpeg con libx264, como el de gyan.dev.

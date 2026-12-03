# RetroMusic · Midnight en Nintendo 3DS

Compilación del 3 de diciembre de 2026. El archivo incluye la interfaz de ambas pantallas, el motor MP3 y el lector de atlas. Se probó en Azahar 2126.2 con perfil Old 3DS, DSP HLE, velocidad al 100 % y una SD emulada independiente.

[Descargar RetroMusic.3dsx](../../builds/phase-02/RetroMusic.3dsx) · [Instalación y controles](../../README.md)

## Capturas del binario

![Dos pantallas de RetroMusic en ocho capturas de Azahar](capturas.jpg)

Las imágenes completas conservan la ventana del emulador. Las dos escenas animadas son paisajes originales de prueba, instalados como **QA Orbita** y **QA Marea**. Los seis espacios de los gatitos aprobados aparecen como *Por importar*.

[Inicio](home.png) · [Biblioteca](library.png) · [Álbum](album.png) · [Buddy Órbita](buddy.png) · [Buddy Marea](buddy2.png) · [Vinilo](vinyl.png) · [Visualizador](visualizer.png) · [Selector de Music Buddies](selector.png)

## La aplicación nativa

- **Álbum** muestra la carátula embebida, artista, álbum, progreso y amplitud de la señal. **Buddy** reserva la parte central de la pantalla para el clip. **Vinilo** acelera y frena su giro según la reproducción. **Visualizador** representa 32 picos consecutivos de amplitud del bloque PCM que está sonando.
- La pantalla táctil permite buscar por título, artista y álbum, listar miniaturas, elegir un artista, administrar favoritas y controlar la reproducción desde las cuatro pestañas. Las favoritas persisten en la SD. El teclado de búsqueda se dibuja dentro de la aplicación y la música continúa al escribir.
- La tipografía proporcional incluye los caracteres latinos usados por la interfaz. Los acentos de color provienen de un histograma de la carátula. La interfaz aclara el tono para los controles y conserva el texto principal claro sobre fondos oscuros. Las pistas sin portada compatible reciben la ilustración original y la paleta Midnight Lavender.
- El motor lee ID3v2.3 y v2.4, prefiere la imagen frontal APIC y admite JPEG y PNG. Acota la lectura de tags a 16 MiB y cada APIC a 2 MiB. Las imágenes se limitan a 2,048 píxeles por lado y 1,048,576 píxeles totales antes de decodificarlas. Cabeceras extendidas o con desincronización global quedan fuera de este lector. El teclado de búsqueda admite letras latinas básicas y espacios.
- El reproductor busca hasta 2,048 MP3. En tarjetas grandes el escaneo de etiquetas al arrancar y el cálculo de duración de archivos sin índice pueden tardar. La suspensión, tiempos de acceso de una SD física, latencia de salida y consumo aún requieren pruebas en consola.

## Motor de animación y presupuestos

El conversor escala conservando el encuadre, añade relleno transparente y escribe páginas de textura en el orden de memoria que utiliza la GPU de 3DS. La entrada del reproductor es un único `buddy.rmb`. El formato actual RMB2 usa RGBA8. También se leen atlas RMB1. La reproducción usa un reloj que vuelve al primer fotograma al terminar el bucle. El cambio de clip y el cambio de modo tienen fundido de entrada.

| Recurso | Presupuesto y comportamiento |
|---|---|
| Atlas | Hasta dos páginas de 512 × 512 RGBA8 residentes, 2 MiB entre ambas. Se carga la página necesaria desde la SD. |
| Carátulas | Seis texturas en caché de hasta 128 × 128 RGBA8, 384 KiB. La ilustración incluida y el atlas de tipografía se cargan aparte. |
| Decodificación de portada | Hasta 2 MiB de entrada y 4 MiB de salida RGBA temporal, además de la memoria de trabajo del decodificador. |
| Audio | Hilo dedicado, pila de 64 KiB y 3 bloques NDSP de 2,048 frames, con 24 KiB reservados para PCM estéreo. La animación toma su fotograma del reloj y puede saltarse uno si se retrasa la lectura de SD. |

El selector prioriza las seis decisiones del manifiesto. Se puede activar un clip local, apagarlo o cambiar aleatoriamente entre los disponibles. Con Aleatorio activo se elige otro al cambiar de pista cuando hay más de uno instalado.

## Los seis gatitos y sus permisos

El manifiesto de selección local contenía exactamente las seis entradas siguientes con estado `Approved`. Se revisaron sus publicaciones. Ninguna aportó una licencia verificable para redistribuir la animación en RetroMusic. El repositorio conserva sus nombres y enlaces. Para instalarlas en la SD se necesita una copia local autorizada. Los recursos de prueba ocupan directorios independientes.

| Selección | Identificador para el importador | Publicación |
|---|---|---|
| Turno de noche | `teclado` | [Kyoziinnbit](https://mx.pinterest.com/pin/644648134205725678/) |
| Siesta sobre el teclado | `1108116163805986533` | [liam3d](https://tenor.com/view/bagel-sleeping-cat-dave-bagel-sleeping-cat-retro-gif-1108116163805986533) |
| Después de medianoche | `2600291139523033987` | [liam3d](https://tenor.com/view/bagel-dave-bagel-sleeping-cat-ps1-gif-2600291139523033987) |
| Audífonos en el jardín | `1047841227437985837` | [dobbbyyyy](https://tenor.com/view/lowpoly-cat-gif-1047841227437985837) |
| Diadema rosa · sí | `4119028543661935555` | [DarkWolf197](https://tenor.com/view/low-poly-cat-headphones-meme-yes-gif-4119028543661935555) |
| Diadema rosa · no | `18390394343107465318` | [DarkWolf197](https://tenor.com/view/low-poly-cat-headphones-meme-no-gif-18390394343107465318) |

Para verificar las variantes de **Diadema rosa** se compararon los GIF y las secuencias decodificadas de fotogramas. *Sí* tiene 22 fotogramas y 15 imágenes distintas. *No* tiene 28 y 19, respectivamente. También difieren las huellas SHA-256 de los archivos originales.

| Variante | Bytes | SHA-256 del GIF |
|---|---:|---|
| Sí | 271,552 | `a89202a3690f2453de0a2c99073569eb96a9d399db51e89b720593d317713915` |
| No | 306,311 | `693d2ad798c8d52d49b687c99068ee6e7668ca078cca1068b6eba291af573712` |

También se localizaron las dos publicaciones que corresponden a las capturas originales de referencia. En la espacial coinciden el clip HLS, el horizonte y el gatito con audífonos. En la de leche coinciden el gatito facetado, el cartón azul, el vaso, la mesa y la marca CapCut. Las publicaciones identifican a Nagini_XD y 954rk respectivamente. Sigue pendiente acreditar a quien creó las animaciones y conseguir autorización. [Referencia espacial](https://mx.pinterest.com/pin/1009510072742798582/) · [Referencia de leche](https://mx.pinterest.com/pin/1113866920352378776/)

## Pruebas del 3 de diciembre

| Comprobación | Evidencia |
|---|---|
| Compilación | `make -j4` produjo el ejecutable ARMv6K con RomFS, de 824,424 bytes. Una segunda compilación tras formatear el código dio el mismo SHA-256. |
| Decodificación | `make test` pasó biblioteca, mono/estéreo, energía PCM, fin de archivo, seek, reapertura y rechazo de archivos dañados. |
| Metadatos y atlas | Se verificaron etiquetas Unicode v2.3 y v2.4, posición exacta de APIC, archivo truncado, instalación local, dimensiones, tamaño binario y relleno transparente. |
| Pantallas y controles | Se cambió de pista desde Biblioteca, se recorrieron los cuatro modos con el audio activo, se cambiaron ambos atlas desde Buddy y se usó el teclado táctil para buscar. La favorita apareció en el archivo de la SD. |
| Pausa y reanudación | En tres mediciones de la salida del emulador, el pico pasó de 0.1812 a 0.0000 al pausar y a 0.1988 al reanudar, en escala lineal de 0 a 1. |
| Salida de audio | En el binario final se capturaron 95.90 s del audio de Azahar mediante ScreenCaptureKit, con pico 0.20494. Se recibieron 4,795 bloques y 9,206,400 muestras contando ambos canales. Cuatro bloques de 20 ms presentaron nivel inferior a 0.0001, todos aislados. El propio MP3 contiene pausas breves periódicas. Las marcas de tiempo de la captura fueron continuas. |

La [sesión registrada](session.csv) abarca **26 min 03 s**, con una muestra aproximadamente cada 10 s. Incluye reproducción, fin natural de la cola y un nuevo arranque desde la biblioteca. Entre los segundos 15.16 y 686.61 de *Marea nocturna* se recogieron 68 muestras con el mismo Buddy activo. Durante esos **11 min 11 s** las 68 lecturas mostraron **26,903,552 bytes de memoria lineal libre** y **186,464 bytes de heap en uso**. El contador de vaciados completos inesperados de la cola NDSP permaneció en **cero** durante toda la sesión. Al desactivar el Buddy mientras sonaba *Moonrise* se recuperaron exactamente 2,097,152 bytes de memoria lineal. Activar Aleatorio cambió la escena y el siguiente cambio de pista volvió a seleccionar un clip.

Una segunda medición de la salida de Azahar cubrió 96.00 s y 4,800 bloques, con pico 0.20493. Hubo tres bloques silenciosos aislados y continuidad en sus marcas de tiempo. Las muestras de memoria corresponden al proceso emulado y excluyen memoria del sistema anfitrión. La captura mide la salida digital de Azahar. La prueba en altavoces o audífonos de una consola física queda pendiente.

Para reproducir la medición, crea un archivo vacío `/3ds/RetroMusic/measure.flag` en una SD de prueba antes de arrancar. RetroMusic añade una línea a `/3ds/RetroMusic/session.csv` cada 10 s. En el CSV entregado se añadió la cabecera. `track` y `buddy` son índices desde cero y −1 indica que no hay selección. Los modos 0–3 son Álbum, Buddy, Vinilo y Visualizador. Los estados 0–3 son listo, reproduciendo, en pausa y fin de cola.

## Historial de esta fase

| Commit | Cambio |
|---|---|
| `ce48f6c` | Metadatos, carátulas, tipografía y recursos propios. |
| `36f9ab0` | Reproducción de atlas locales y caché de GPU. |
| `301913b` | Cuatro modos Midnight y navegación táctil nativa. |
| `123f06a` | Color RGBA8, importador, pruebas y medición de NDSP. |
| `03962e7` | Filtro por artista, contraste y límites de portada. |
| `27f434e` | Formato del código y compilación idéntica byte por byte. |
| `8e6b412` | Referencias de leche y espacio verificadas en la galería local. |
| `53e2787` | Copia privada del binario probado. |

SHA-256 del ejecutable `e368969cf311e982b9f701401cb4c1e6dd4bd74a0f5b20ecb97c7d0f5955e424`. El binario y este informe se entregan en la rama privada `main`.

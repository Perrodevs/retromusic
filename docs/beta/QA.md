# RetroMusic Midnight Edition · informe de la beta 1.0.0-beta.1

Informe histórico de la compilación anterior. La [auditoría final del candidato](FINAL_QA.md) contiene las mediciones y los hashes vigentes.

**3 de diciembre de 2026.** El ejecutable preparado para Homebrew Launcher se verificó en Azahar 2126.2 para macOS con límite de velocidad de 100 %, backend Vulkan y perfiles separados de Old y New 3DS. La sesión musical usó pistas y portadas propias de RetroMusic. La SD distribuida empieza vacía de música.

## Resultado de reproducción

En el perfil Old 3DS registramos **12 min 11 s entre la primera y la última muestra en reproducción**. Marea nocturna llegó al final y el reproductor avanzó por las dos pistas siguientes hasta terminar la cola. Se recogieron 74 muestras durante la música y 699 en estado finalizado. El registro completo cubre **2 h 08 min 49 s** incluyendo el tiempo tras terminar la música. El contador de vaciados inesperados de la cola NDSP permaneció en **cero**. [Registro del reproductor](measurements/old-3ds-session.csv)

La salida digital del proceso se midió también con ScreenCaptureKit. En 95.08 s hubo 4,754 bloques de 20 ms, pico de 0.2049 y cuatro bloques silenciosos aislados. La mayor discontinuidad entre marcas de tiempo fue inferior a 0.000001 s. Al analizar por separado los primeros 105 s del MP3 original, FFmpeg detectó cuatro silencios de 36 ms, uno cada 23.064 s. La cuenta concuerda con la salida digital. La captura conservó agregados y no permite alinear cada silencio individual. Al abrir el 3DSX extraído del ZIP, los picos en reproducción, pausa y reanudación fueron 0.1910, 0.0000 y 0.1872. [Mediciones de audio](measurements/audio.txt)

| Medición durante la reproducción | Resultado observado |
|---|---|
| FPS de Álbum (44 ventanas de ~10 s) | Mínimo 58.83, mediana 58.93, máximo 59.73 |
| FPS de las tres vistas | Mediana 58.93. La primera ventana de arranque con Visualizador dio 26.88. Las 73 posteriores quedaron entre 58.83 y 59.73 |
| C3D processing / drawing | Medianas de 1.126 y 0.498 ms por cuadro muestreado |
| Último bloque decodificado por el hilo de MP3 | Mediana de 1.764 ms, máximo muestreado de 2.366 ms. El indicador también recoge lecturas cortas de fin de archivo |
| RAM del invitado | Heap usado entre 186,136 y 186,512 bytes, incluida la actividad de la interfaz. Memoria lineal libre de 27.09 MiB. Las cifras describen estos contadores y pistas |
| Texturas residentes en esta sesión | 2.00 MiB de fuente, disco y carátulas actualmente cargadas. Cambia según las portadas |
| Proceso Azahar en macOS, 30 muestras | CPU del proceso entre 9.3 y 11.4 %, mediana de 10.3 %. RSS entre 327,008 y 327,184 KiB. Son mediciones del emulador en el Mac. [Muestras](measurements/host.csv) |
| Ahorro de energía | En el perfil New, la misma pantalla en pausa pasó de ~59.6 a ~29.8 FPS con el ajuste. Se verificó reproducción en esa configuración. El consumo en batería requiere consola |

Se revisó el costo del dibujo de los bordes y controles. Los arcos ahora calculan las constantes trigonométricas por arco y avanzan sus vértices mediante rotación. El motor de audio sigue en su propio hilo con tres bloques de 2,048 cuadros PCM. En esta sesión, las ventanas estables de Álbum superaron los 54 FPS observados anteriormente. No se aisló una causa única para aquella lectura. Los tiempos de Citro3D corresponden al entorno emulado. Azahar reportó que su servicio de configuración de CPU New 3DS está parcialmente implementado.

## Escaneo de biblioteca

Los perfiles usaron diez subcarpetas y MP3 sintéticos válidos de 0.3 s con etiquetas idénticas y rutas distintas. Cada lectura en caliente se hizo tras cerrar y volver a abrir la aplicación conservando el índice de la medición anterior. Las cifras suman enumeración y metadatos. Se midió una vez por combinación, en almacenamiento local emulado. [Datos con las dos etapas del escaneo](measurements/library.csv)

| Pistas | Primer índice | Con caché |
|---:|---:|---:|
| 0 | 0.065 s | — |
| 10 | 1.168 s | 0.775 s |
| 100 | 7.184 s | 3.784 s |
| 500 | 34.008 s | 17.373 s |
| 1,000 | 67.822 s | 34.416 s |

Se evitó consultar los atributos completos de cada entrada durante la enumeración cuando el directorio ya indica su tipo. Con 100 pistas, esa etapa pasó de 4.058 a 0.377 s en los perfiles probados. El índice sigue consultando tamaño y fecha de cada archivo. El escaneo es síncrono, se hace visible durante el arranque y una actualización manual reinicia el reproductor. El límite es de 2,048 canciones.

## Pruebas funcionales y auditoría

| Área | Resultado y alcance |
|---|---|
| Instalación limpia | Con cero pistas se mostraron bienvenida, controles, ruta Music y biblioteca vacía. Después de agregar dos MP3 con metadatos y uno dañado, la actualización manual encontró las tres rutas. |
| Playlists | Desde el táctil se creó una lista, se añadieron dos archivos, se cambió su orden, se renombró y se reprodujo en aleatorio. Tras reiniciar aparecieron las dos pistas en el orden guardado. Se quitó una y se eliminó la lista. Se comprobaron los SHA256 de los tres archivos de música antes y después. |
| Biblioteca y ajustes | Se ejercitaron búsqueda con teclado del sistema, filtros, favoritos, historial, cambio de idioma, ahorro y rescan. Se verificaron los datos persistentes y las filas resultantes. [Ajustes en inglés](screens/english.jpg) El nombre de la pista puede repetirse para archivos diferentes. |
| Controles | Salida digital distinta de cero tras iniciar y reanudar, silencio al pausar. Se probaron cambios rápidos con L/R, apertura del reproductor desde el mini, cola con entrada añadida, avance de fin de pista y salto táctil de 25 a 17 s estando en pausa. Tras reiniciar se restauró la posición en pausa. En «Repetir una» una pista de 36 s regresó al inicio tras un salto a 0:35. En «Repetir todas» el fin de la última pista de una cola de favoritas abrió la primera. |
| Arte y medios defectuosos | La cubierta PNG embebida se mostró en el reproductor. Un PNG local de 2,049 × 530 fue rechazado, se mostró «Sin carátula» y su MP3 siguió sonando. En el siguiente arranque una imagen local de 140 × 80 del mismo nombre sí se mostró con su paleta. Un MP3 corrupto produjo el estado previsto y se pudo elegir una pista válida. [Imagen rechazada](screens/oversized.jpg) · [Imagen local admitida](screens/sidecar.jpg) |
| Persistencia y archivos | Las pruebas de host verificaron respaldo ante un registro roto, rechazo de campos excesivos, invalidación del índice, rutas largas, ocultos y ciclos por enlaces simbólicos. El tamaño de imágenes se valida antes de descomprimirlas. Los archivos de audio del usuario se abren para lectura. |
| Concurrencia y memoria | Se revisaron el cierre del trabajador, el bloqueo sobre comandos y estado compartido, la liberación de buffers NDSP, texturas y archivos. Se ejecutaron las suites C++ de audio y estado con ASan/UBSan. Las mediciones cubren cargas concretas. Se mantienen pendientes las pruebas de extracción de SD, alimentación interrumpida y hardware. |
| Empaquetado | Se generó dos veces el mismo ZIP desde una lista explícita de archivos. Pasaron la prueba de CRC, el manifiesto SHA256 interno y el externo. Se volvió a arrancar el 3DSX extraído. El paquete contiene ejecutable, SMDH, documentación y licencias. |

Las cuatro órdenes de `make test` pasaron. Comprenden biblioteca y audio mono/estéreo, duración, seek y EOF, estudio/galería histórica, etiquetas ID3v2.3/v2.4 y APIC, conversor de atlas, estado de listas, repetición, aleatorio, colas, caché e índices de 10 a 1,000 pistas.

## Capturas y entrega

Capturas de las dos pantallas de Azahar con recursos de prueba propios. El GIF se montó con fotogramas sucesivos de la aplicación.

[Álbum](screens/album.jpg) · [Vinilo](screens/vinyl.jpg) · [Visualizador](screens/visualizer.jpg) · [Inicio](screens/home.jpg) · [Biblioteca](screens/library.jpg) · [Reproductor y mini reproductor](screens/player.jpg) · [Ajustes](screens/settings.jpg) · [Lista restaurada](screens/playlist.jpg) · [Cola](screens/queue.jpg) · [Bienvenida](screens/welcome.jpg) · [Demo animada](../../assets/release/demo.gif)

El binario procede de `87d720e`, después de los cambios funcionales de `4dec975` y de rendimiento e instrumentación de `e49732c`. El paquete, las licencias y el material promocional se guardaron en `6c4806e`. [ZIP de la beta](../../builds/1.0.0-beta.1/RetroMusic-1.0.0-beta.1.zip) · [Notas de versión](RELEASE_NOTES.md) · [Guía de instalación](INSTALL.md)

| Archivo | SHA256 |
|---|---|
| RetroMusic.3dsx | `bc37cf68e6650b30853c3b20cae0bc6ded8c5d4cd711ee1d29a45d800af8b6c8` |
| RetroMusic.smdh | `e00bb08da05663c5221e6a9c890869d51b7b65456534b51a997a46bb44f77ed5` |
| RetroMusic-1.0.0-beta.1.zip | `17d52a631469df0eb819b6306cf6db1ea113cd29a5f71beb6c092eb8c25f5506` |

**Pendiente en consola física.** Old y New 3DS requieren validación de altavoces, auriculares, controles, estabilidad, batería y suspensión. Se conserva la gestión normal de tapa de libctru. La distribución preparada es 3DSX para Homebrew Launcher. El SDK instalado dispone de 3dsxtool y smdhtool. La generación opcional de CIA queda fuera de esta entrega. [Protocolo para la consola](HARDWARE.md) · [API de suspensión de libctru](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/apt.h)

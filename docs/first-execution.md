# Primera entrega · RetroMusic 0.1.0

Repositorio privado [Perrodevs/retromusic](https://github.com/Perrodevs/retromusic), rama main. Desarrollo de PolloDEV para el día 02 del desafío. La primera ejecución cubre el motor reproducible y las propuestas para revisión. El producto completo conserva las fases del megaprompt.

## Audio y verificación

| Prueba | Resultado observado el 3 de diciembre de 2026 |
|---|---|
| Host con sanitizadores | MP3 de prueba mono y estéreo generados con FFmpeg, lectura hasta EOF, comparación con el total de frames, energía PCM distinta de cero, seek hacia delante y al inicio, cierre y reapertura. Archivo inválido rechazado. Escaneo de subcarpetas, extensión .MP3 y nombre con acento. |
| Build | devkitARM compiló el ELF ARMv6K y 3dsxtool generó RetroMusic.3dsx con SMDH e icono de marca provisional. |
| Azahar 2126.2, DSP HLE, perfil Old 3DS, velocidad configurada al 200 % | El binario encontró Moonrise en la SD emulada, mostró la duración y el avance, y reprodujo el MP3. ScreenCaptureKit midió únicamente la salida de Azahar. En ventanas de dos segundos, pico 0.2083 al reproducir, 0.0000 tras pausar y 0.1812 después de solicitar un salto y reanudar. Escala lineal de amplitud 0–1. No se midieron latencia o cortes de audio en consola. |
| Atlas | Un video sintético 128 × 72 de 1.5 s a 12 fps produjo 12 frames a 8 fps, tres páginas PNG de 512², manifiesto y GIF de revisión. Repetir la operación hacia la misma carpeta se rechazó. Ningún candidato de la galería se convirtió. |
| Estudio local | El navegador cargó las dos resoluciones, los cuatro modos propuestos, Moonrise, la mascota y un catálogo de 17. Capturas reales del modo Álbum, del estudio del Buddy y de la aplicación en Azahar. |
| Persistencia del catálogo | Servidor y manifiesto de prueba aislados: lectura de ambas páginas y el MP3, escritura de tres decisiones concurrentes y reversión de una decisión. |
| Hardware físico | Pendiente en Old/New 3DS. No se probaron por esta vía altavoces, auriculares, suspensión, consumo ni tiempos reales de SD. |

El primer intento de grabación interna de Azahar no pudo cargar la versión compatible de FFmpeg. Para medir el sonido se usó ScreenCaptureKit. Una primera apertura del emulador utilizó el perfil portátil situado junto al paquete preexistente de Azahar. La ejecución medida utilizó una copia de Azahar en local/emulator con SD propia y un marcador de 512 bytes de ceros exclusivo de HLE. Este marcador no sirve para consola.

## Revisión de Music Buddies

- **17 candidatos**: un video de referencia en Pinterest, cinco GIF en Tenor y once modelos de Sketchfab con animaciones declaradas. Los modelos requieren un render previo para convertirlos en clips. Se muestran miniaturas y reproductores del proveedor, con enlace de salida a la publicación.
- **Licencias declaradas**: siete modelos CC Attribution, uno CC Attribution-NonCommercial y nueve entradas con permiso pendiente. Los rótulos provienen de la API o de la publicación. Verificar la licencia concreta y créditos antes de distribuir una conversión.
- **Referencia exacta confirmada**: el [pin del gatito de teclado](https://mx.pinterest.com/pin/644648134205725678/) corresponde a la cuenta Kyoziinnbit y a una de las listas HLS de las referencias locales. La publicación declara una variante 720 × 720 de 9.083 s y su lista especifica 24 fps. No se ha establecido quién creó el modelo y el movimiento. Las escenas de leche y espacio permanecen como capturas privadas con procedencia abierta.
- El JSON del repositorio contiene enlaces y datos bibliográficos. Las capturas fuente, los archivos importados y las decisiones se mantienen en el equipo. El navegador necesita conexión para cargar visores y miniaturas externos. La consola reproduce música offline.
- Approve, Maybe y Reject guardan una elección estética. Repetir una elección la desmarca. Las elecciones persisten en local/selections.json y los GIF/videos importados permanecen en IndexedDB del navegador utilizado.

## Propuestas para aprobar

La pantalla superior prioriza portada y título, y deja la amplitud PCM y el progreso debajo. La inferior reserva espacio permanente para el transporte. El navegador permite revisar inicio, búsqueda, biblioteca y Buddy; los cuatro modos y las cuatro paletas son propuestas de diseño. El binario incluye biblioteca, transporte y dos vistas nativas. La navegación avanzada, carátulas ID3/APIC nativas, índice persistente, playlists, shuffle, repeat y Buddies animados quedan para las siguientes fases.

La mascota provisional es un modelo original construido con malla facetada en Blender. Su render sirve como estudio del icono. La aprobación visual comprende portada, colores, navegación, marca y selección de candidatos. Después se podrá llevar la composición aprobada a Citro2D e integrar únicamente material autorizado.

[Vista de álbum](qa/midnight.jpg) · [Estudio de mascota](qa/buddy-study.jpg) · [Reproducción en Azahar](qa/azahar.png) · [Investigación, herramientas y arquitectura](foundation.md)


## Trazabilidad

| Commit | Entrega |
|---|---|
| d58c9c6 | Repositorio privado, README y exclusiones de archivos locales. |
| 5c0843e | Entorno, referencias visuales, investigación y arquitectura. |
| d4b4858 | Motor de audio, biblioteca SD, controles nativos y primer binario compilable. |
| 9e454fd | Pruebas, pista original reproducible y captura real de Azahar. |
| 6bedaff | Catálogo, decisiones persistentes, conversor de atlas y estudio visual. |

Binario en la raíz del proyecto: `RetroMusic.3dsx`, 232,724 bytes. SHA-256 `99ff0daeb80fc56ca160be4812a6e1ac9774380fdf99d57b8005aca1c78c390b`. Se genera con make. Las fuentes, pruebas y capturas están respaldadas en el repositorio privado.

Para revisar en esta Mac, abre la [galería local](http://127.0.0.1:8742/gallery/) y el [estudio de pantallas](http://127.0.0.1:8742/preview/). Si cierras el servidor, vuelve a ejecutar `python3 tools/studio.py`.

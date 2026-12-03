# Primera ejecución · Midnight Edition 0.1.0

## Entorno comprobado en macOS arm64

macOS 27.0, devkitARM r68, libctru 2.7.0, Citro2D 1.7.0, Citro3D 1.7.1, 3dstools 1.3.1, GNU Make 3.81, Git 2.56, gh 2.103.3, Python 3.15.2, FFmpeg y ffprobe 9.0.2, sips y Blender disponibles. Azahar está instalado localmente. El SDK está en /opt/devkitpro. No se encontró tex3ds en el SDK. Las herramientas de revisión funcionan localmente con Python y el navegador.

## Investigación y decisiones

| Fuente primaria | Actividad observada (último push, año-mes) y licencia | Aplicación a RetroMusic |
|---|---|---|
| [devkitPro buildscripts](https://github.com/devkitPro/buildscripts) y [libctru](https://github.com/devkitPro/libctru) | 2026-10 y 2026-11. Toolchain GCC con licencias por componente. libctru publica las condiciones zlib en README. | Compilar ARMv6K desde macOS. libctru proporciona SD, entrada, ciclo de vida y NDSP. |
| [Streaming NDSP](https://github.com/devkitPro/3ds-examples/tree/master/audio/streaming) | Ejemplos actualizados 2026-01. Consultados como referencia. | Canal PCM16, búferes lineales, limpieza de caché y espera de finalización antes de reutilizar. |
| [Citro2D](https://github.com/devkitPro/citro2d) y [Citro3D](https://github.com/devkitPro/citro3d) | zlib, 2026-02 y 2023-10 | Dos destinos de render. Citro2D dibuja texto y geometría sobre Citro3D. |
| [LimePlayer3DS](https://github.com/oreo639/LimePlayer3DS) y [ctrmus](https://github.com/deltabeard/ctrmus) | GPL-3.0, 2024-12 y 2025-10 | Precedentes de reproducción MP3 en consola. LimePlayer utiliza mpg123, metadatos y una carpeta musical en SD. |
| [Universal-Team/LeafPlayer](https://github.com/Universal-Team/LeafPlayer) | La API devolvió 404 y la búsqueda pública por nombre y plataforma no encontró ese proyecto. | Identidad, licencia y mantenimiento sin verificar. |
| [Video_player_for_3DS, speaker.c](https://github.com/Core-2-Extreme/Video_player_for_3DS/blob/main/source/system/util/speaker.c) | GPL-3.0, 2026-12 | Maneja mono/estéreo, memoria lineal y estados de cola. Usamos una reserva fija. No incorporamos su código ni FFmpeg al binario. |
| [minimp3](https://github.com/lieff/minimp3) | CC0-1.0, 2026-11 | Decodificador pequeño con API extendida. Alternativa si el perfil en consola lo justifica. |
| [dr_mp3](https://github.com/mackron/dr_libs/blob/dfbebc36e7a17a0f9511798c1bd77d96f0e74413/dr_mp3.h) | Dominio público o MIT-0 según cabecera, 2026-11 | Elegido por streaming stdio, PCM16, seek por frame y compilación escalar sin portlibs. Cabecera sin cambios. SHA-256 bd539c0cafee96a73b6075607aa3caae375ca1eda7eeb8479b87b33b16212570. |
| [TagLib](https://github.com/taglib/taglib) y [stb_image](https://github.com/nothings/stb/blob/master/stb_image.h) | LGPL/MPL y dominio público/MIT respectivamente, 2026-11 y 2026-12 | Candidatos para ID3/APIC e imágenes. Port y memoria en 3DS pendientes. Usar límites de tamaño antes de descomprimir y cachear miniatura/paleta por ruta, tamaño y fecha. |
| [tex3ds](https://github.com/devkitPro/tex3ds) | GPL-3.0, 2024-10 | Empaquetador de desarrollo. Evaluar atlas convertidos fuera de la consola, con filtrado y dimensiones de potencia de dos. |

## Arquitectura y presupuestos iniciales

La biblioteca enumera MP3 bajo sdmc:/Music antes de iniciar audio. El hilo de audio es dueño del decodificador, del canal y de los tres bloques PCM. La UI envía órdenes y lee instantáneas. Solo se rellena un bloque libre o terminado. La UI pinta la amplitud calculada del PCM. NDSP debe drenar el último bloque antes de avanzar la cola.

Objetivo inicial para Old 3DS: 3 × 2,048 frames × 2 canales × 2 bytes = 24 KiB de PCM, más decodificador, pila y buffers de sistema. A 44.1 kHz son unos 139 ms de cola llena. Para una futura carátula RGBA8 de 128² reservar 64 KiB. Un atlas RGBA4 de 512² ocuparía 512 KiB, sin mipmaps. Mantener un atlas activo y limitar animaciones a 8–12 fps de partida. Son presupuestos, no mediciones físicas. Comparar secuencias contra spritesheets en consola; un GIF o video decodificado en tiempo real compite por CPU con el MP3. Conservar el encuadre, aplicar letterboxing y reducir primero el coste del Buddy.

Fases posteriores: caché ID3, texturas y colores; biblioteca indexada, búsqueda y playlists; ajustes persistentes. Estados propuestos de Buddy: idle al abrir, listening durante audio, dancing con intensidad sostenida, paused al pausar, sleeping en reposo, happy por toque y transición breve al cambiar pista. Solo se asignarán estados con clips aprobados. La reproducción con la tapa cerrada requiere una prueba física de suspensión, reanudación y batería. Mantener el comportamiento del sistema en esta fase.

## Lectura de las referencias

- UI musical: la portada cuadrada y los títulos dominan la vista de escucha; en la biblioteca la misma carátula se reduce y la fila activa conserva controles. Redistribuir la portada y su información en horizontal arriba, con filas táctiles y transporte abajo.
- Leche: gatito beige facetado, mesa de madera, cartón azul, luz cálida y marca CapCut. Conservar la escena entera, incluido el texto de la publicación si forma parte del clip.
- Espacio: ojos grandes, diadema azul grisácea, horizonte curvo y estrellas. Mantener el contraste de la silueta con el cielo.
- Escritorio: gato bicolor con audífonos, teclado y monitor lateral. La iluminación de pantalla y la profundidad del escritorio cuentan la historia. No aislar la cabeza ni estirar un recorte vertical.
- La muestra de paleta coincide con Midnight, Night Blue, Dusk, Lavender y Moonlight. El color claro se reserva para texto y acciones. La identidad propuesta y la portada de prueba son obra nueva.

Las tres capturas de Pinterest identifican escenas y cuentas que las publicaron. La atribución del creador original sigue abierta. Se conservaron las referencias visuales en el equipo, fuera de Git. Los cuatro manifiestos HLS encontrados en Descargas indican variantes, pero por sí solos no identifican al creador ni prueban a qué captura corresponde cada uno.


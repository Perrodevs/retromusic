# RetroMusic — Midnight Edition

Reproductor MP3 offline para Nintendo 3DS de PolloDEV. Día 02 de *30 Days, 30 Projects*.

[Binario Midnight Premium](builds/midnight-premium/RetroMusic.3dsx) · [Comparación de las seis pantallas](docs/midnight-premium/comparaciones.jpg) · [Capturas, pruebas y permisos de los Music Buddies](docs/phase02/README.md)

## Primer arranque

1. Copia `RetroMusic.3dsx` a `/3ds/RetroMusic/` en la SD real o emulada. La prueba de esta versión se realizó en Azahar.
2. Pon tus MP3 dentro de `/Music/` o sus subcarpetas. Puedes probar con la composición original [Moonrise](tools/preview/Moonrise.mp3).
3. Abre RetroMusic desde Azahar o Homebrew Launcher. El backend NDSP en consola requiere el DSP de tu propia 3DS en `/3ds/dspfirm.cdc`. [Implementación de libctru](https://github.com/devkitPro/libctru/blob/master/libctru/source/ndsp/ndsp.c).

## Controles

| Dónde | Acción |
|---|---|
| Barra inferior | Cambiar entre Inicio, Buscar, Biblioteca y Buddy. |
| Biblioteca | Deslizar verticalmente para recorrer las filas y tocar una para reproducir. Tocar Todas, Favoritas o Artista para filtrar. Volver a tocar Artista recorre los nombres. |
| Buscar | Escribir con el teclado táctil y tocar Listo para ver coincidencias de título, artista o álbum. |
| Mini reproductor | Corazón para marcar favorita, pausa para alternar reproducción y flecha para avanzar. Tocar el título abre las vistas y el volumen. |
| Selector con el nombre del modo | Elegir Álbum, Buddy, Vinilo o Visualizador durante la reproducción. |
| Buddy | Tocar un clip instalado, avanzar con Más o elegir Aleatorio o Apagar. |
| A / B | Reproducir la selección o alternar pausa / cerrar el menú abierto o detener. |
| ↑ / ↓ y ← / → | Mover la selección y saltar cinco segundos hacia atrás o adelante. |
| L / R | Pista anterior o siguiente. |
| X / Y / SELECT / START | Siguiente modo visual / favorita / siguiente pestaña / salir. |

El escaneo incluye hasta 2,048 MP3. RetroMusic lee título, artista, álbum y carátula ID3v2.3/v2.4. La imagen de respaldo y el acento Midnight Lavender aparecen cuando falta una portada compatible. Las favoritas se guardan en la SD.

## Importar un Music Buddy

Usa un GIF o video local que tengas permiso de utilizar. El [informe](docs/phase02/README.md) relaciona los seis identificadores con los nombres de la galería. Con Python 3 y FFmpeg instalados:

```sh
python3 tools/import_buddy.py "/ruta/clip-autorizado.mp4" --sd "/Volumes/MI_SD" --slot teclado
```

El importador conserva el encuadre y la transparencia, muestrea a 12 fps por defecto e instala el atlas en `/3ds/RetroMusic/buddies/teclado/buddy.rmb`. Para una fuente de 24 fps se puede pasar `--fps 24`. Ajusta el lienzo con `--width` y `--height`. Vuelve a iniciar RetroMusic después de copiar archivos. Los clips también pueden instalarse en otras carpetas bajo `buddies/` y aparecen con el nombre de su carpeta.

## Desarrollo

`make -j4` genera `RetroMusic.3dsx` con RomFS, icono y metadatos. Requiere devkitARM, libctru, Citro2D, Citro3D y 3dstools. El valor predeterminado de `DEVKITPRO` es `/opt/devkitpro`. `make test` ejecuta las pruebas de host con C++17, Python 3 y FFmpeg.

El estudio web y la galería de selección siguen disponibles para revisión. Ejecuta `python3 tools/studio.py` y abre el [estudio](http://127.0.0.1:8742/preview/) o la [galería](http://127.0.0.1:8742/gallery/).

[Primera ejecución](docs/first-execution.md) · [Investigación y arquitectura](docs/foundation.md)

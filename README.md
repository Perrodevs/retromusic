# RetroMusic — Midnight Edition

Music sounds better after midnight.

Reproductor MP3 offline para Nintendo 3DS de PolloDEV. Día 02 de 30 Days, 30 Projects. Versión en desarrollo 0.1.0.

## Probar en Nintendo 3DS

1. Compila con `make -j4`. El SDK se busca en `/opt/devkitpro`, configurable con `DEVKITPRO`. El resultado es `RetroMusic.3dsx`, con metadatos e icono para Homebrew Launcher.
2. Copia el binario a `/3ds/RetroMusic/RetroMusic.3dsx` en la SD. Coloca tus MP3 en `/Music/` o sus subcarpetas. Para una primera prueba puedes usar la composición original [Moonrise](tools/preview/Moonrise.mp3).
3. Inicia RetroMusic en Homebrew Launcher. El backend NDSP necesita el componente DSP extraído de tu propia consola en `/3ds/dspfirm.cdc`. La UI muestra «Revisa tu DSP» si el servicio no arranca. [Implementación de libctru](https://github.com/devkitPro/libctru/blob/master/libctru/source/ndsp/ndsp.c).

| Control | Acción |
|---|---|
| A o tocar una fila | Reproducir selección, pausar o reanudar |
| ↑ / ↓ | Navegar por la biblioteca |
| ← / → | Retroceder o avanzar 5 s |
| L / R | Pista anterior o siguiente |
| B / X / START | Detener / cambiar entre álbum y amplitud / salir |
| Mini reproductor | Pausar o reanudar |
| Franja inferior | Cambiar página o volumen |

El escaneo inicial indexa hasta 2,048 pistas. Esta versión muestra nombres de archivo y una portada original de respaldo. Al abrir una pista, dr_mp3 obtiene el número de frames para mostrar la duración; en MP3 sin índice esto puede demorar el inicio. Hay avance automático hasta el final de la cola. Si una pista resulta ilegible, el usuario puede elegir otra.

## Estudio de diseño y candidatos

Ejecuta `python3 tools/studio.py` y abre la [previsualización dual](http://127.0.0.1:8742/preview/) o la [galería de candidatos](http://127.0.0.1:8742/gallery/). El servicio solo escucha en la interfaz local. El diseño puede reproducir la pista original incluida, mostrar su espectro y probar audio o carátulas elegidos desde tu Mac.

Para convertir un archivo propio o autorizado tras seleccionarlo:

```sh
python3 tools/convert_buddy.py mi-clip.mp4 local/mi-clip --width 96 --height 96 --fps 10
```

Genera páginas PNG con dimensiones de potencia de dos, JSON y un GIF de previsualización. El importador de atlas nativo corresponde a la fase de animación. Los modelos 3D deben renderizarse antes de este paso.

## Verificación

`make test` ejecuta pruebas de decodificación y biblioteca con sanitizadores en el host y pruebas del servidor de revisión con un manifiesto temporal. Requiere un compilador C++17, Python 3 y FFmpeg. `make` usa devkitARM, libctru, Citro2D, Citro3D y 3dstools.

[Primera entrega y capturas](docs/first-execution.md) · [Investigación técnica y arquitectura](docs/foundation.md)

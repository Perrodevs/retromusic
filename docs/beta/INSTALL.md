# RetroMusic 1.0.0-beta.1 · Midnight Edition

## Español

1. Utiliza una 3DS que ya pueda ejecutar Homebrew Launcher. Apaga la consola antes de manipular la SD. Haz una copia de seguridad de la tarjeta.
2. Extrae el ZIP en tu computadora. Copia el contenido de la carpeta **SD** a la raíz de tu tarjeta. Si ya tienes una instalación, respalda primero la carpeta de RetroMusic. La aplicación queda en `/3ds/RetroMusic/RetroMusic.3dsx`. Conserva el archivo SMDH junto al ejecutable.
3. Para el audio NDSP necesitas el DSP extraído de tu propia consola en `/3ds/dspfirm.cdc`.
4. Coloca tus MP3 en `/Music/` o en sus subcarpetas. Para una pista sin portada embebida, copia una imagen autorizada con el mismo nombre, por ejemplo `Music/Album/Pista.mp3` y `Music/Album/Pista.jpg`.
5. Expulsa la SD, insértala en la consola y abre RetroMusic desde Homebrew Launcher. La primera indexación puede tardar. Toca **Empezar**, abre **Biblioteca** y toca una canción.
6. Toca el título del mini reproductor para abrir el transporte, el orden aleatorio, la repetición y la cola. Usa las flechas de página para ver más opciones. El control central de progreso de ese panel permite saltar a un punto de la pista.
7. Para salir y guardar tu posición pulsa **START**. La próxima sesión restaura la canción en pausa si la restauración está activada. Ajustes permite cambiar el idioma y volver a leer la biblioteca.

A reproduce la selección o confirma. En Inicio, A alterna la pausa. L/R cambian de pista. X cambia la vista superior, Y alterna favorita, SELECT recorre pestañas. En la biblioteca, izquierda/derecha saltan cinco segundos. En los menús, las flechas navegan y B vuelve. B detiene la reproducción en las pantallas principales.

## English

Use a console already set up for Homebrew Launcher. Back up the SD first. Extract the ZIP, then copy the **contents** of SD to the card root. Put the DSP dump from your own console at `/3ds/dspfirm.cdc`. Add your MP3s under `/Music/`. Launch RetroMusic, dismiss the welcome screen and select a song in Library. Switch to English in Settings (Ajustes → Idioma). Tap the mini player title to open the transport and queue. START exits and checkpoints playback. Session restore opens the last song paused.

The app stores its index, playlists, preferences, history and favorites beside the executable. Keep that folder when upgrading. If your OS asks to replace the whole directory, merge its contents and replace only the executable and SMDH. Moved songs need to be added to playlists again.

A SHA256SUMS.txt manifest is included. From the extracted folder, run `shasum -a 256 -c SHA256SUMS.txt` or `sha256sum -c SHA256SUMS.txt`. Real hardware validation is pending.

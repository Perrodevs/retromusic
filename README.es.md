![RetroMusic Midnight Edition](assets/release/banner.png)

# RetroMusic para Nintendo 3DS

Reproductor MP3 sin conexión. La pantalla superior toma sus colores de la portada y ofrece Álbum, Vinilo y Visualizador. La pantalla táctil mantiene el mini reproductor mientras recorres la biblioteca.

**1.0.0-beta.1** · Día 02 de *30 Days, 30 Projects*. [Descargar la beta](https://github.com/Perrodevs/retromusic/releases/tag/v1.0.0-beta.1) · [English](README.md) · [Notas de versión](docs/beta/RELEASE_NOTES.md)

El binario del ZIP se probó en Azahar durante 36 min 53 s con seis pistas y cero vaciados de la cola NDSP registrados. La sesión prevista de una hora se interrumpió. Las pruebas en consola física siguen pendientes.

![Capturas nativas de RetroMusic](assets/release/promo.jpg)

## Instalación

Extrae el ZIP y combina el contenido de **SD** con la raíz de tu tarjeta. La aplicación queda en `/3ds/RetroMusic/RetroMusic.3dsx`, junto a su archivo SMDH. Coloca tu propio volcado del DSP en `/3ds/dspfirm.cdc` y los MP3 en `/Music/` o sus subcarpetas. Abre RetroMusic en Homebrew Launcher. El primer arranque lee la biblioteca y muestra los controles. [Instrucciones detalladas](docs/beta/INSTALL.md)

## Biblioteca y reproducción

- Explora canciones, artistas, álbumes, géneros, favoritas e historial. El botón central de Biblioteca cambia el orden por ruta, título, artista o álbum. Buscar abre el teclado virtual del sistema.
- En Biblioteca → Listas puedes crear, renombrar y eliminar listas, añadir o quitar canciones, reordenarlas y reproducirlas en orden o aleatoriamente. La lista guarda rutas en la SD y conserva los MP3 originales.
- El título del mini reproductor abre el transporte completo con cola, aleatorio, repetir una/todas, volumen y búsqueda de posición. Toca la línea de progreso del panel para saltar a otro punto.
- La carátula puede venir de ID3v2.3/v2.4 o de una imagen local con el mismo nombre del MP3. Ajustes conserva idioma, colores adaptativos, vista inicial, volumen, restauración de sesión y ahorro de energía. Salir con START guarda la canción y el tiempo para volver en pausa.
- A confirma o alterna reproducción desde Inicio. B vuelve o detiene, X cambia la vista, Y marca favorita, L/R cambian de canción, SELECT cambia de pestaña y START sale. Izquierda/derecha saltan cinco segundos o cambian página en un menú. Puedes recorrer las filas con un arrastre vertical.

## Compatibilidad, compilación y arquitectura

Compila con `make -j4` y devkitARM, libctru, Citro2D, Citro3D y 3dstools. Ejecuta `make test` para las pruebas de host. El hilo de audio controla dr_mp3 y NDSP. La interfaz gestiona las texturas, el teclado, la navegación y los datos persistentes. [Arquitectura y compilación](docs/beta/BUILD.md)

El objetivo es Old y New 3DS. La verificación disponible corresponde a emulación. El límite es de 2,048 pistas, el índice se construye de forma síncrona y algunos MP3 grandes tardan en abrirse. Al mover un archivo hay que volver a añadirlo a sus listas. La fuente cubre Latin-1. Las portadas están limitadas a 2 MiB comprimidos y un megapíxel. La restauración guarda pista y posición, mientras la cola de trabajo vive en memoria. [Auditoría final del candidato](docs/beta/FINAL_QA.md) · [Protocolo para consola física](docs/beta/HARDWARE.md)

## Créditos y próximas versiones

Código y arte propios bajo [MIT](LICENSE). Tipografía Manrope bajo SIL OFL 1.1. [Créditos y licencias de dependencias](THIRD_PARTY_NOTICES) · [Demo](assets/release/demo.gif)

La versión 1.1 está reservada para gatitos animados, importación de GIF autorizados, escenas y personalización. La 1.2 contempla formatos adicionales, ecualizador, visualizadores y mejoras de consumo.

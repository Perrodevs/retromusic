# Auditoría final de RetroMusic 1.0.0-beta.1

3 de diciembre de 2026 · Midnight Edition · prerelease para Homebrew Launcher.

**151 casos completados y aprobados.** De los 162 casos de la matriz, 1 se interrumpió, 7 quedaron bloqueados y 3 sin ejecutar. La aprobación sobre toda la matriz es 93.2 %. Cada fila representa una comprobación o una suite con criterio propio. Las 500 etiquetas generadas y las pulsaciones repetidas cuentan dentro de sus respectivos casos.

El 3DSX extraído del ZIP reprodujo 6 canciones personales en Azahar Old 3DS durante **36.88 minutos de reloj**, con 7 cambios de índice observados y 0 vaciados completos inesperados de NDSP registrados. El perfil New 3DS se usó para la demostración y las comprobaciones visuales. Ambos perfiles usaron Azahar 2126.2 en macOS con límite de velocidad al 100 %. La medición se interrumpió antes del objetivo de 60 minutos. La segunda captura digital prolongada quedó sin un resultado consolidado.

[Matriz y mediciones en JSON](measurements/final-qa.json) · [Serie temporal de la aplicación](measurements/rc-session.csv) · [Serie temporal del Mac](measurements/rc-host.csv) · [Paquete verificado](../../builds/1.0.0-beta.1/RetroMusic-1.0.0-beta.1.zip) · [Notas de versión](RELEASE_NOTES.md)

## Código, arquitectura y dependencias

Punto de partida `cfa7e7d`. El ejecutable corresponde a `61b9fb5` y el ZIP con sus manifiestos a `24ae8ee`. El commit que añade este informe se puede consultar con `git log -1 -- docs/beta/FINAL_QA.md`. Las capturas de la biblioteca personal y el HTML de revisión se guardaron fuera de Git.

| Área | Responsabilidad y límites revisados |
|---|---|
| main.cpp y screens/panels.inc | Entrada HID, foco y retorno de menús, búsqueda con teclado del sistema, biblioteca, listas, historial, sesión, preferencias ES/EN y selección de modos. El escaneo manual reconstruye el reproductor y el índice de manera síncrona. |
| audio/decoder, player y queue | dr_mp3 calcula duración y posición. El trabajador controla NDSP con tres bloques de 2,048 cuadros, intercambia comandos bajo bloqueo y publica una copia del estado para dibujo. La cola activa vive en memoria. |
| library/library y storage | Rutas completas, recorrido de subcarpetas, copias de estado acotadas, respaldo, validación del índice y metadatos. Dos rutas con el mismo título permanecen separadas. |
| media/id3, texture y ui | Metadatos ID3v2.3/v2.4, imágenes JPEG/PNG, seis ranuras de texturas, paleta de portada y atlas de Manrope. Se revisaron límites de lectura, geometría de portada, liberación de texturas y temporización de textos. |
| Código histórico | Buddy y conversor permanecen en el árbol. La beta expone tres modos. La galería de escritorio y el conversor conservaron sus pruebas existentes. |
| Construcción | devkitARM r68, libctru 2.7.0, Citro2D 1.7.0, Citro3D 1.7.1 y 3dstools 1.3.1. dr_mp3, stb_image y Manrope se distribuyen con avisos y licencias. [Arquitectura y compilación](BUILD.md) |

## Registro de defectos de producto

| ID | Severidad y causa | Reproducción, resultado anterior y esperado | Corrección y verificación |
|---|---|---|
| RM-01 | P1 · rotación de un archivo primario ilegible sobre el respaldo | Dañar la copia principal, restaurar desde .bak y volver a guardar. El archivo dañado podía sustituir al último respaldo válido. Se esperaba conservar la generación recuperable. | Se valida el destino antes de rotarlo. Regresión de host, límite de escritura y reinicios en Azahar con copias temporales. Corregido. |
| RM-02 | P2 · filtro de directorios con punto inicial | Colocar un MP3 en un álbum cuyo nombre empieza por tres puntos. El escaneo omitía la carpeta y sólo aparecían cinco de las seis pistas. | El recorrido admite el prefijo de elipsis y respeta los ocultos ordinarios. Regresión de escaneo y seis rutas verificadas en el candidato. Corregido. |
| RM-03 | P2 · texto estático limitado por ancho | Reproducir un tema con título, artista o álbum largos. El extremo quedaba inaccesible y el margen derecho de Vinilo era insuficiente. | Desplazamiento con pausas inicial y final, recorte por glifo y reinicio al cambiar de pista. Uso de capturas sucesivas en la resolución nativa de ambas pantallas. Corregido. |
| RM-04 | P2 · separadores internos de artista ID3 y caché anterior | Abrir una etiqueta con varios artistas separados por NUL. Se perdía parte del crédito. El nombre compuesto debía conservar sus artistas. | Nuevo tratamiento de separadores, truncado de UTF-8 en frontera de carácter e invalidación del índice anterior. Regresión con dos artistas acentuados y 500 round trips. Corregido para los formatos soportados. |
| RM-05 | P3 · texto fijo al arrancar antes de cargar idioma | Abrir la aplicación con idioma inglés. La primera pantalla podía mostrar texto fijo en español. | Identidad neutral durante el arranque, opciones localizadas tras cargar preferencias. Corregido. |

Balance de los cinco defectos registrados: P0 0, P1 1, P2 3, P3 1. Los cinco se corrigieron. La cobertura pendiente está registrada aparte en la matriz. El primer ensayo de algunos conmutadores leyó el estado demasiado pronto. Se sustituyó por comprobaciones del valor persistido antes y después de cada toque.

## Audio, carátulas y controles

Las pruebas de host cubrieron MP3 mono/estéreo, cinco combinaciones entre 16 y 48 kHz con CBR/VBR, 32–320 kbps para los ejemplos CBR, MP3 sin ID3, archivo parcial, entradas vacías y contenido incompatible. Se comparó el tramo decodificable del MP3 parcial con FFmpeg. Se probó el manejo del inicio, fin, reapertura y búsqueda.

Se verificaron las seis copias personales comparando el archivo instalado, la huella del PCM decodificado y los campos de título, artista y álbum. Se leyó la duración con ffprobe y se validó el JPEG. Los originales y las tres listas personales se conservaron. Para altas, bajas, renombrados, reordenación, duplicados, fallo de escritura y reinicios se usaron SD temporales.

El reproductor mostró una portada JPEG local, una PNG embebida y una PNG local rectangular. Ante una entrada ilegible y una imagen de 2,049 px de ancho, mostró el estado sin carátula y se obtuvo señal digital al reproducir. Al reemplazar la imagen de prueba por un PNG válido se recuperó la portada. El vinilo cambió de fotograma al sonar y su región central permaneció idéntica en dos imágenes en pausa.

El visualizador tomó la envolvente del PCM que reproduce NDSP. Con amplitud baja, silencio y amplitud alta, la misma barra ocupó [105, 4, 195] píxeles en la captura del emulador. La altura incluye el escalado de la ventana. Los niveles RMS medianos de la salida digital fueron 0.097, 0.000 y 0.323. El pico instantáneo inicial resultó inadecuado para comparar tonos sostenidos. El ensayo de 310 Hz arrojó 312.95 Hz por cruces de cero, cero bloques silenciosos en 251 bloques y 5.02 s. El alcance digital de esta prueba es limitado.

| Estrés | Cambios confirmados | Pulsaciones enviadas | Entrada → confirmación visual, mín./med./máx. (s) |
|---|---:|---:|---|
| next | 100 | 100 | 0.459 / 0.475 / 0.733 |
| pause_resume | 200 | 200 | 0.45 / 0.476 / 0.641 |
| mode | 100 | 102 | 0.442 / 0.468 / 0.563 |
| tab | 100 | 101 | 0.466 / 0.477 / 0.54 |

Dos pulsaciones alternan pausa y reproducción. La columna de latencia incluye la inyección del evento, la captura y la clasificación por imagen. Cada acción se confirmó antes de avanzar. La secuencia de modos requirió dos reintentos y la de pestañas uno. La causa de esas tres entradas sin confirmación dentro de la ventana de observación quedó sin aislar.

## Rendimiento y memoria

El intervalo de la sesión real fue 2213.05 s. El reloj del invitado avanzó 2202.53 s entre las muestras elegidas, equivalentes al 99.52 % del tiempo de pared. La telemetría nativa aporta 221 ventanas en reproducción; el monitor del Mac tomó 221 muestras. La sincronización de los dos muestreadores tiene una resolución aproximada de diez segundos.

| Vista | Ventanas | FPS mín./med./máx. | Intervalo entre cuadros mín./med./máx. (ms) | Citro3D proceso med. (ms) | Dibujo med. (ms) |
|---|---:|---|---|---:|---:|
| Álbum | 78 | 55.93 / 58.545 / 59.73 | 16.742 / 17.081 / 17.879 | 1.363 | 0.498 |
| Vinilo | 72 | 56.33 / 58.545 / 59.73 | 16.742 / 17.081 / 17.753 | 1.485 | 0.498 |
| Visualizador | 71 | 57.54 / 58.54 / 59.73 | 16.742 / 17.082 / 17.379 | 1.448 | 0.498 |

Un cuadro contiene las dos pantallas. El intervalo es el recíproco del FPS por ventana. Los contadores Citro3D son muestras del trabajo de un cuadro.

| Indicador durante la sesión | Mínimo / mediana / máximo muestreados |
|---|---|
| Heap usado del invitado, bytes | 188640 / 189432 / 189760 |
| Memoria lineal libre del invitado, bytes | 27362304 / 27886592 / 28148736 |
| Texturas residentes, bytes | 2359296 / 2621440 / 3145728 |
| Último bloque decodificado, µs | 1.0 / 2936.0 / 13287.0 |
| RSS del proceso Azahar en macOS, KiB | 175968 / 245776 / 453216 |
| CPU de Azahar en macOS, % | 7.6 / 9.6 / 19.8 |

| Pistas | Caché | Enumeración (ms) | Índice (ms) | Arranque a índice en el Mac (s) | Heap del invitado tras arranque (bytes) |
|---:|---|---:|---:|---:|---:|
| 0 | empty | 26 | 39 | 3.74 | 116928 |
| 1 | cold | 67 | 184 | 3.12 | 117208 |
| 1 | warm | 67 | 90 | 2.83 | 117208 |
| 10 | cold | 376 | 775 | 3.74 | 118920 |
| 10 | warm | 377 | 367 | 3.43 | 118920 |
| 100 | cold | 444 | 6769 | 9.79 | 136136 |
| 100 | warm | 377 | 3411 | 6.46 | 136136 |
| 500 | cold | 629 | 33545 | 36.5 | 209304 |
| 500 | warm | 596 | 16745 | 20.11 | 209304 |
| 1000 | cold | 899 | 66993 | 70.55 | 301656 |
| 1000 | warm | 878 | 33563 | 38.01 | 301656 |

Con 1,000 pistas, el escaneo pasó de 67.822/34.416 s en la medición anterior a 67.892/34.441 s en frío/caliente. Cada cifra corresponde a una ejecución. El tiempo dominante sigue siendo el índice síncrono. Con las seis pistas personales se observaron 427 ms de enumeración y 675 ms de índice.

El ensayo de portada midió [2.469, 0.491] segundos desde el comando hasta detectar una portada distinta en pantalla. En 4 de seis solicitudes no hubo cambio distinguible en la región dentro de la ventana. Algunas pistas comparten carátula. El experimento no permite asignar un tiempo aislado al decodificador de imágenes.

## Seguridad, recuperación y distribución

ASan y UBSan se ejecutaron en los binarios de prueba compilados para macOS. Clang Static Analyzer terminó sin diagnóstico en los módulos portables evaluados. Cppcheck reportó seis advertencias de inicialización/copia en cabeceras propias y avisos de conversión en dependencias. Su preprocesador también encontró un error de sintaxis al analizar la macro de asignación de stb_image. Su cobertura de esa dependencia quedó parcial. Se analizó aparte stb_image con Clang y las mismas opciones JPEG/PNG del programa. Clang informó dos asignaciones sin lectura en el código del proveedor, en las líneas 4359 y 5269. Los 500 casos generativos ejercitan combinaciones válidas de ID3. Las pruebas funcionales de entradas ilegibles y truncadas se contabilizan por separado.

Gitleaks recorrió el historial disponible con la salida redactada. Se contrastaron los nombres de medios históricos con las fuentes documentadas: Moonrise pertenece al estudio de prueba, la demo usa material propio y las escenas históricas de QA son paisajes de prueba. El paquete usa un inventario explícito. Se comprobaron CRC del ZIP, manifiesto interno, hash externo y coincidencia de 3DSX/SMDH con una segunda compilación limpia. Se abrió el ejecutable extraído con perfiles de SD independientes. El ZIP contiene el SMDH, instrucciones, avisos, licencias y ejecutable. La biblioteca personal, claves, firmware DSP, símbolos ELF y capturas personales quedan fuera de su inventario.

| Archivo | SHA-256 |
|---|---|
| RetroMusic-1.0.0-beta.1.zip | `2bccf579ca95ee3303d76406a32b1623443983d5aed5238c5fbfb316a35fb32f` |
| RetroMusic.3dsx | `b03daa51d5fe6ca27ed983d168c82aaeb482b7a8cd7c54d589d5d6976c21d086` |
| RetroMusic.smdh | `e00bb08da05663c5221e6a9c890869d51b7b65456534b51a997a46bb44f77ed5` |

## Cobertura pendiente y decisión

La consola original, Old 3DS XL, 2DS, New 3DS, New 3DS XL y New 2DS XL son objetivos previstos del ejecutable ARMv6K. Todas siguen pendientes de ensayo físico. El protocolo cubre altavoces, auriculares, pantalla táctil, botones, suspensión, tapa, batería y estabilidad. [Lista para la prueba física](HARDWARE.md)

El control de calidad completo conserva condiciones abiertas: el tiempo de GPU desglosado por pantalla, una captura de audio íntegra de una hora y el recorrido de cada cadena ES/EN. Manrope cubre Latin-1; el parser admite más caracteres que el atlas de la interfaz. La validación en consola y un corte eléctrico real exigen hardware. Las cifras de memoria son picos muestreados. El rescan reconstruye el reproductor y el índice. La versión se distribuye como beta para pruebas en consola.

## Matriz completa

| Área | Comprobación | Estado |
|---|---|---|
| Biblioteca | Escaneo recursivo, ocultos, enlaces y apertura MP3 | Aprobada |
| Audio | Decodificación, fin, seek, cinco perfiles CBR/VBR y entradas inválidas | Aprobada |
| Herramientas | Servidor del estudio y persistencia de galería histórica | Aprobada |
| Metadatos | ID3v2.3/v2.4, UTF-8, artista múltiple, título largo y offset APIC | Aprobada |
| Metadatos | 500 etiquetas multilingües válidas generadas con semilla reproducible | Aprobada |
| Herramientas | Importación y tamaño de atlas por la herramienta histórica | Aprobada |
| Persistencia | Estado, orden, nombres iguales en rutas distintas, caché y recuperación | Aprobada |
| Controles y persistencia | English | Aprobada |
| Controles y persistencia | Default mode | Aprobada |
| Controles y persistencia | Settings volume | Aprobada |
| Controles y persistencia | Enable session | Aprobada |
| Controles y persistencia | Power saving toggle | Aprobada |
| Controles y persistencia | About credits | Aprobada |
| Controles y persistencia | Favorite | Aprobada |
| Controles y persistencia | Append to queue | Aprobada |
| Controles y persistencia | Empty playlist | Aprobada |
| Controles y persistencia | Missing playlist path | Aprobada |
| Controles y persistencia | Create playlist | Aprobada |
| Controles y persistencia | toggle adaptive 0 to 1 | Aprobada |
| Controles y persistencia | toggle adaptive 1 to 0 | Aprobada |
| Controles y persistencia | toggle resume 1 to 0 | Aprobada |
| Controles y persistencia | toggle resume 0 to 1 | Aprobada |
| Controles y persistencia | Add two members | Aprobada |
| Controles y persistencia | Reorder members | Aprobada |
| Controles y persistencia | Rename playlist | Aprobada |
| Controles y persistencia | Playlist shuffle | Aprobada |
| Controles y persistencia | Ordered playlist | Aprobada |
| Controles y persistencia | Remove member | Aprobada |
| Controles y persistencia | Cancel deletion | Aprobada |
| Controles y persistencia | Delete playing list | Aprobada |
| Controles y persistencia | Audio survives deleting list | Aprobada |
| Controles y persistencia | Increase volume | Aprobada |
| Controles y persistencia | Four sort keys | Aprobada |
| Controles y persistencia | Keyboard Alpha | Aprobada |
| Controles y persistencia | Keyboard Bravo | Aprobada |
| Controles y persistencia | Keyboard zzzz | Aprobada |
| Controles y persistencia | Favorites filter | Aprobada |
| Controles y persistencia | Artist groups | Aprobada |
| Controles y persistencia | Album groups | Aprobada |
| Controles y persistencia | Genre groups | Aprobada |
| Controles y persistencia | History filter | Aprobada |
| Controles y persistencia | Touch mode selector | Aprobada |
| Controles y persistencia | Manual scan | Aprobada |
| Controles y persistencia | Restart restore 0 | Aprobada |
| Controles y persistencia | Restart restore 1 | Aprobada |
| Controles y persistencia | Backup lists after interrupted write | Aprobada |
| Controles y persistencia | Restart restore 2 | Aprobada |
| Controles y persistencia | Long playlist with punctuation | Aprobada |
| Controles y persistencia | Duplicate playlist preserves existing lists | Aprobada |
| Controles y persistencia | Touch seek to midpoint in pause | Aprobada |
| Controles y persistencia | Relative seek backwards and forwards | Aprobada |
| Controles y persistencia | D-pad seek | Aprobada |
| Controles y persistencia | Repeated volume through all 11 values | Aprobada |
| Controles y persistencia | Previous and next return to track | Aprobada |
| Controles y persistencia | Session written on START | Aprobada |
| Controles y persistencia | Native saved session after clean restart | Aprobada |
| Controles y persistencia | Natural restart preserves lists | Aprobada |
| Controles y persistencia | Natural restart preserves library | Aprobada |
| Controles y persistencia | Natural restart preserves settings | Aprobada |
| Controles y persistencia | Interrupted playback restores latest on-disk checkpoint | Aprobada |
| Controles y persistencia | Locale es-ajustes | Aprobada |
| Controles y persistencia | Locale es-inicio | Aprobada |
| Controles y persistencia | Locale es-buscar | Aprobada |
| Controles y persistencia | Locale es-biblioteca | Aprobada |
| Controles y persistencia | Locale es-listas | Aprobada |
| Controles y persistencia | Locale es-transporte | Aprobada |
| Controles y persistencia | Locale es-modos | Aprobada |
| Controles y persistencia | Locale es-selector | Aprobada |
| Controles y persistencia | Locale es-ingles | Aprobada |
| Controles y persistencia | Locale en-settings | Aprobada |
| Controles y persistencia | Locale en-home | Aprobada |
| Controles y persistencia | Locale en-search | Aprobada |
| Controles y persistencia | Locale en-library | Aprobada |
| Controles y persistencia | Locale en-lists | Aprobada |
| Controles y persistencia | Locale en-player | Aprobada |
| Controles y persistencia | Locale en-selector | Aprobada |
| Controles y persistencia | Language switches during active playback | Aprobada |
| Controles y persistencia | Welcome after incomplete settings | Aprobada |
| Controles y persistencia | Missing saved song opens in Ready | Aprobada |
| Controles y persistencia | Welcome dismissal saved | Aprobada |
| Controles y persistencia | Migration of legacy favorites | Aprobada |
| Controles y persistencia | UI rolls back playlist on write error | Aprobada |
| Controles y persistencia | Stored playlists visible after write failure | Aprobada |
| Controles | hold_favorite | Aprobada |
| Controles | combined_favorite_restored | Aprobada |
| Controles | combined_mode_change | Aprobada |
| Controles | edge_setting | Aprobada |
| Controles | physical_stop_and_replay | Aprobada |
| Dibujo nativo | Pista personal 1 · tres modos | Aprobada |
| Dibujo nativo | Pista personal 2 · tres modos | Aprobada |
| Dibujo nativo | Pista personal 3 · tres modos | Aprobada |
| Dibujo nativo | Pista personal 4 · tres modos | Aprobada |
| Dibujo nativo | Pista personal 5 · tres modos | Aprobada |
| Dibujo nativo | Pista personal 6 · tres modos | Aprobada |
| Dibujo nativo | Color de fondo adaptativo · upper | Aprobada |
| Dibujo nativo | Color de fondo adaptativo · lower | Aprobada |
| Estrés | next | Aprobada |
| Estrés | pause_resume | Aprobada |
| Estrés | mode | Aprobada |
| Estrés | tab | Aprobada |
| Audio | Repetición de lista | Aprobada |
| Audio | Repetición individual | Aprobada |
| Audio | Fin de cola sin repetición | Aprobada |
| Audio | Empty file | Aprobada |
| Audio | Non-MP3 data with MP3 extension | Aprobada |
| Audio | Recovery from invalid input and end of partial MP3 | Aprobada |
| Audio | Wrong extension excluded | Aprobada |
| Carátulas | local JPEG | Aprobada |
| Carátulas | embedded PNG | Aprobada |
| Carátulas | unreadable image | Aprobada |
| Carátulas | oversize image | Aprobada |
| Carátulas | restored local PNG | Aprobada |
| Audio | Respuesta a tono, silencio digital y tono de mayor amplitud | Aprobada |
| Audio | Nivel digital mediano de tono y silencio | Aprobada |
| Dibujo nativo | marquee | Aprobada |
| Dibujo nativo | vinyl_playing | Aprobada |
| Dibujo nativo | vinyl_paused | Aprobada |
| Dibujo nativo | visualizer_signal_pause | Aprobada |
| Dibujo nativo | Pausa inicial, desplazamiento, pausa final y reinicio al cambiar de canción | Aprobada |
| Controles | Desplazamiento vertical de las filas | Aprobada |
| Audio | Continuidad de salida y tono de referencia de 310 Hz | Aprobada |
| Persistencia | Error de escritura en un volumen simulado con límite de archivo | Aprobada |
| Escaneo | 0 pistas · empty | Aprobada |
| Escaneo | 1 pistas · cold | Aprobada |
| Escaneo | 1 pistas · warm | Aprobada |
| Escaneo | 10 pistas · cold | Aprobada |
| Escaneo | 10 pistas · warm | Aprobada |
| Escaneo | 100 pistas · cold | Aprobada |
| Escaneo | 100 pistas · warm | Aprobada |
| Escaneo | 500 pistas · cold | Aprobada |
| Escaneo | 500 pistas · warm | Aprobada |
| Escaneo | 1000 pistas · cold | Aprobada |
| Escaneo | 1000 pistas · warm | Aprobada |
| Paquete | Compilación independiente 3DSX y SMDH idénticos | Aprobada |
| Paquete | CRC, manifiesto SHA-256 interno y suma externa | Aprobada |
| Git | Historial auditado por Gitleaks | Aprobada |
| Seguridad | Clang Static Analyzer · módulos portables | Aprobada |
| Biblioteca personal | Pista personal 1 · copia, PCM, etiquetas y JPEG | Aprobada |
| Biblioteca personal | Pista personal 2 · copia, PCM, etiquetas y JPEG | Aprobada |
| Biblioteca personal | Pista personal 3 · copia, PCM, etiquetas y JPEG | Aprobada |
| Biblioteca personal | Pista personal 4 · copia, PCM, etiquetas y JPEG | Aprobada |
| Biblioteca personal | Pista personal 5 · copia, PCM, etiquetas y JPEG | Aprobada |
| Biblioteca personal | Pista personal 6 · copia, PCM, etiquetas y JPEG | Aprobada |
| Audio | Fin natural de pista 1 y siguiente índice | Aprobada |
| Audio | Fin natural de pista 2 y siguiente índice | Aprobada |
| Audio | Fin natural de pista 3 y siguiente índice | Aprobada |
| Audio | Fin natural de pista 4 y siguiente índice | Aprobada |
| Audio | Fin natural de pista 5 y siguiente índice | Aprobada |
| Audio | Fin natural de pista 6 y siguiente índice | Aprobada |
| Estabilidad | Una hora real de música en Azahar Old 3DS | Interrumpida |
| Audio | Seis pistas por avance natural en el perfil Old | Aprobada |
| Audio | Muestreo digital independiente durante las seis pistas | Aprobada |
| Consola física | Old Nintendo 3DS | Bloqueada |
| Consola física | Old Nintendo 3DS XL | Bloqueada |
| Consola física | Nintendo 2DS | Bloqueada |
| Consola física | New Nintendo 3DS | Bloqueada |
| Consola física | New Nintendo 3DS XL | Bloqueada |
| Consola física | New Nintendo 2DS XL | Bloqueada |
| Persistencia | Corte de alimentación mientras escribe en una tarjeta SD física | Bloqueada |
| Rendimiento | Perfil de GPU independiente por pantalla y tiempo aislado de descompresión | Sin ejecutar |
| Localización | Recorrido exhaustivo de cada cadena en los dos idiomas | Sin ejecutar |
| Audio | Distorsión y continuidad muestra por muestra durante la hora completa | Sin ejecutar |

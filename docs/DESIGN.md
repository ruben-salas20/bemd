# `bemd`: diseño

`bemd` (Blood Editor Markdown) es un editor de Markdown que parece una página impresa en tinta sobre obsidiana.
Está escrito en Blood 0.0.20, con SDL3, Pango y Cairo.

**Estado:** v2 completa. A las fases 0 a 4 de la v1 se suman las tres olas de la v2 (sección 6).

| Si buscas | Ve a |
|---|---|
| Para qué sirve y qué decide las dudas | Sección 1 |
| Colores, fuentes y medidas | Sección 2 |
| Cómo se edita | Sección 3 |
| Cómo funciona por dentro y cuánto puede tardar | Sección 4 |
| Qué firmas no se tocan y quién edita cada archivo | Sección 5 |
| Qué va en cada fase | Sección 6 |
| Qué se midió en la fase 0 y qué falta | Sección 7 |

## 1. Propósito y principios

### 1.1 Para qué se usa

`bemd archivo.md` abre un archivo, se corrige y se guarda. Tres usos mandan sobre los demás:

| Uso | Lo que exige |
|---|---|
| Editar skills (`SKILL.md`) | Frontmatter (la cabecera YAML entre `---`) como bloque propio, visible y editable |
| Revisar textos que irán a Linear | Listas, casillas, código y enlaces fieles |
| Revisar textos que irán a GitHub | GFM: tablas, código, casillas y callouts `> [!NOTE]` |

No es un gestor de notas: no hay bóvedas ni enlaces `[[wiki]]`. Los enlaces son los de Markdown.

### 1.2 Principios

1. **Solo se trabaja sobre lo que cambió.** Una tecla recompone un bloque, nunca el documento.
2. **En reposo, consumo cero.** El cursor no parpadea. Los efectos de sangre duran menos de un segundo; al acabar, el bucle vuelve a dormir sin plazo.
3. **El rojo significa algo:** foco, acción o estructura. Nunca es relleno.
4. **La página no salta.** Los marcadores de bloque cuelgan en el margen.
5. **El archivo es sagrado.** `bemd` no cambia un byte que no hayas editado.

### 1.3 Decisiones aprobadas

| Tema | Decisión |
|---|---|
| Cuerpo | Noto Serif |
| Títulos | Noto Serif Display Bold |
| Interfaz | Adwaita Sans |
| Código | JetBrainsMono Nerd Font |
| Imágenes | Solo locales: PNG, JPEG, WebP y SVG |
| Compilador | Blood 0.0.20 |

**Fuera del alcance:** pestañas, fórmulas, Mermaid, exportar a PDF, corrector y complementos.

## 2. Sistema visual

### 2.1 Paleta

Hay dos paletas con los mismos nombres: `DARK` (Blood) y `LIGHT` («Pergamino y Sangre»).
Los colores viven en `bemd_render/theme.blood` y en ningún otro sitio. Todo lo que pinta los pide a la `Palette` del `View`.
El mínimo para texto normal es 4.5:1. `theme_tests.blood` lo comprueba en la clara.

**Oscura.** El contraste está medido sobre `#0a0a0a`.

| Nombre | Color | Uso | Contraste |
|---|---|---|---|
| `vacio` | `#0a0a0a` | Lienzo | – |
| `panel` | `#0e0d0c` | Índice lateral | – |
| `superficie` | `#141312` | Bloques de código, frontmatter, búsqueda | – |
| `superficie_alta` | `#1c1a18` | Fondo del código en línea | – |
| `linea` | `#24211f` | Filas de tabla | – |
| `hueso_vivo` | `#f2f2f2` | H1 | 17.7 |
| `hueso` | `#e3e1dd` | Cuerpo, H2–H5 | 15.2 |
| `hueso_medio` | `#c9c5be` | Citas, valores del frontmatter | 11.5 |
| `ceniza` | `#9a958d` | Interfaz, H6, tareas hechas | 6.7 |
| `ceniza_baja` | `#787570` | Solo adornos | 4.3 |
| `carmesi` | `#dc1f3a` | Regla del H1 y su gota, filo de la barra superior, viñetas, casillas, citas, borde de la coincidencia activa | 4.1 |
| `arterial` | `#ff4258` | Cursor, foco, gota de «sin guardar» | 5.8 |
| `enlace` | `#ff5a6c` | Enlaces, palabras clave | 6.5 |
| `marcador` | `#cf6377` | `#`, `**`, `` ` ``, `[ ]( )` | 5.4 |
| `coagulo` | `#7a1020` | Bordes, subrayados y barra de scroll; nunca texto | 1.8 |
| `seleccion` | `#3d121a` | Selección (texto encima: 12.4) | – |
| `hallazgo` | `#5c1a26` | Coincidencias de búsqueda (texto encima: 9.9). La activa añade un borde `carmesi` | – |

**Estados:** correcto `#8fb573`, aviso `#d1bc8c`, error `arterial`.
El error lleva siempre texto, para no confundirlo con el acento.

**Callouts de GitHub** (barra, icono y etiqueta; el fondo es el mismo tono, muy oscuro)

| Callout | Color |
|---|---|
| `NOTE` | `#7d98b8` |
| `TIP` | `#8fb573` |
| `IMPORTANT` | `#c46b88` |
| `WARNING` | `#d1bc8c` |
| `CAUTION` | `#ff4258` |

**Código**

`pkg/syntax` reconoce Blood, Rust, JavaScript, TypeScript, Python, shell, JSON, C, SQL y diff.
`bemd_core/highlight.blood` añade YAML, Go, HTML y XML, CSS y SCSS, y TOML. Otro lenguaje se queda sin color.

| Tono | Color |
|---|---|
| Palabra clave | `#ff5a6c` |
| Tipo, constante, clave YAML | `#d1bc8c` |
| Cadena | `#e0876c` |
| Número | `#c98aa0` |
| Función | `#f2f2f2` |
| Comentario | `#9a958d` cursiva |
| Resto | `#d8d5cf` |
| Añadido / quitado | `#8fb573` / `#ff5a6c` |

**Clara.** El contraste es el peor de los fondos en los que aparece esa letra: `vacio`, `panel`, `superficie` y `seleccion`.

| Nombre | Color | Contraste mínimo |
|---|---|---|
| `vacio` / `panel` | `#f5f2eb` / `#ede9df` | – |
| `superficie` / `superficie_alta` | `#e7e2d7` / `#ddd7ca` | – |
| `linea` | `#cfc8ba` | – |
| `hueso_vivo` / `hueso` / `hueso_medio` | `#12100f` / `#1e1b19` / `#423d38` | 13.1 / 11.8 / 7.4 |
| `ceniza`, `ceniza_baja` | `#635d56` | 4.5 |
| `carmesi`, `arterial_texto` | `#b8142c` | 4.5 |
| `arterial` | `#d41935` | Nunca es letra: cursor, foco y gota |
| `enlace`, palabra clave | `#a8132a` | 5.2 |
| `marcador` | `#9c3549` | 4.8 |
| `coagulo` / `coagulo_acento` | `#b8707d` / `#9e2235` | Bordes finos / bordes que destacan |
| `seleccion` / `hallazgo` | `#f0cfd4` / `#e8b8c0` | – |
| Código en línea | `#7d1627` sobre `superficie_alta` | 7.2 |
| Correcto | `#2d6a32` | 4.5 |
| Aviso, tipo y clave YAML | `#775817` | 4.5 |
| Cadena / número | `#9c3d1e` / `#7d2f5e` | 4.7 / 5.9 |
| Función / resto del código / comentario | `#12100f` / `#2b2724` / `#635d56` | 13.1 / 10.2 / 4.5 |
| Añadido / quitado en la revisión | `#225926` sobre `#dfede0` / `#a8132a` sobre `#f4dde1` | 6.8 / 5.8 |
| Sangre: brillo / fresca / vena | `#d41935` / `#c41630` / `#8f0f24` | – |

| Callout claro | Barra y etiqueta | Fondo | Contraste |
|---|---|---|---|
| `NOTE` | `#2b5580` | `#e6ecf2` | 6.5 |
| `TIP` | `#2b6633` | `#e5efe6` | 5.8 |
| `IMPORTANT` | `#7a2e4f` | `#f1e6ec` | 7.4 |
| `WARNING` | `#775817` | `#f2ecdf` | 5.5 |
| `CAUTION` | `#b8142c` | `#f4e4e7` | 5.3 |

- **Dos nombres para un tono:** `arterial_texto` y `coagulo_acento` valen en la oscura lo mismo que `arterial` y `coagulo`. Solo se separan en la clara.
- **Sin color por defecto:** `Para` obliga a decir el suyo. Así, un tono olvidado no compila.

#### Qué tema se usa

`theme` en `config.toml` vale `auto`, `dark` o `light`. Con `auto`, decide `bp_system_theme`, en este orden:

1. **Omarchy.** Lee el tema en uso de `~/.local/state/omarchy/current/theme`, o de `~/.config/omarchy/current/theme` en versiones antiguas. Sigue el orden de `omarchy-theme-color`:
   - `mode` o `theme_type` en `colors.toml`;
   - el archivo `light.mode`;
   - el `background` de `colors.toml`: es claro si `0.299 R + 0.587 G + 0.114 B` pasa de 128.
2. **SDL3,** si no hay Omarchy: `SDL_GetSystemTheme`, que pregunta al escritorio.

- **En vivo:** el mismo hilo de inotify que vigila el archivo mira también la carpeta `current`. Avisa con `EV_THEME_CHANGED` solo si pasa de claro a oscuro o al revés. En reposo no gasta nada.
- **Durante el cambio:** Omarchy borra el tema antes de poner el nuevo. Ese hueco no cuenta: vale el tema de antes.
- **Al cambiar:** `View.set_light` cambia la paleta, vacía el atlas de la GPU y recompone lo visible sin mover el texto.
- **Los comandos de `Ctrl+T`** (`Tema: Automático`, `Tema: Oscuro (Blood)` y `Tema: Claro (Pergamino)`) valen hasta cerrar `bemd`.

### 2.2 Tipografía

Las medidas son píxeles lógicos: se multiplican por la escala de la pantalla (1.25 en el portátil).
La columna mide 720 px con cualquier tamaño de letra: al cambiarlo, el texto se reparte otra vez dentro de ella.
Tampoco cambian los márgenes de la página.

| Elemento | Fuente | Tamaño / línea | Antes / después | Detalle |
|---|---|---|---|---|
| H1 | Noto Serif Display Bold | 46 / 54 | 0 / 30 | Regla carmesí de 56×3, con una gota al final |
| H2 | Noto Serif Display Bold | 30 / 40 | 34 / 12 | |
| H3 | Noto Serif Display Bold | 24 / 34 | 28 / 10 | |
| H4 | Noto Serif Bold | 20 / 30 | 24 / 8 | |
| H5 | Noto Serif Bold Italic | 18 / 30 | 20 / 6 | |
| H6 | Adwaita Sans Bold | 13 / 20 | 20 / 6 | `ceniza`, espaciado 0.9 px |
| Cuerpo | Noto Serif | 18 / 30 | 0 / 18 | |
| Cita | Noto Serif Italic | 18 / 30 | 4 / 22 | Línea carmesí de 2 px, sangría de 26 |
| Callout | Noto Serif | 18 / 30 | 4 / 22 | Tarjeta con fondo, barra de 3 px y 14 px de aire arriba y abajo. Icono y etiqueta en Adwaita Sans Bold |
| Código en línea | JetBrainsMono | 15.3 | – | `#f0b8b0` sobre `superficie_alta` |
| Bloque de código | JetBrainsMono | 14.5 / 22 | 18 / 26 | Relleno 16/20, borde izquierdo `coagulo_acento` |
| Frontmatter | JetBrainsMono | 14.5 / 22 | 0 / 36 | Como el código, con las claves en `#d1bc8c` |
| Tabla, cabecera | Adwaita Sans Bold | 12.5 / 26 | 8 / 8 | Línea inferior `coagulo_acento` |
| Tabla, celdas | Noto Serif | 16 / 26 | 4 / 4 | Sin líneas verticales |
| Lista | Noto Serif | 18 / 30 | 0 / 4 | Viñeta: cuadrado carmesí de 5 px, sangría de 32 |
| Casilla | dibujada | 14×14 | – | Hecha: carmesí llena, texto en `ceniza` |
| Regla `---` | dibujada | 1 px | 32 / 32 | `coagulo`, 120 px, centrada |
| Enlace | la del texto | – | – | `enlace`, subrayado `coagulo` |
| Nota al pie | Noto Serif | 14 / 22 | 4 / 4 | Llamada en superíndice, color `enlace` |

- **Pesos:** solo se usan los instalados. No hay SemiBold ni ExtraBold de Noto Serif, y el sistema los sustituye sin avisar.
- **Esquinas:** rectas. Radio 0, o 2 px en casillas y botones.
- **Nitidez:** el alto de línea y las posiciones se redondean a píxeles físicos enteros. Las texturas se copian sin suavizar.
- **En el código:** algunos «después» de `block_style` son mayores que los de la tabla. Incluyen el adorno, como la regla del H1 o el relleno del código.

### 2.3 Ventana

| Zona | Medida | Comportamiento |
|---|---|---|
| Barra superior | 36 px | Botones `☰`, `Abrir`, `Carpeta` y `Guardar` (con gota si hay cambios sin guardar), ruta, y botones del modo, `Buscar` y `?`. En un borrador, `Copiar` ocupa el sitio de `Abrir` y `Carpeta`, y el título, el de la ruta |
| Lienzo | 720 px, centrado | Margen de 64 px a la izquierda para marcadores |
| Barra inferior | 28 px | Línea y columna, tamaño de letra (`−  18 px  +`), palabras, minutos de lectura y la pista `F1 atajos`. El tamaño y la pista se pueden pulsar, y se esconden si no caben |
| Panel lateral | 300 px, oculto al abrir | Pestañas «Títulos», «Archivos» y «Buscar», de 40 px de alto. En «Archivos»: el nombre de la carpeta con «Cambiar», y el árbol. Las subcarpetas empiezan plegadas |
| Filas del panel lateral | 32 px, sangría de 16 | La activa es una tarjeta `seleccion` con barra `arterial` de 2 px, a 6 px de los bordes. En «Buscar», 30 px la cabecera de cada archivo y 28 px sus líneas |
| Menú de clic derecho | 228 px, en el puntero | Solo en «Archivos»: `Nuevo archivo`, `Nueva carpeta`, `Renombrar` y, aparte, `Enviar a la papelera`. En el espacio vacío, solo los dos primeros |
| Menú `/` | 268 px, a 4 px del cursor | Filas de 30 px con el nombre del bloque y su sintaxis. Se abre hacia arriba si debajo no cabe |
| Botón de copiar código | 24×24 px, a 6 px de la esquina | Un icono de dos hojas, arriba a la derecha de la caja. A 6 px, el lenguaje, sin marco y en `ceniza` a 11 px. Si falta ancho, se va primero el lenguaje. No crece con la letra grande |
| Paleta (`Ctrl+T`) | Centrada | Archivos de la carpeta y recientes; con `>`, comandos; con `#`, títulos |
| Revisión de cambios (`Alt+V`) | El ancho de la columna | Cada bloque distinto, con «Aceptar» y «Rechazar» |
| Botones de tabla | 22 px, 4 px por encima de la tabla | `+ Fila`, `− Fila`, `+ Col`, `− Col`. Solo en la tabla del cursor, en la vista viva |
| Ayuda (`F1`) | 720 px, centrada | Todos los atajos, sobre un velo que oscurece la ventana |
| Filo de sangre | 1 px, 3 de resplandor e hilos cortos en los extremos | Fijo, bajo la barra superior. En zen no se ve |
| Barra de scroll | 3 px | Visible solo al desplazarse |
| Cursor | 2 px, `arterial` | Fijo, sin parpadeo |

- **Modo zen (`F11`):** quita barras y panel lateral, y mantiene la línea activa a media altura.
- **Ventana estrecha:** por debajo de 900 px se oculta el panel lateral; después se reduce la columna.
  - `☰` avisa si el panel no cabe.
  - Si falta sitio para la ruta, los botones se esconden en este orden: `Carpeta`, `Buscar`, `?`, `Abrir`, `☰`, modo y `Guardar`. En un borrador, `Copiar` es el último.
- **Botones de tabla:** el que no cambiaría nada va en `ceniza`. El margen de 20 px sobre la tabla, sumado al del bloque anterior, les deja sitio sin tapar nada. Dentro de una lista hay 26 px entre el texto y la tabla, y 18 px después de ella.

### 2.4 Efectos de sangre

| Cuándo | Qué se ve |
|---|---|
| Al teclear | Una o dos gotas caen desde el cursor |
| Al saltar de línea, borrar una selección, marcar una casilla o copiar un bloque de código | Una salpicadura de seis gotas |
| Al guardar, también con el autoguardado | Un pulso recorre el borde de la barra superior |

- **Coste:** mientras hay algo en marcha se dibuja un fotograma cada 16 ms. Las gotas no piden memoria al moverse.
- **Al acabar:** un último fotograma los borra y el bucle duerme sin plazo.
- **Apagarlos:** `blood_fx = false` en `config.toml`. Quita las gotas y el pulso; el filo de la barra y la gota del H1 son adornos fijos y se quedan.

## 3. Edición

### 3.1 Modos

| Modo | Atajo | Qué muestra |
|---|---|---|
| **Viva** | por defecto | Documento compuesto, con sintaxis solo donde está el cursor |
| **Lectura** | `Ctrl+E` alterna | Sin cursor ni marcadores |
| **Doble** | `Ctrl+Shift+E` alterna | Markdown crudo a la izquierda, resultado a la derecha |

En Lectura no hay cursor, así que el teclado desplaza la página desde la primera pulsación:

- `↓` y `↑` mueven 60 píxeles lógicos. `Espacio`, `Shift+Espacio`, `AvPág` y `RePág`, el 85 % del alto de la ventana.
- `Inicio` y `Fin` van al principio y al final del documento.
- Con `Shift`, `Ctrl` o `Alt`, salvo `Shift+Espacio`, las teclas siguen moviendo el cursor y seleccionando.
- Con la búsqueda, una paleta, la ayuda, la revisión o un menú abiertos, las teclas son suyas.

En Doble, la izquierda enseña todos los bytes del archivo en letra monoespaciada y los resalta con los colores del tema. No dibuja cajas ni tarjetas, y no pliega nada.

### 3.2 Qué se revela en la vista viva

- **Marcadores de bloque** (`#`, `>`, `-`): aparecen en el margen y el texto no se mueve.
- **Marcadores en línea** (`**`, `*`, `` ` ``, `~~`): aparecen solo en el fragmento que toca el cursor.
- **Enlaces:** al entrar se ve `[texto](url)`. `Ctrl+clic` los abre; al leer basta un clic.
  - Al navegador solo van `https`, `http` y `mailto`.
  - `#título` salta a ese título, con los nombres que genera GitHub.
  - Una ruta relativa parte de la carpeta del documento y se abre en `bemd`, con la pregunta por los cambios sin guardar. Nunca se ejecuta ni se pasa al sistema.
- **Bloques de código:** las vallas ```` ``` ```` ocupan su línea siempre, invisibles hasta entrar.
- **Botón de copiar:** un icono que sale en cada bloque de código, también dentro de una lista, en Viva, en Lectura y a la derecha en Doble. En el Markdown crudo, no.
  - Copia el código sin las vallas, sin la sangría de su elemento y con saltos `\n`.
  - Al copiar, el icono pasa a ser una marca verde, con el marco del mismo color, durante 1200 ms. Después hay un fotograma que la quita, y el bucle duerme.
  - El icono se dibuja con rectángulos: el botón no pide ningún texto. El único texto es el lenguaje, si lo hay.
  - El código con sangría y sin vallas no tiene una línea libre arriba. Si su texto llega hasta el botón, va sin él.
- **Código dentro de una lista:** se ve igual, en una caja que empieza donde el texto de su elemento y acaba con la columna. Hay 12 px entre la caja y el texto del elemento.
  - Lo que hay entre las vallas es literal: una tabla o una lista escritas ahí no se dibujan.
  - Con el cursor en el código no cuelga la marca del elemento (`1.`, `-`) en el margen, salvo si la valla va en su misma línea.
- **Frontmatter:** siempre visible y completo, porque en un `SKILL.md` es contenido.
- **Tablas:** se ven siempre dibujadas, también con el cursor dentro. La celda del cursor lleva fondo y borde, y solo ella enseña los marcadores que toca.
- **Tablas dentro de una lista:** se ven y se editan igual, a la altura del texto de su elemento y con el ancho que deja la sangría.
  - Una fila nueva repite la sangría de la fila de al lado, para no salirse del elemento.
  - Con el cursor en la tabla no cuelga la marca del elemento (`1.`, `-`) en el margen.
- **Editar una celda:** nada de lo que se teclea en ella mueve las columnas.
  - `|` se guarda como `\|`, y un salto de línea pegado, como un espacio.
  - `Retroceso` y `Supr` se detienen en los bordes de la celda. `\|` se borra entero.
  - Borrar una selección que cruza celdas las vacía. Si abarca la tabla entera, la borra.
- **Filas y columnas:** los cuatro botones de la tabla, `Ctrl+Enter` y `Ctrl+Shift+→` cambian la tabla como una edición que se deshace de una vez.
  - Las celdas que no cambian conservan sus bytes, con sus espacios y su alineación.
  - La cabecera, la única fila de datos y la única columna no se quitan.
- **Tablas enormes:** con más de 4000 celdas, o una fila de más de 1024 píxeles físicos de alto, se ven siempre en Markdown.
- **Notas al pie:** la llamada y su definición enseñan `[^1]` solo si el cursor lo toca.
- **Imágenes:** solo locales, en PNG, JPEG, WebP o SVG, con la ruta contada desde la carpeta del documento. Se ven con el cursor fuera; dentro se ve el Markdown. Si falta el archivo, se ve el texto alternativo.
- **Casillas:** un clic alterna `[ ]` y `[x]` como una edición normal que se puede deshacer.
- **Tareas:** `- [ ] ` no se ve nunca en la vista viva, tampoco con el cursor en su línea. `Retroceso` al principio del texto borra la marca entera.
- **Callouts:** la línea `[!NOTE]` se ve como icono y etiqueta. Con el cursor en ella se ve el Markdown y se puede editar. Al copiar en Lectura, la etiqueta no se incluye.
  - Puede llevar un título propio, como en Obsidian: `> [!TIP] Título` o `> [!NOTE]- Título`. Sustituye al nombre del tipo y se ve tal como está escrito, sin sus marcas de Markdown. Al copiar en Lectura, sí se incluye.
- **Plegar:** un clic en la cabecera de un callout o de un `<details>` lo pliega o lo despliega. No toca el archivo ni mueve el cursor.
  - Empiezan plegados `> [!NOTE]-` y `<details>` sin `open`. Los demás, desplegados. Un callout sin texto debajo no se pliega.
  - Lo que se elige se recuerda hasta abrir otro archivo.
  - Llevar el cursor a algo plegado lo enseña, y sacarlo lo vuelve a plegar. En la vista viva cuenta también la cabecera; en Lectura, solo el cuerpo.
  - Las etiquetas `<details>`, `<summary>` y `</details>` solo se ven con el cursor en ellas. En Doble, la izquierda enseña siempre el Markdown entero.
  - Copiar en Lectura incluye lo plegado.
  - Un `<details>` sin cerrar se ve como texto, para no esconder el resto del documento a medio escribir.

Revelar un marcador en línea puede cambiar el salto de línea del párrafo.
En ese caso se mantiene fija en pantalla la línea del cursor.

### 3.3 Entrada

- **Texto:** solo entra por `SDL_EVENT_TEXT_INPUT`.
- **Teclas muertas:** el acento pendiente llega por `SDL_EVENT_TEXT_EDITING` y se dibuja subrayado. No está en el archivo hasta que se completa la letra. Ver el límite de la sección 7.3.
- **Movimiento:** por letra visible completa, así una letra con su acento nunca se parte. `\r\n` cuenta como un carácter.
- **Rueda:** desplaza lo que hay debajo del puntero, la página o la lista del panel lateral.
  - La página se queda donde la deja la rueda, en todos los modos. Vuelve al cursor solo al teclear o al moverlo.
  - En Wayland, SDL manda un `SDL_EVENT_TEXT_EDITING` vacío cada vez que cambia la posición del cursor en pantalla. Una composición igual a la anterior no cuenta como teclear.
- **Menú de clic derecho:** el C descarta los movimientos del ratón sin botón, que despertarían a la app sin motivo. Solo los deja pasar con el menú abierto (`bp_follow_pointer`), para marcar la fila bajo el puntero.
- **Selección:** arrastre, doble clic (palabra), triple clic (bloque), `Shift` + movimiento.
- **Deshacer:** agrupa lo tecleado hasta una pausa de 600 ms, un salto de línea o un movimiento del cursor.
- **Portapapeles:** copia Markdown. En modo Lectura copia el texto sin marcas.
- **Listas:** `Enter` continúa la lista, y en un elemento vacío la cierra. `Tab` y `Shift+Tab` cambian el nivel.
- **Código:** `Enter` repite la sangría de la línea, también dentro de una lista.
- **Menú `/`:** se abre al teclear `/` en una línea vacía, solo en la vista viva y fuera de código, frontmatter, tablas y HTML.
  - Lo que se teclea detrás filtra. `↑` y `↓` eligen, `Enter` o un clic insertan y `Esc` cierra. Tras `Esc` no se reabre para esa misma `/`.
  - Sin resultados, `Enter` cierra el menú y hace su salto normal.
  - El bloque sustituye a `/filtro` en una sola edición, que se deshace de una vez.
  - Si la línea de arriba tiene texto, añade antes una línea vacía para que el bloque no se una al párrafo. La lista de tareas no la necesita.
  - En un elemento de lista, todas las líneas del bloque repiten su sangría.
  - `Frontmatter` solo se ofrece al principio del archivo, el único sitio donde vale.
- **Tablas:** `Tab` y `Shift+Tab` van a la celda siguiente y a la anterior; `Enter`, a la de debajo. En la última celda, `Tab` añade una fila; en la última fila, también `Enter`. `←` y `→` saltan de celda en los bordes, y `↑` y `↓` conservan la columna. Las flechas salen de la tabla por sus cuatro lados.

| Atajo | Acción |
|---|---|
| `Ctrl+S` / `Ctrl+Shift+S` | Guardar / guardar como |
| `Ctrl+Q` | Cerrar |
| `Ctrl+N` / `Ctrl+P` | Nuevo / abrir |
| `Ctrl+Shift+P` | Abrir una carpeta en el panel lateral |
| `Ctrl+O` | Ir a un título, con búsqueda aproximada |
| `Ctrl+T` | Ir a un archivo, a un comando (`>`) o a un título (`#`) |
| `Ctrl+Shift+O` | Mostrar u ocultar el panel lateral |
| `Ctrl+F`, `Enter`, `Shift+Enter` | Buscar, siguiente, anterior |
| `Ctrl+H` | Buscar y reemplazar. `Tab` cambia de campo; en el de reemplazo, `Enter` cambia una y `Ctrl+Enter`, todas |
| `Ctrl+Shift+F` | Buscar en la carpeta |
| `F2` | Renombrar el archivo abierto o la carpeta elegida |
| Clic derecho en «Archivos» | Menú para crear, renombrar o tirar |
| `Ctrl+B` / `Ctrl+I` / `Ctrl+K` | Negrita / cursiva / enlace |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Deshacer / rehacer |
| `Ctrl+Enter` / `Ctrl+Shift+→` | En una tabla, añadir una fila debajo / una columna a la derecha |
| `Ctrl++`, `Ctrl+-`, `Ctrl` + rueda, `Ctrl+0` | Tamaño del texto, de píxel en píxel |
| `/` en una línea vacía | Insertar un bloque |
| `F1` o `Ctrl+/` | Ver todos los atajos |

En los teclados español y latinoamericano `/` es `Shift+7`, así que `Ctrl+/` se pulsa como `Ctrl+Shift+7`.
Con la ayuda abierta, ni el teclado ni el ratón llegan al documento; solo `Ctrl+Q` sigue activo.

### 3.4 Archivos

- **Byte a byte:** abrir y guardar sin editar deja el archivo idéntico. Se conservan `\r\n`, espacios finales y la falta de salto de línea al final.
- **Guardar:** escribe un temporal, lo asegura en disco y lo renombra. Conserva los permisos y, si la ruta es un enlace simbólico, escribe en su destino.
- **Cambios sin guardar:** los hay si el texto difiere del último guardado o leído, o del disco tras conservar lo tuyo. Escribir algo y borrarlo no cuenta. Se comparan la longitud y una huella de 64 bits (FNV-1a).
- **Archivo que no es UTF-8:** muestra un error y no lo abre, para no dañarlo.
- **Archivo de solo lectura:** se abre, pero guardar avisa y no lo sustituye. `Ctrl+Shift+S` lo guarda en otro sitio.
- **Autoguardado:** desactivado. Al activarlo, guarda tras 800 ms sin teclear, o lo que diga `autosave_ms`.
- **Cambio externo:** nunca se carga solo, tengas ediciones o no. La barra ofrece `Alt+V` (revisar), `Alt+M` (conservar lo mío) y `Alt+D` (cargar lo del disco).
  - Hasta que decidas, `Ctrl+S` y el autoguardado no escriben.
  - Si el disco dice byte a byte lo mismo que el texto, como tras un `touch`, no avisa.
  - `Alt+D` carga el disco en una edición que se deshace, conserva la posición y deja el documento guardado.
  - `Alt+M` conserva el texto. Como difiere del disco, queda sin guardar: `Ctrl+S` lo sobrescribe, y cerrar avisa.
  - Con un cambio pendiente y sin ediciones tuyas, cerrar o abrir otro no pregunta: en el disco queda la versión nueva.
- **Revisar cambios externos:** `Alt+V`, un clic en el aviso o «Revisar cambios externos» en `Ctrl+T` compara el texto con el del disco y enseña cada diferencia.
  - Aceptar una la aplica como una edición que se deshace. Rechazarla la quita de la lista.
  - «Aceptar todo» deja el texto del disco en una sola edición, incluido lo que se rechazó antes. «Rechazar todo» equivale a `Alt+M`.
  - Si el resultado es igual que el disco, el archivo queda como guardado.
  - Con la revisión abierta no hay autoguardado. Otro cambio en el disco la empieza de nuevo.
- **Arrastrar un `.md`:** lo abre. Si hay cambios sin guardar, pregunta antes.
- **Carpeta:** al abrir un archivo se leen los `.md` de su carpeta, y se ven en la pestaña «Archivos». Pulsar uno lo abre con la misma pregunta. Abrir un archivo de fuera cambia a su carpeta.
- **Carpetas plegadas:** una carpeta nueva empieza con sus subcarpetas plegadas, salvo las que llevan al archivo abierto. Abrir otro archivo de la misma carpeta no cambia lo que hayas desplegado.
- **Retomar la sesión:** `bemd` sin argumentos abre el último archivo y la última carpeta.
  - Las rutas están en `$XDG_STATE_HOME/bemd/state.toml`, o en `~/.local/state/bemd/state.toml`, con las claves `last_file`, `last_folder` y `recent_files`.
  - Se guardan completas y sin enlaces, al abrir un archivo o una carpeta por cualquier vía.
  - Si el archivo ya no está o no es UTF-8, se abre la muestra. Si falta la carpeta, se usa la del archivo.
- **Borradores (`bemd show` y `bemd -`):** un texto sin archivo, que llega por la entrada estándar o como argumento.
  - Primero se lee y se comprueba todo, y después `bp_detach` pasa a segundo plano. Quien llama sabe así si el texto valía.
  - `bp_detach` va antes de `bp_open`: la conexión con la pantalla y los hilos no sobreviven a `fork` (la llamada que duplica un proceso). El proceso que llama espera a que la ventana esté abierta: el nuevo le avisa por una tubería (`bp_detach_ready`). Si muere antes, quien llamó termina con `1` y ya ha visto el motivo en `stderr`.
  - Al avisar, suelta la salida y los errores, para que nadie espere a que se cierren. La entrada la suelta nada más empezar.
  - De `state.toml` solo se usa `font_size`, y no se escribe nada mientras siga siendo un borrador. Al guardarlo como archivo, pasa a contar como los demás.
  - `Copiar` copia el Markdown entero, y lo copiado cuenta como a salvo: cerrar no pregunta.
  - Con `--stdout`, cerrar nunca pregunta: el texto vuelve a quien llamó. Por eso tampoco deja abrir otro documento en esa ventana.
  - Un archivo que se llame `show` se abre con `bemd -- show`.
- **Límites de la carpeta:** cuatro niveles, 500 filas y 1000 carpetas leídas.
  - Lo que está dentro de carpetas ocultas tiene su propio cupo: otras 500 filas y 3000 carpetas leídas. Así no le quita sitio al resto, y desde la carpeta personal se llega a las skills.
- **Carpetas ocultas:** salen las que tienen `.md`, como `.claude`, `.agents` o `.github`. Los archivos ocultos no salen.
  - Nunca salen `.git`, `.blood`, `node_modules`, `target`, `.cache`, `.venv`, `__pycache__`, `.Trash`, `.npm`, `.cargo`, `.rustup`, `.mozilla`, `.steam`, `.wine` ni `.var`.
  - La lista está dos veces: `NOISE_DIRS` en `folder.blood` e `is_noise` en `bemd_platform.c`.
- **Carpeta vigilada:** la lista se vuelve a leer sola si algo se crea, se borra o cambia de nombre. Lo plegado y lo desplegado siguen igual, y una carpeta nueva sale plegada.
  - Se vigilan la raíz y, como mucho, 64 subcarpetas visibles y 64 ocultas, empezando por las menos hondas. Más allá, hay que volver a abrir la carpeta.
- **Crear, renombrar y tirar:** el menú de clic derecho actúa sobre la fila que hay bajo el puntero, que queda con un borde. Sobre una carpeta, crea dentro de ella; en el espacio vacío, en la raíz.
  - `F2` sin menú renombra la última carpeta pulsada, que lleva un borde, o el archivo abierto.
  - Si la lista cambia con el menú abierto, el menú se cierra: su fila podría ser ya otro archivo.
  - Nada sustituye un archivo que ya existe. Lo que se tira va a la papelera del escritorio.
  - Una carpeta sin `.md` no sale en la lista, salvo la recién creada mientras siga elegida.
  - Tirar el archivo abierto deja un documento en blanco. Con cambios sin guardar, se queda el texto, sin archivo.
- **Buscar en la carpeta:** lee los archivos del disco, así que no ve los cambios sin guardar. Como mucho, 20 líneas por archivo y 300 en total.

## 4. Arquitectura

### 4.1 Paquetes

```text
bemd_core/     Blood puro. Texto, historial, bloques, enlaces, búsqueda, diferencias y colores de código
bemd_render/   Blood puro. Paleta, estilos, hojas, paneles, plegado y lista de dibujo
bemd_app/      Ventana, teclado, archivos, configuración y medidor
  c/           El único C del proyecto: ventana, texto, imágenes y vigilancia del disco
bench/         Percentiles e informe de latencias (paquete `bemd_bench`)
```

Las dependencias van en un solo sentido: `bemd_app` → `bemd_render` → `bemd_core` → `md` y `syntax`.

Las piezas de la v2 se reparten así:

| Función | Lógica (`bemd_core`) | Dibujo (`bemd_render`) | Sistema (`bemd_app`) |
|---|---|---|---|
| Revisar cambios externos | `diff.blood` | `diff_panel.blood` | – |
| Plegar `<details>` y callouts | `fold.blood` | `folds.blood`, `fold_ui.blood` | – |
| Buscar en la carpeta | `folder_search.blood` | `sidebar_search.blood` | `folder_search_io.blood` |
| Gestionar archivos | – | `sidebar_files.blood` | `file_ops.blood`, `folder.blood` |
| Paleta `Ctrl+T` | `outline.blood` | `unified_palette.blood` | `state.blood` (recientes) |
| Enlaces y reemplazar | `links.blood`, `search.blood` | `overlay.blood` | `editor.blood`, `main.blood` |
| Menú `/` | – | `slash_menu.blood`, `panels.blood` | `editor.blood` |
| Botón de copiar código | – | `code_badge.blood` | `editor.blood` |
| Tema claro y oscuro | – | `theme.blood`, `View.set_light` en `scene.blood` | `main.blood`, `config.blood`, `c/bemd_platform.c` |

- **Imágenes:** Cairo lee PNG; libjpeg, JPEG; libwebp, WebP; y librsvg, SVG.
- **Vigilancia:** un hilo en C usa inotify (el aviso de Linux cuando cambian archivos) para el archivo, la carpeta y el tema de Omarchy.

- **`bemd_core` y `bemd_render` no tocan el sistema** (`caps: []`). Se prueban sin ventana.
- **`bemd_render` no llama a C.** Pide medir y pintar a dos servicios, `Shaper` y `Painter`. La app los cumple con Pango y Cairo; los tests, con versiones falsas.
- **El C traduce y nada más.** Ninguna decisión de edición vive ahí.
- **SDL3 usa el driver `opengles2`.**

### 4.2 Datos

| Pieza | Estructura | Motivo |
|---|---|---|
| Texto | Búfer con hueco: espacio libre junto al cursor | Insertar no mueve el resto del archivo |
| Historial | Registro propio de cambios, límite de 64 MB | Agrupa lo tecleado |
| Bloques | Lista de bloques con su **longitud**, no su posición | Una edición no obliga a corregir los siguientes |
| Hojas | Texto que se compone de una vez | Una lista enorme no es una sola pieza |
| Franjas | Trozos ya pintados de una hoja, en la GPU | Desplazarse no repinta texto |
| `TextMap` | Correspondencia «archivo ↔ texto visible» de una hoja | Lo oculto no está en el texto de Pango |

### 4.3 Análisis por ventana

Tras una edición no se analiza el archivo entero:

1. Se toma del bloque anterior al posterior, ambos incluidos.
2. Se analizan con `md.EventStream(.Gfm)`.
3. Si el bloque posterior reaparece intacto en su sitio, se sustituye solo esa ventana.
4. Si no, se analiza el archivo entero.

La fase 0 encontró dos casos en los que tres bloques no bastan. Ambos están resueltos en `blocks.blood`:

- **Bloque pegado a un párrafo, sin línea vacía.** Su lectura depende de lo que tenga delante, así que la ventana retrocede.
- **Frontmatter sin cerrar o editado.** El `---` de cierre puede estar en cualquier línea, así que se analiza todo.

`md` omite las definiciones `[nombre]: url` y algunas citas vacías.
`Blocks` las recupera: todo byte del archivo pertenece a algún bloque.

### 4.4 De la tecla al fotograma

| Paso | Presupuesto | Medido en fase 0 (mediana) |
|---|---|---|
| Evento y edición del búfer | 0.005 ms | 0.002 ms |
| Analizar la ventana | 0.015 ms | 0.001 ms |
| Marcadores y estilos | 0.010 ms | 0.001 ms |
| Componer con Pango | 0.080 ms | 0.100 ms |
| Pintar con Cairo | 0.045 ms | 0.039 ms |
| Subir a la GPU | 0.060 ms | 0.023 ms |
| Emitir el dibujo | 0.030 ms | 0.012 ms |
| **Total** | **0.245 ms** | **0.184 ms** |

**Límites:** mediana < 0.25 ms y percentil 99 < 0.60 ms.
**Puerta de la fase 0:** mediana < 0.40 ms.

- Pango supera su parte en 0.020 ms. El total cumple porque los demás pasos gastan menos.
- Dentro del párrafo activo solo se repintan las líneas cambiadas. Sin ese recorte, la mediana era 0.331 ms.
- El bucle duerme en `SDL_WaitEvent`, procesa los eventos pendientes y presenta una sola vez.
- El total no incluye la espera a la pantalla. A 60 Hz, un cambio puede tardar hasta 16.7 ms en verse.

### 4.5 Scroll

- Cada hoja se pinta en franjas de hasta 160 px de alto (una línea más alta ocupa una entera), dentro de cuatro texturas de 2048 px de alto (el atlas).
- Desplazarse solo cambia la posición de las franjas.
- Las franjas son transparentes. Selección, búsqueda y cursor son rectángulos aparte.
- Cuando el atlas se llena, se descarta primero lo que lleva más tiempo sin verse (fase 1).
- En los ratos libres se prepara una pantalla por encima y otra por debajo (fase 2).

**Límite:** percentil 99 < 1 ms de CPU por fotograma.

### 4.6 Archivos grandes

- **Al abrir:** se analiza todo y se compone solo lo visible. El resto usa alturas estimadas.
- **Posición:** se guarda como «hoja + desplazamiento». Corregir una altura no mueve lo que lees.
- **Más de 10 MB:** se abre igual que los demás, con un aviso de que editar puede ir lento.
- **Párrafos de más de 4096 bytes:** se parten en trozos de unos 3 KB, que se componen por separado. Un énfasis que cruce un corte pierde su estilo en pantalla; el archivo no cambia.

### 4.7 Pruebas

| Prueba | Qué garantiza | Estado |
|---|---|---|
| Análisis por ventana = análisis completo, con ediciones aleatorias | La pantalla no contradice al archivo | Hecha |
| Repintar las líneas cambiadas = repintar todo, píxel a píxel | El recorte de pintado no deja restos | Hecha |
| Abrir y guardar sin editar deja bytes idénticos | No se altera el archivo | Hecha |
| Teclear en el búfer no pide memoria | Sin pausas en caliente | Hecha en el búfer |
| Marcadores propios frente a `md` | El analizador propio interpreta igual | Hecha |
| Búfer propio frente a `ui.doc` | Editar y deshacer son correctos | Hecha |
| Imágenes de referencia por elemento | El aspecto no cambia sin querer | Hecha, en oscuro |
| `scripts/test_show.sh`, con el programa compilado | `bemd show` lee tuberías, vuelve enseguida y devuelve los mismos bytes | Hecha |
| Cambiar de tema en vivo = abrir ya con ese tema, píxel a píxel | No queda ningún color del tema de antes | Hecha |

## 5. Contrato entre paquetes

**Durante la fase 1 no se cambia ninguna firma de esta sección.**
Si un agente necesita cambiar una, para y se lo pide al orquestador.
Añadir funciones nuevas en archivos propios sí está permitido.

### 5.1 Unidades

- **Offsets:** bytes UTF-8 del archivo, siempre en frontera de carácter.
- **Estilos:** píxeles lógicos.
- **`Shaper`, `Painter` y `Draw`:** píxeles físicos.
- **Colores:** `0xRRGGBBAA`.

### 5.2 `bemd_core`

```blood
pub struct Document { pub buffer: Buffer, pub blocks: Blocks, pub cost: EditCost }
Document.from_bytes(bytes: [u8]) -> Document
Document.splice(mut d, at: u64, removed: u64, text: [u8]) -> Change   // única forma de editar

Buffer.new() / from_bytes([u8]) / len() / byte(u64)
Buffer.before() / after() -> [u8]                   // juntos son el archivo exacto
Buffer.copy_into(from, to, mut out: std.bytes.Bytes)
Buffer.splice(at, removed, text)                    // solo lo llama Document

pub struct Selection { pub anchor: u64, pub head: u64 }
Selection.at(u64) / is_empty() / start() / end()
prev_boundary(Buffer, u64) -> u64
next_boundary(Buffer, u64) -> u64

pub struct Edit { at, removed, inserted, before: Selection, after: Selection, time_ns: u64 }
pub struct Step { pub change: Change, pub selection: Selection, pub at: u64, pub removed: u64, pub added: u64 }
History.new() / record(move Edit) / mark_saved() / is_saved()
History.undo(mut Document) / redo(mut Document) -> Option<Step>

pub enum BlockKind { Blank, Frontmatter, Heading { level }, Paragraph, Quote, Callout { tone },
                     List, Code, Table, Rule, Html, Reference }
pub struct Block { pub kind: BlockKind, pub len: u64, pub body: u64, pub prefix: u64 }
pub struct Change { pub first: u64, pub removed: u64, pub added: u64 }
Blocks.len() / get(u64) -> Block / start_of(u64) -> u64 / find(u64) -> BlockPos
Blocks.parse(Buffer)
Blocks.edited(Buffer, at, removed, inserted) -> Change

pub struct InlineSpan { pub start: u32, pub end: u32, pub style: u32 }
// Bits: STRONG 1, EMPHASIS 2, CODE 4, STRIKE 8, LINK 16, MARKER 32
InlineScanner.scan(mut s, text: [u8], mut out: Vec<InlineSpan>)
```

Garantías que nadie puede romper:

- Hay al menos un bloque, y las longitudes suman el archivo entero.
- `Change` dice que los bloques `[first, first + removed)` pasan a ser `[first, first + added)`. Siempre incluye el bloque editado.
- Los `InlineSpan` salen ordenados y sin solaparse. Lo que no aparece es texto normal.
- `Edit.time_ns` viene de `std.perf.now_ns()`. El historial no lee el reloj, así que los tests lo controlan.

### 5.3 `bemd_render`

```blood
pub service Shaper {
    fn shape(slot: u32, text: [u8], runs: [Run], para: Para) -> Extent
    fn caret(slot: u32, at: u32) -> Rect
    fn hit(slot: u32, x: f32, y: f32) -> u32
    fn range_rects(slot: u32, from: u32, to: u32, mut out: Vec<Rect>)
    fn lines(slot: u32, count: u32, mut out: Vec<u32>)
    fn image(path: str) -> ImageInfo                // tamaño e id; id < 0 si no se puede leer
}
pub service Painter {
    fn paint(slot: u32, pad: f32, y0: u32, w: u32, h: u32)
    fn page(page: u32, w: u32, h: u32)
    fn upload(page: u32, x: u32, y: u32, w: u32, h: u32)
    fn draw(draws: [Draw], clear: u32)
}

View.new(width: f32, height: f32, scale: f32) / resize(width, height, scale) / forget_gpu()
View.set_title(str, unsaved: bool) / set_notice(str)
View.set_ephemeral(bool)                            // la barra superior de un borrador
View.set_light(bool) / is_light() -> bool
View.apply(Change)                                  // tras cada Document.splice
View.render(Document, caret: u64, preedit: [u8])
View.locate(Document, x: f32, y: f32) -> u64        // punto → offset
View.vertical(Document, caret: u64, down: bool) -> u64
View.line_edge(Document, caret: u64, end: bool) -> u64
View.scroll_by(f32) / reveal_caret(keep_goal: bool) / caret_rect() -> Rect

TextMap.to_visible(u64) -> u64 / to_source(u64) -> u64
```

`Shaper` guarda una composición por ranura, hasta el siguiente `shape` en ella:

| Ranura | Contenido |
|---|---|
| `SLOT_ACTIVE` (0) | Siempre el bloque del cursor |
| `SLOT_LEAF` (1) | Cualquier otra hoja, de usar y tirar |
| `SLOT_LABEL` (2) | Textos de la interfaz |

`Shaper.image` carga la imagen la primera vez y después responde de memoria.
Se llama antes de dibujar el fotograma. La imagen se dibuja con un `Draw` cuya página es `IMAGE_PAGE + id`.

### 5.4 Frontera con C

`Para`, `Run`, `Extent`, `Rect`, `Draw`, `Window` y `Event` son `@repr(C)`: tienen la misma forma en memoria que en C.
Su espejo está en `bemd_app/c/bemd_platform.h`.
La compilación solo vigila el tamaño del lado C: quien cambie un campo tiene que cambiar los dos lados a la vez.

`bp_stdin_is_tty`, `bp_read_stdin_chunk` y `bp_detach` son del proceso, no de la ventana: van antes de `bp_open`.

`bp_inject` mete teclas falsas en la cola de SDL, para tests y medidas.
Reutiliza 16 textos: hay que leer los eventos antes de encolar otros 16.

### 5.5 Reparto de archivos en la fase 1

Es historia: la fase 1 ya terminó. Entonces cada archivo tenía un solo dueño.

| Agente | Archivos |
|---|---|
| **A** · búfer, historial, selección | `bemd_core/buffer.blood`, `history.blood`, `selection.blood`, `buffer_tests.blood`, `package.blood`, y `package.lock` |
| **B** · bloques y marcadores | `bemd_core/blocks.blood`, `inline.blood`, `blocks_tests.blood`, y los tests nuevos que cree para marcadores |
| **C** · estilos, hojas, franjas | Todo `bemd_render/`, y `bemd_app/reference_tests.blood` con sus imágenes en `bemd_app/reference/` (por crear) |
| **Nadie** | `bemd_core/lib.blood`, el resto de `bemd_app/`, `bench/`, `workspace.blood`, `docs/` |

El agente A es el único que añade dependencias, porque necesita `ui.doc` para comparar.

| Agente | Qué sustituye de la fase 0 |
|---|---|
| A | Historial sin agrupar ni límite; movimiento por carácter Unicode en vez de letra visible |
| B | `start_of` y `find` lineales; reglas en línea simplificadas |
| C | Una hoja por bloque; atlas que se vacía entero al llenarse; listas sin sangría ni viñetas dibujadas |

## 6. Plan por fases

| Fase | Entrega | Se aprueba si |
|---|---|---|
| **0** (hecha) | Paquetes, C, párrafo editable, medidas e interfaces | Mediana < 0.40 ms, texto nítido, acentos |
| **1 A** (hecha) | Búfer, historial y selección | Coincide con `ui.doc` en 10 000 ediciones aleatorias |
| **1 B** (hecha) | Bloques por ventana y marcadores | Pasa las comparaciones con `md` |
| **1 C** (hecha) | Estilos, hojas y franjas | Las imágenes de referencia coinciden con la sección 2 |
| **2 A** (hecha) | Vista viva: revelado, correspondencias, ratón | Cada clic lleva al byte correcto |
| **2 B** (hecha) | Abrir, guardar, diálogos, arrastrar, vigilancia | Interrumpir el guardado no daña el archivo |
| **2 C** (hecha) | Scroll, barras y modo zen | Scroll con percentil 99 < 1 ms en 1.46 MB |
| **3 A** (hecha) | Modos Lectura y Doble | Scroll sincronizado |
| **3 B** (hecha) | Búsqueda, ir a título, índice | – |
| **3 C** (hecha) | Tablas, código coloreado, casillas, notas, imágenes PNG | – |
| **4 A** (hecha) | Ajuste de rendimiento | `bemd --bench` es prueba obligatoria |
| **4 B** (hecha) | Lanzador, icono, asociación con `.md`, configuración TOML | – |
| **4 C** (hecha) | Revisión independiente | Sin pérdida de datos con archivos corruptos o extremos |
| **v2, ola 1** (hecha) | Enlaces relativos y anclas, `Ctrl+H`, `Ctrl+T`, búsqueda en carpeta, gestión de archivos y panel de 3 pestañas | – |
| **v2, ola 2** (hecha) | Revisión de cambios externos, plegado, imágenes JPEG, WebP y SVG, y Go, HTML, CSS y TOML | – |
| **v2, ola 3** (hecha) | Cierre: captura, documentos e instalación | La puerta de calidad pasa |

Al terminar la fase 2 ya se puede escribir a diario con `bemd`.

## 7. Resultados de la fase 0

### 7.1 Cómo repetirlos

```sh
blood check && blood lint && blood test
blood build bemd_app.main -o ./bemd
./bemd archivo.md                       # editar
./bemd --bench                          # latencia por tecla; falla si no pasa la puerta
./bemd --render-smoke /tmp/bemd.png     # captura sin mostrar ventana; admite --theme light|dark
                                        # y --mode live|read|split
```

Compilar necesita espacio temporal. Si `/tmp` está lleno, define `TMPDIR` en otro disco.

### 7.2 Latencia

Medida en el portátil: 1920×1200, escala 1.25, `wayland/opengles2`, ventana oculta.
Son cinco rondas de 1000 teclas y decide la ronda mediana.

| Caso | Mediana | Percentil 99 |
|---|---|---|
| Teclas seguidas, sin pausa (la puerta) | 0.191 ms | 0.509 ms |
| Una tecla cada 8 ms | 1.095 ms | 1.964 ms |
| Párrafo de 1500 caracteres | 0.569 ms | 1.618 ms |

Una ejecución anterior dio 0.189 / 0.297 ms en la puerta: la mediana es estable, el percentil 99 no.

**La puerta se cumple con teclas seguidas, no al ritmo de una persona.**
Entre teclas, el procesador baja su frecuencia y cada una cuesta entre cuatro y seis veces más.
Aun así es menos del 7 % de un fotograma de 60 Hz.
Con otros programas cargando la máquina, alguna ronda suelta superó el límite.

**Cierre de la v2** (26 de diciembre de 2026, mismo portátil, 569 tests, programa de 2.2 MiB):

| Medida | Resultado | Límite |
|---|---|---|
| Tecla, mediana / percentil 99 | 0.205 / 0.260 ms | 0.25 / 0.60 ms |
| Scroll en 1.46 MB con ratos libres, percentil 99 | 0.091 ms | 1 ms |
| Arranque hasta el primer fotograma | 80 ms (±10) | 120 ms (objetivo) |
| Fotogramas en reposo | 0, tras uno que quita la barra de scroll | 0 |

### 7.3 Límites conocidos

| Límite | Cuándo se resuelve |
|---|---|
| Sin método de entrada (por ejemplo sin fcitx5), el acento pendiente no se ve. La letra acentuada sí sale bien. SDL no avisa de la tecla pendiente | Sin plan: el escritorio usa fcitx5, y ahí sí se ve |
| La selección no se dibuja y no hay portapapeles | Resuelto en la fase 2 |
| Los marcadores en línea se ven siempre | Resuelto en la fase 2 |
| No se detecta si otro programa cambió el archivo; guardar lo sobrescribe | Resuelto en la fase 2 |
| Cerrar con cambios avisa en la barra y exige una segunda pulsación, sin diálogo | Resuelto en la fase 2 |
| Las tablas se ven como texto monoespaciado | Resuelto en la fase 3 |
| En la cabecera de una tabla, un `` ` `` sin cerrar con otro en una celda posterior deja de verse como tabla hasta cerrarlo. `pkg/md` no separa columnas entre dos `` ` `` | Sin plan: depende de `pkg/md` |
| Una tabla que empieza en la misma línea que la marca de su elemento, como `- \| a \| b \|`, se ve en Markdown. También las que van dentro de una cita o de un callout | Sin plan |
| Teclear en una tabla mide todas sus celdas: unos 1.3 ms por tecla con 20 filas y 10 ms con 500. `--bench` no lo mide | Sin plan |
| Editar dentro de un `<details>`, o crear y quitar bloques, vuelve a buscar los `<details>` en todos los bloques HTML. Teclear en un párrafo de fuera no | Sin plan |
| En claro, sobre una coincidencia de búsqueda (`hallazgo`) pasan de 4.5:1 el cuerpo, los títulos y el código sin color. Un enlace se queda en 4.3, un marcador en 3.9 y `ceniza` en 3.7. En oscuro ocurre igual | Sin plan: depende del color elegido para `hallazgo` |
| Lo copiado puede perderse al cerrar la ventana: en Wayland lo sirve el propio programa. En Omarchy lo conserva el historial del portapapeles | Sin plan |
| El título propio de un callout se ve en un solo estilo y en una línea: sin negrita ni código, sin enlaces que pulsar, y cortado si no cabe en la columna | Sin plan |
| Un tema de Omarchy modificado a mano, sin cambiar de tema, no se nota hasta el próximo cambio | Sin plan |
| Cada tecla pide memoria una o dos veces en Blood: el historial guarda lo tecleado. Editar, componer y pintar ya no piden | Sin plan |
| Con un bloque de código a la vista, cada fotograma pide memoria dos veces más para su pastilla. En `--bench` son 336 peticiones por cada 100 teclas, frente a 136 | Sin plan: cuesta unos 0.006 ms por tecla |

### 7.4 Decisión por confirmar

Un salto de línea simple dentro de un párrafo no es un salto en Markdown.
Hoy se ve como espacio, salvo en el bloque del cursor, donde se ve como salto.
Así se edita lo que hay en el archivo, pero el párrafo puede cambiar de altura al entrar.

<img src="assets/bemd.svg" width="96" height="96" alt="Gota de sangre carmesí sobre fondo negro">

# bemd

`bemd` (Blood Editor Markdown) es un editor de Markdown para Linux que parece una página impresa en tinta sobre obsidiana.
Escribes sobre el documento ya compuesto y la sintaxis aparece solo donde está el cursor.

Está escrito en Blood 0.0.20, con SDL3, Pango y Cairo.

| Si buscas | Ve a |
|---|---|
| Qué hace | [Características](#características) |
| Ponerlo en marcha | [Instalación](#instalación) y [Uso](#uso) |
| Qué tecla hace qué | [Modos](#modos) y [Atajos de teclado](#atajos-de-teclado) |
| Cambiar la fuente, el tamaño o el autoguardado | [Configuración](#configuración) |
| Compilar, probar y medir | [Desarrollo](#desarrollo) |

## Características

- **Rápido.** El objetivo es tardar menos de 0.25 ms por tecla. Una tecla recompone un bloque, nunca el documento.
- **Quieto en reposo.** El cursor no parpadea. Las gotas y el pulso de sangre duran menos de un segundo, y después no se dibuja nada.
- **Sigue donde lo dejaste.** Sin argumentos, abre el último archivo y la última carpeta.
- **Letra a tu medida.** Se cambia de píxel en píxel desde la barra inferior, y `bemd` recuerda el tamaño.
- **Respeta el archivo.** Abrir y guardar sin editar lo deja idéntico, byte a byte.
- **Guarda sin riesgo.** Escribe una copia temporal y solo entonces sustituye el archivo.
- **Vigila el disco.** Si otro programa cambia el archivo, lo recarga. Si además tienes cambios sin guardar, te pregunta.
- **Edita las tablas ya dibujadas**, celda a celda, sin ver las barras del Markdown.
- **Abre carpetas** y enseña sus archivos `.md` en un panel lateral.
- **Entiende el Markdown de GitHub.** Tablas, casillas, notas al pie, código coloreado y avisos `> [!NOTE]`, que se ven como tarjetas.
- **Muestra el frontmatter**, la cabecera entre `---` de archivos como `SKILL.md`, y deja editarlo.
- **Abre los enlaces** en tu navegador predeterminado.
- **Enseña imágenes PNG locales** dentro del texto.

**Límites:** solo abre texto UTF-8. No tiene pestañas, fórmulas, Mermaid, exportación a PDF ni corrector.

## Instalación

Necesitas:

- Blood 0.0.20 y Clang 16 o posterior;
- SDL3, Pango y Cairo, con sus archivos de desarrollo;
- las fuentes Noto Serif, Noto Serif Display, Adwaita Sans y JetBrainsMono Nerd Font.

Desde la carpeta del repositorio:

```sh
./scripts/install.sh
```

No pide `sudo`: todo queda en tu carpeta personal.

| Qué instala | Dónde |
|---|---|
| Programa | `~/.local/bin/bemd` |
| Icono | `~/.local/share/icons/hicolor/scalable/apps/bemd.svg` |
| Lanzador del menú | `~/.local/share/applications/bemd.desktop` |

| Opción | Qué hace |
|---|---|
| `--build` | Compila aunque ya exista `./bemd`. Úsala para actualizar |
| `--set-default` | Abre los archivos Markdown con `bemd` |

`~/.local/bin` tiene que estar en el `PATH`; si falta, el instalador avisa.

Para desinstalar, borra los tres archivos de la tabla.

## Uso

```sh
bemd archivo.md     # abre el archivo; si no existe, se crea al guardar
bemd                # retoma el último archivo y la última carpeta, o abre una muestra
bemd --help         # todas las opciones
```

También puedes arrastrar un `.md` a la ventana, o abrir una carpeta con `Ctrl+Shift+P`.

`bemd` apunta la ruta del último archivo, la de la última carpeta y el tamaño de letra en `~/.local/state/bemd/state.toml`.
Si defines `XDG_STATE_HOME`, lo guarda en `$XDG_STATE_HOME/bemd/state.toml`.
Ahí nunca hay texto de tus documentos. Si borras el archivo, `bemd` empieza con la muestra.

### Avisos y tareas

- **Avisos.** `> [!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]` y `[!CAUTION]` se ven como tarjetas, con su color, su icono y su nombre en español. La etiqueta `[!NOTE]` solo aparece, y se puede editar, con el cursor en su línea.
- **Tareas.** `- [ ] ` y `- [x] ` se ven como una casilla, también con el cursor en su línea. `Retroceso` al principio del texto quita la casilla entera.

## Modos

| Modo | Atajo | Qué muestra |
|---|---|---|
| **Viva** | por defecto | El documento compuesto, con la sintaxis solo donde está el cursor |
| **Lectura** | `Ctrl+E` | Sin cursor ni sintaxis. No se puede editar |
| **Doble** | `Ctrl+Shift+E` o `Ctrl+\` | Markdown a la izquierda y resultado a la derecha |
| **Zen** | `F11` | Sin barras ni panel lateral, con la línea activa a media altura |

El mismo atajo activa y desactiva cada modo. Zen se combina con los otros tres.

## Atajos de teclado

`F1` o `Ctrl+/` los enseña dentro de `bemd`; también sirve pulsar `F1 atajos`, abajo a la derecha.
En un teclado español o latinoamericano, `Ctrl+/` es `Ctrl+Shift+7`. `Esc` cierra la ayuda.

### Archivo

| Atajo | Acción |
|---|---|
| `Ctrl+N` | Documento nuevo |
| `Ctrl+P` | Abrir un archivo |
| `Ctrl+Shift+P` | Abrir una carpeta y ver sus archivos `.md` |
| `Ctrl+S` | Guardar. Si vuelves a mano al texto guardado, no queda nada pendiente |
| `Ctrl+Shift+S` | Guardar como |
| `Ctrl+Q` | Cerrar. Con cambios sin guardar, la segunda pulsación los descarta |

Cuando `bemd` avisa de algo pendiente:

| Atajo | Acción |
|---|---|
| `Alt+M` | Conservar lo tuyo, si otro programa cambió el archivo |
| `Alt+D` | Cargar lo del disco, si otro programa cambió el archivo |
| `Alt+D` | Descartar tus cambios, si ibas a abrir otro documento |
| `Esc` | Cancelar y seguir en este documento |

### Buscar y moverse

| Atajo | Acción |
|---|---|
| `Ctrl+F` | Buscar |
| `Enter` / `Shift+Enter` | Coincidencia siguiente / anterior |
| `Ctrl+O` | Ir a un título. Basta con escribir parte del nombre |
| `Ctrl+Shift+O` | Mostrar u ocultar el panel lateral, con los títulos y los archivos |
| `Esc` | Cerrar la búsqueda o la lista de títulos |
| `Inicio` / `Fin` | Principio / final de la línea |
| `Ctrl+Inicio` / `Ctrl+Fin` | Principio / final del documento |
| `RePág` / `AvPág` | Una pantalla arriba / abajo |

### Editar

| Atajo | Acción |
|---|---|
| `Ctrl+B` / `Ctrl+I` | Negrita / cursiva |
| `Ctrl+K` | Enlace |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Deshacer / rehacer |
| `Ctrl+C` / `Ctrl+X` / `Ctrl+V` | Copiar / cortar / pegar |
| `Ctrl+A` | Seleccionar todo |
| `Shift` + movimiento | Ampliar la selección |
| `Enter` | En una lista, abre el elemento siguiente; en uno vacío, la cierra |
| `Tab` / `Shift+Tab` | Aumentar / reducir la sangría |

### Tablas

| Atajo | Acción |
|---|---|
| `Tab` / `Shift+Tab` | Celda siguiente / anterior |
| `Enter` | Celda de debajo |
| `Tab` en la última celda, o `Enter` en la última fila | Añadir una fila |
| `Ctrl+Enter` | Añadir una fila debajo |
| `Ctrl+Shift+→` | Añadir una columna a la derecha |
| `↑` / `↓` | Fila de arriba / de abajo; en los extremos, salir de la tabla |

Con el cursor en una tabla de la vista Viva aparecen encima cuatro botones: `+ Fila`, `− Fila`, `+ Col` y `− Col`.
Actúan sobre la fila o la columna del cursor, y `Ctrl+Z` deshace cada pulsación.
No se pueden quitar la cabecera, la única fila de datos ni la única columna: el botón sale en gris.

### Ver

| Atajo | Acción |
|---|---|
| `Ctrl++` o `Ctrl+=` / `Ctrl+-` | Letra 1 px más grande / más pequeña, de 10 a 44 px |
| `Ctrl` + rueda | Lo mismo, 1 px por paso |
| `Ctrl+0` | Tamaño normal: 18 px, o el `font_size` de tu configuración |

También valen `+`, `-` y `0` del teclado numérico.

### Ratón

- Un clic en una casilla la marca o la desmarca.
- Doble clic selecciona la palabra. Triple clic selecciona el bloque.
- `Shift` + clic amplía la selección.
- `Ctrl` + clic en un enlace lo abre en tu navegador predeterminado y no mueve el cursor. En Lectura, y a la derecha en Doble, basta un clic.
- La rueda desplaza la página aunque el cursor quede fuera de la vista. La página vuelve a él cuando tecleas o lo mueves.
- Con el puntero sobre el panel lateral, la rueda desplaza su lista y no la página.
- Un clic en un archivo del panel lateral lo abre. Si tienes cambios sin guardar, pregunta antes.
- Un clic en una carpeta del panel lateral la despliega o la pliega. Al abrir otra carpeta, sus subcarpetas empiezan plegadas, salvo las que llevan al archivo abierto.

`bemd` solo abre direcciones `https://`, `http://` y `mailto:`; una que empieza por `www.` se abre con `https://`.
Un enlace a otro archivo, como `[notas](notas.md)`, no se abre.

### Barra superior

| Botón | Qué hace |
|---|---|
| `☰` | Mostrar u ocultar el panel lateral |
| `Abrir` / `Carpeta` | Abrir un archivo / una carpeta |
| `Guardar` | Guardar. Con cambios pendientes se ve en rojo, con una gota |
| `Viva`, `Lectura` o `Doble` | Dice el modo actual, y al pulsarlo pasa al siguiente |
| `Buscar` | Abrir la búsqueda |
| `?` | Ver los atajos |

En una ventana estrecha se esconden algunos botones; sus atajos siguen funcionando.
El panel lateral necesita una ventana de 860 px o más. Si no cabe, `bemd` te avisa.

### Tamaño de letra

En el centro de la barra inferior está el control `−  18 px  +`, con el tamaño actual del cuerpo.

- `−` y `+` cambian la letra 1 px.
- El número vuelve al tamaño normal.
- La columna conserva su ancho: con letra pequeña cabe más texto por línea, y con letra grande, menos.

`bemd` recuerda el tamaño elegido y lo usa la próxima vez, por encima de `font_size` y `zoom`.
Al volver al tamaño de tu configuración, `bemd` deja de recordarlo y manda otra vez `config.toml`.

El control no se ve en modo Zen ni en una ventana muy estrecha; los atajos siguen funcionando.

## Configuración

`bemd` lee `~/.config/bemd/config.toml` al arrancar.
Si defines `XDG_CONFIG_HOME`, lo busca en `$XDG_CONFIG_HOME/bemd/config.toml`.
El archivo es opcional: `bemd` no lo crea, y lo que no pongas conserva su valor por defecto.

```toml
[editor]
font_body = "Noto Serif"  # o "iA Writer Quattro S", si la tienes instalada
font_size = 18.0
autosave = false
autosave_ms = 800

[ui]
zoom = 1.0
mode = "live"
sidebar = false
zen = false
blood_fx = true
```

| Clave | Qué cambia | Valores | Por defecto |
|---|---|---|---|
| `font_body` | Fuente del cuerpo | Nombre de una fuente instalada | `"Noto Serif"` |
| `font_size` | Tamaño del cuerpo, en píxeles. Los títulos y el código crecen en proporción | De 10 a 36 | `18.0` |
| `zoom` | Ampliación de todo el texto | De 0.5 a 2.5 | `1.0` |
| `autosave` | Guardar solo | `true` o `false` | `false` |
| `autosave_ms` | Espera sin teclear antes de guardar solo, en milisegundos | De 200 a 60000 | `800` |
| `mode` | Modo inicial | `"live"` (Viva), `"read"` (Lectura) o `"split"` (Doble) | `"live"` |
| `sidebar` | Empezar con el panel lateral abierto | `true` o `false` | `false` |
| `zen` | Empezar en modo Zen | `true` o `false` | `false` |
| `blood_fx` | Gotas al teclear, saltar de línea, borrar una selección o marcar una casilla, y pulso al guardar | `true` o `false` | `true` |

- Las secciones `[editor]` y `[ui]` son opcionales y admiten cualquiera de estas claves.
- Un número fuera de rango pasa al límite más cercano.
- Con una letra grande, el zoom máximo baja: el texto nunca pasa del triple de su tamaño normal.
- `bemd` ignora sin avisar las claves que no conoce y los valores que no entiende.

## Desarrollo

### Compilar y probar

```sh
blood build bemd_app.main -o ./bemd
blood check && blood lint && blood test
```

Compilar necesita espacio temporal. Si `/tmp` está lleno, define `TMPDIR` en otro disco.

### Medir

```sh
./bemd --bench                        # con el documento de muestra
./bemd --bench archivo.md             # con otro documento
./bemd --render-smoke captura.png     # guarda un fotograma en PNG, sin mostrar ventana
```

`--bench` mide lo que tarda cada tecla y cada paso de desplazamiento, sin mostrar ventana.
Termina con error si no se cumple alguno de estos límites:

| Medida | Límite |
|---|---|
| Mediana por tecla | Menos de 0.25 ms |
| Percentil 99 por tecla (99 de cada 100 tardan menos) | Menos de 0.60 ms |
| Percentil 99 al desplazarse | Menos de 1 ms |
| Fotogramas dibujados en reposo | Ninguno |

Cierra los programas pesados antes de medir: si la máquina va cargada, las cifras suben.

### Carpetas

| Carpeta | Qué contiene |
|---|---|
| `bemd_core/` | Texto, historial, selección, bloques y búsqueda |
| `bemd_render/` | Colores, estilos y composición de la página |
| `bemd_app/` | Ventana, teclado, archivos y configuración |
| `bench/` | Cálculo de las medidas |
| `assets/`, `scripts/` | Icono, lanzador e instalador |

El diseño completo, con sus medidas y decisiones, está en [`docs/DESIGN.md`](docs/DESIGN.md).

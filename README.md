<div align="center">

<img src="assets/bemd.svg" width="112" height="112" alt="Gota de sangre carmesí sobre fondo negro">

# bemd — Blood Editor Markdown

**Tinta sobre obsidiana. Un editor de Markdown nativo que responde en 0.20 ms por tecla.**

[![Blood 0.0.20](https://img.shields.io/badge/Blood-0.0.20-dc1f3a?style=flat-square&labelColor=0a0a0a)](https://github.com/anomalyco/blood)
[![SDL3 + Pango + Cairo](https://img.shields.io/badge/SDL3_+_Pango_+_Cairo-nativo-7a1020?style=flat-square&labelColor=0a0a0a)](#arquitectura)
[![Latencia: 0.20 ms por tecla](https://img.shields.io/badge/latencia-0.20_ms-ff4258?style=flat-square&labelColor=0a0a0a)](#rendimiento-real)
[![676 tests](https://img.shields.io/badge/tests-676-8fb573?style=flat-square&labelColor=0a0a0a)](CONTRIBUTING.md#pruebas)
[![Licencia MIT](https://img.shields.io/badge/licencia-MIT-d1bc8c?style=flat-square&labelColor=0a0a0a)](LICENSE)

[Instalación](#instalación) · [Atajos](#atajos-de-teclado) · [Configuración](#configuración) · [Arquitectura](#arquitectura) · [Contribuir](CONTRIBUTING.md)

<img src="assets/screenshots/hero-live.png" alt="bemd en modo Viva con skills/bemd/SKILL.md abierto: frontmatter, título con gota carmesí, enlace relativo, aviso plegable, bloque details plegado, código Go coloreado, tabla y casillas">

<table>
<tr>
<td width="50%"><img src="assets/screenshots/hero-light.png" alt="El mismo documento en modo claro: tinta oscura sobre papel hueso, con el icono de copiar en la esquina del bloque de código Go"></td>
<td width="50%"><img src="assets/screenshots/hero-split.png" alt="El mismo documento en modo Doble: el Markdown crudo a la izquierda y el resultado compuesto a la derecha"></td>
</tr>
<tr>
<td align="center">Modo claro «Pergamino y Sangre»</td>
<td align="center">Modo Doble: Markdown y resultado</td>
</tr>
</table>

</div>

Escribes sobre el documento ya compuesto, y la sintaxis aparece solo donde está el cursor.
`bemd` es un programa nativo para Linux, sin navegador dentro, escrito en [Blood](https://github.com/anomalyco/blood).

## Rendimiento real

| Qué se mide | Resultado | Límite obligatorio |
|---|---:|---:|
| Tecla, de la pulsación al dibujo (mediana) | **0.20 ms** | 0.25 ms |
| Tecla (p99: 99 de cada 100 tardan menos) | **0.26 ms** | 0.60 ms |
| Desplazarse por un archivo de 1.46 MB (p99) | **0.09 ms** | 1 ms |
| Abrir, hasta el primer fotograma, en caliente | **80 ms** | – |
| CPU en reposo | **0 %**, sin dibujar | 0 fotogramas |
| Tamaño del programa | **2.2 MiB** | – |

Son cifras de un portátil a 1920×1200, con teclas seguidas y la máquina libre. No incluyen la espera a la pantalla.

- **Con la máquina muy cargada,** por ejemplo compilando otro proyecto, la prueba no pasa: la mediana subió a 0.53 ms.
- **Al ritmo de una persona,** el procesador baja su frecuencia y cada tecla cuesta más: cerca de 1.5 ms.

Mídelo en tu máquina con `./bemd --bench`: termina con error si no se cumple un límite.

## Qué lo hace diferente

- **Estética Blood.** Hueso y carmesí sobre negro, con Noto Serif en una columna de libro. El rojo siempre significa algo: foco, acción o estructura.
- **Modo claro «Pergamino y Sangre».** Tinta oscura sobre papel hueso. `bemd` sigue el tema de tu sistema y cambia en vivo, sin reiniciar. En Omarchy lee el tema que tengas puesto; en otros escritorios, su preferencia de claro u oscuro.
- **Sangre que reacciona.** Caen gotas al teclear y un pulso recorre la barra al guardar. Duran menos de un segundo y se apagan con `blood_fx = false`.
- **Tablas siempre dibujadas.** Se editan celda a celda, como en Obsidian, sin ver las barras del Markdown. También dentro de una lista. Cuatro botones añaden y quitan filas y columnas.
- **Avisos como tarjetas.** `> [!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]` y `[!CAUTION]`, cada uno con su color y su icono.
- **Lo largo se pliega.** Los avisos y los `<details>` se abren y se cierran con un clic en su cabecera. `> [!NOTE]-` empieza plegado.
- **Hecho para `SKILL.md`, GitHub y Linear.** Frontmatter visible y editable, casillas que se marcan con un clic y notas al pie.
- **Código coloreado.** Blood, Rust, JavaScript, TypeScript, Python, shell, JSON, C, SQL, diff, YAML, Go, HTML, CSS y TOML. También dentro de una lista.
- **Botón de copiar en cada bloque de código,** un icono junto al nombre de su lenguaje. Copia solo el código, sin las vallas ni la sangría de la lista.
- **Menú `/` para insertar bloques.** Tabla, código, avisos, desplegable, tareas, regla y frontmatter, sin recordar su sintaxis. [Cómo usarlo](#insertar-un-bloque-con-).
- **Imágenes locales** en PNG, JPEG, WebP y SVG.
- **Tres modos y Zen.** Viva, Lectura, Doble y pantalla limpia.
- **Enlaces que llevan a su sitio,** con `Ctrl`+clic. Una web se abre en tu navegador; `references/guia.md`, en `bemd`; `#titulo` salta a ese título.
- **Tu archivo es sagrado.** Abrir y guardar sin editar lo deja idéntico, byte a byte. Si otro programa lo cambia, `bemd` avisa y no recarga nada por su cuenta.
- **Revisa lo que cambió un agente.** Aunque no hayas editado nada, sus cambios esperan tu decisión. `Alt+V` los enseña para aceptar o rechazar cada uno, `Alt+D` los carga todos y `Alt+M` conserva lo tuyo.
- **Enseña borradores de un agente.** `bemd show` abre un Markdown que llega por una tubería, sin crear archivos, y puede devolverlo editado. [Cómo usarlo](#borradores-de-agentes-y-tuberías).
- **Sigue donde lo dejaste.** Recuerda el último archivo, la última carpeta y el tamaño de letra.

**Límites:** solo abre texto UTF-8 y solo enseña imágenes locales. No tiene pestañas, fórmulas, Mermaid, exportación a PDF ni corrector.

## Moverte por una carpeta

| Para | Cómo |
|---|---|
| Ir a un archivo de la carpeta o a uno reciente | `Ctrl+T` y parte del nombre |
| Ejecutar un comando o saltar a un título | En la misma caja, empieza con `>` o con `#` |
| Cambiar de tema | `Ctrl+T` y `>tema`: Automático, Oscuro (Blood) o Claro (Pergamino) |
| Buscar en todos los `.md` | `Ctrl+Shift+F` |
| Buscar y reemplazar en el archivo | `Ctrl+H` |
| Ver el panel lateral | `Ctrl+Shift+O`. Tiene tres pestañas: **Títulos**, **Archivos** y **Buscar** |
| Crear un archivo o una carpeta | Clic derecho en la pestaña **Archivos**: sobre una carpeta, para crear dentro; en el espacio vacío, para crear en la raíz |
| Renombrar | `F2`, o clic derecho y `Renombrar` |
| Tirar | Clic derecho y `Enviar a la papelera`. Va a la papelera del escritorio, así que se puede recuperar |

La lista incluye las carpetas ocultas con `.md`, como `.claude`, `.agents` o `.github`, para editar skills e instrucciones de agentes. No entra en `.git`, `.blood`, `node_modules`, `target` ni en las cachés.

La lista de archivos se actualiza sola cuando otro programa crea, borra o renombra algo.

## Instalación

Necesitas Linux x86-64 y:

- [Blood](https://github.com/anomalyco/blood) 0.0.20 y Clang 16 o posterior;
- SDL3, Pango, Cairo, librsvg, libjpeg y libwebp, con sus archivos de desarrollo;
- las fuentes Noto Serif, Noto Serif Display, Adwaita Sans y JetBrainsMono Nerd Font.

En Arch Linux, todo menos Blood:

```sh
sudo pacman -S --needed clang sdl3 pango cairo librsvg libjpeg-turbo libwebp noto-fonts adwaita-fonts ttf-jetbrains-mono-nerd
```

Después:

```sh
git clone https://github.com/ruben-salas20/bemd.git
cd bemd
./scripts/install.sh --set-default
```

El instalador compila `bemd` si hace falta y lo deja en tu carpeta personal, sin `sudo`.

| Opción | Qué hace |
|---|---|
| `--set-default` | Abre los archivos Markdown con `bemd` |
| `--build` | Compila aunque ya exista `./bemd`. Úsala para actualizar |

| Qué instala | Dónde |
|---|---|
| Programa | `~/.local/bin/bemd` |
| Icono | `~/.local/share/icons/hicolor/scalable/apps/bemd.svg` |
| Lanzador del menú | `~/.local/share/applications/bemd.desktop` |

`~/.local/bin` tiene que estar en el `PATH`; si falta, el instalador avisa. Para desinstalar, borra esos tres archivos.

### Solo compilar

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood build bemd_app.main -o ./bemd
```

## Uso

```sh
bemd archivo.md     # abre el archivo; si no existe, se crea al guardar
bemd                # retoma el último archivo, o abre una muestra
bemd show           # enseña un borrador que llega por una tubería
bemd --help         # todas las opciones
```

También puedes arrastrar un `.md` a la ventana.

| Modo | Atajo | Qué muestra |
|---|---|---|
| **Viva** | por defecto | El documento compuesto, con la sintaxis solo donde está el cursor |
| **Lectura** | `Ctrl+E` | Sin cursor ni sintaxis. No se puede editar |
| **Doble** | `Ctrl+Shift+E` o `Ctrl+\` | Markdown a la izquierda y resultado a la derecha |
| **Zen** | `F11` | Sin barras ni panel lateral. Se combina con los otros tres |

En Lectura, el teclado desplaza la página como en un lector:

| Tecla | Qué hace |
|---|---|
| `↓` / `↑` | Bajar / subir un poco |
| `Espacio` / `Shift+Espacio` | Bajar / subir una pantalla. También `AvPág` / `RePág` |
| `Inicio` / `Fin` | Ir al principio / al final del documento |

Con `Shift` o `Ctrl`, las flechas, `Inicio` y `Fin` siguen moviendo el cursor y seleccionando.

### Insertar un bloque con `/`

En modo Viva, escribe `/` en una línea vacía y se abre el menú junto al cursor.

| Tecla | Qué hace |
|---|---|
| Letras | Filtran la lista: `/tab` deja la tabla, y `/aviso`, el aviso |
| `↓` / `↑` | Cambian de fila |
| `Enter` o clic | Inserta el bloque. `Ctrl+Z` lo deshace de una vez |
| `Esc` | Cierra el menú y deja escrito lo que tecleaste |

El menú no se abre dentro de código, frontmatter, tablas ni HTML. `Frontmatter` solo sale al principio del archivo.

## Borradores de agentes y tuberías

`bemd show` enseña un Markdown que aún no es un archivo. No crea ninguno temporal ni cambia lo que `bemd` recuerda de tu sesión.

```sh
gh issue view 42 --json body -q .body | bemd show --title "Issue 42"   # lo que llega por la tubería
bemd show "# Título"                                                   # o como argumento
bemd show --read <<'EOF'
# Plan
- [ ] Primer paso
EOF
bemd show --stdout <borrador.md >revisado.md                           # espera y devuelve el texto editado
```

| Opción | Qué hace |
|---|---|
| `-t`, `--title` | Pone el título de la ventana. Sin él, «borrador» |
| `--read` | Empieza en modo Lectura |
| `--wait` | Espera a que cierres la ventana. Sin él, el comando vuelve enseguida y la ventana sigue abierta |
| `--stdout` | Espera y, al cerrar, escribe el texto en la salida estándar, con tus cambios |
| `--` | Lo que sigue es el texto, aunque empiece por `-` |

- **`bemd -`** equivale a `bemd show --wait`, con el texto por la entrada estándar.
- **`Copiar`,** en la barra superior, copia todo el Markdown de un clic.
- **`Guardar`** pregunta dónde. Desde entonces es un archivo normal.
- **Al cerrar,** `bemd` pregunta si hay cambios sin copiar ni guardar. Con `--stdout` no pregunta: cerrar es devolver el texto.
- **Tras `Copiar`,** pega antes de cerrar si tu escritorio no guarda un historial del portapapeles. En Linux, lo copiado puede irse con la ventana.
- **Límites:** solo texto UTF-8, y 16 MB por la entrada estándar.
- **Códigos de salida:** `0` si fue bien, `1` si no pudo leer el texto o abrir la ventana y `2` si no entiende las opciones. Sin `--wait`, el comando vuelve cuando la ventana ya está abierta.

Para que un agente lo use, copia esto en su skill o en su `AGENTS.md`:

```markdown
## Enseñar borradores con `bemd`

Antes de publicar un texto largo en Markdown (issue, PR, comentario o documento), enséñalo:

- Solo para que lo vea, sin esperar: `bemd show --title "Título" <<'EOF'` … `EOF`
- Para que lo corrija: `bemd show --stdout --title "Título" <<'EOF'` … `EOF`.
  Espera a que cierre la ventana. La salida estándar es el texto definitivo: úsalo tal cual.

No crees archivos temporales para esto. Si el código de salida no es 0, no des el texto por revisado.
```

## Atajos de teclado

`F1` los enseña dentro de `bemd`.

### Archivo y navegación

| Atajo | Acción |
|---|---|
| `F1` o `Ctrl+/` | Ver todos los atajos |
| `Ctrl+N` / `Ctrl+P` | Documento nuevo / abrir un archivo |
| `Ctrl+Shift+P` | Abrir una carpeta y ver sus archivos `.md` |
| `Ctrl+S` / `Ctrl+Shift+S` | Guardar / guardar como |
| `Ctrl+Q` | Cerrar. Con cambios sin guardar, la segunda pulsación los descarta |
| `Ctrl+T` | Ir a un archivo de la carpeta o reciente. Con `>` delante, a un comando; con `#`, a un título |
| `Ctrl+F`, `Enter` / `Shift+Enter` | Buscar, coincidencia siguiente / anterior |
| `Ctrl+H` | Buscar y reemplazar. `Tab` cambia de campo; en el segundo, `Enter` reemplaza una y `Ctrl+Enter`, todas |
| `Ctrl+Shift+F` | Buscar en todos los `.md` de la carpeta |
| `Ctrl+O` | Ir a un título. Basta con escribir parte del nombre |
| `Ctrl+Shift+O` | Mostrar u ocultar el panel lateral, con títulos, archivos y búsqueda |
| `F2` | Renombrar el archivo abierto, o la carpeta que acabas de pulsar en el panel lateral |
| Clic derecho en la pestaña **Archivos** | Crear, renombrar o tirar lo que hay bajo el puntero |

### Texto

| Atajo | Acción |
|---|---|
| `Ctrl+B` / `Ctrl+I` / `Ctrl+K` | Negrita / cursiva / enlace |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Deshacer / rehacer |
| `Tab` / `Shift+Tab` | En una lista, aumentar / reducir la sangría |
| `/` en una línea vacía | Abrir el menú para insertar un bloque |
| `Enter` | En una lista, elemento siguiente. En un bloque de código, línea nueva con la misma sangría |
| `Ctrl++` / `Ctrl+-` / `Ctrl+0` | Letra más grande / más pequeña / tamaño normal |
| `Ctrl`+rueda | Cambiar el tamaño de letra |

### Tablas

| Atajo | Acción |
|---|---|
| `Tab` / `Shift+Tab` | Celda siguiente / anterior. En la última celda, `Tab` añade una fila |
| `Enter` | Celda de debajo. En la última fila, añade otra |
| `Ctrl+Enter` | Añadir una fila debajo |
| `Ctrl+Shift+→` | Añadir una columna a la derecha |

### Ratón

| Gesto | Acción |
|---|---|
| `Ctrl`+clic en un enlace | Abrirlo: una dirección, en el navegador; otro archivo, en `bemd`; `#título`, saltando a él |
| Clic en un enlace, en Lectura o a la derecha en Doble | Lo mismo |
| Clic en una casilla | Marcarla o desmarcarla |
| Clic en el icono de copiar de un bloque de código | Copiar su código |
| Clic en la cabecera de un aviso o de un `<details>` | Plegarlo o desplegarlo. El archivo no cambia |
| Doble clic / triple clic | Seleccionar la palabra / el bloque |

Al navegador solo van las direcciones `https://`, `http://` y `mailto:`, y las que empiezan por `www.`.
Un enlace a un archivo nunca lo ejecuta: si no es texto, `bemd` avisa y no lo abre.

<details>
<summary><b>Cuando <code>bemd</code> pregunta, y otros teclados</b></summary>

| Atajo | Acción |
|---|---|
| `Alt+V` | Revisar los cambios uno a uno, si otro programa cambió el archivo |
| `Alt+M` | Conservar lo tuyo, si otro programa cambió el archivo |
| `Alt+D` | Cargar lo del disco, si otro programa cambió el archivo |
| `Alt+D` | Descartar tus cambios, si ibas a abrir otro documento |
| `Esc` | Cancelar y seguir en este documento |

Un clic en el aviso de cambios externos también abre la revisión.
Al revisar cambios, `↑` y `↓` van de uno a otro. `a` o `Enter` acepta el elegido y `r` lo rechaza.
`Ctrl+Z` deshace lo aceptado, y `Esc` cierra la revisión.

En un teclado español o latinoamericano, `Ctrl+/` es `Ctrl+Shift+7`.

</details>

## Configuración

`bemd` lee `~/.config/bemd/config.toml` al arrancar, o `$XDG_CONFIG_HOME/bemd/config.toml` si defines esa variable.
El archivo es opcional: lo que no pongas conserva su valor por defecto.

```toml
[editor]
font_body = "Noto Serif"
font_size = 18.0
autosave = false
autosave_ms = 800

[ui]
zoom = 1.0
mode = "live"
sidebar = false
zen = false
blood_fx = true
theme = "auto"
```

| Clave | Qué cambia | Valores |
|---|---|---|
| `font_body` | Fuente del cuerpo | Una fuente instalada |
| `font_size` | Tamaño del cuerpo, en píxeles | De 10 a 36 |
| `autosave` | Guardar solo | `true` o `false` |
| `autosave_ms` | Espera sin teclear antes de guardar solo, en milisegundos | De 200 a 60000 |
| `zoom` | Ampliación de todo el texto | De 0.5 a 2.5 |
| `mode` | Modo inicial | `"live"` (Viva), `"read"` (Lectura) o `"split"` (Doble) |
| `sidebar` | Empezar con el panel lateral abierto | `true` o `false` |
| `zen` | Empezar en modo Zen | `true` o `false` |
| `blood_fx` | Gotas y pulso de sangre | `true` o `false` |
| `theme` | Colores | `"auto"` (los del sistema), `"dark"` (Blood) o `"light"` (Pergamino) |

- Un número fuera de rango pasa al límite más cercano.
- `bemd` ignora sin avisar las claves que no conoce.
- Para probar otro tema, escribe `>tema` en `Ctrl+T`. Dura hasta que cierres `bemd`; para dejarlo fijo, usa `theme`.
- Si cambias la letra con `Ctrl++` o `Ctrl+-`, ese tamaño manda hasta que pulses `Ctrl+0`.

`bemd` recuerda tu sesión en `~/.local/state/bemd/state.toml`. Nunca guarda ahí texto de tus documentos.

| Clave | Qué recuerda |
|---|---|
| `last_file` | El último archivo |
| `last_folder` | La última carpeta |
| `recent_files` | Los 12 últimos archivos, el más reciente primero. `Ctrl+T` los ofrece |
| `font_size` | El tamaño de letra que elegiste |

## Arquitectura

```text
        teclado, ratón, archivos                 SDL3 · Pango · Cairo
                   │                                      ▲
                   ▼                                      │
┌──────────────────────────────────────┐    ┌─────────────┴────────────┐
│ bemd_app      ventana y sesión       ├───▶│ bemd_app/c   solo traduce│
└──────────────────┬───────────────────┘    └──────────────────────────┘
                   ▼
┌──────────────────────────────────────┐
│ bemd_render   estilos y composición  │    caps: []
└──────────────────┬───────────────────┘
                   ▼
┌──────────────────────────────────────┐
│ bemd_core     texto, bloques, undo   │    caps: []
└──────────────────┬───────────────────┘
                   ▼
          md · syntax (de Blood)
```

- **Las dependencias van en un solo sentido:** `bemd_app` → `bemd_render` → `bemd_core` → `md` y `syntax`.
- **El núcleo no toca el sistema.** `caps: []` es una lista de permisos vacía: el compilador impide que `bemd_core` y `bemd_render` lean archivos. Se prueban sin ventana.
- **La frontera con C es mínima.** El único C traduce llamadas a SDL3, Pango y Cairo. No decide nada sobre la edición.
- **Una tecla recompone un bloque,** nunca el documento entero.

| Si quieres | Lee |
|---|---|
| Medidas, decisiones y límites conocidos | [`docs/DESIGN.md`](docs/DESIGN.md) |
| Preparar un cambio y enviarlo | [`CONTRIBUTING.md`](CONTRIBUTING.md) |
| Trabajar en el código, seas agente o persona | [`AGENTS.md`](AGENTS.md) |
| Avisar de un problema de seguridad | [`SECURITY.md`](SECURITY.md) |

## Licencia

[MIT](LICENSE).

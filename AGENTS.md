# Guía para trabajar en `bemd`

Para agentes de IA y para personas. Reúne lo que el código no dice por sí solo: qué no se puede romper y cómo comprobarlo.
El diseño completo está en [`docs/DESIGN.md`](docs/DESIGN.md), y manda si algo de aquí lo contradice.

## Antes de empezar

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood --version        # tiene que decir 0.0.20
```

Blood cambia entre versiones sin mantener compatibilidad. Trabaja con la 0.0.20, aunque haya otra más nueva.

## Mapa

| Carpeta | Qué contiene | Qué puede tocar |
|---|---|---|
| `bemd_core/` | Búfer, historial, selección, bloques, marcadores, enlaces, búsqueda, diferencias, plegado, colores de código | Nada del sistema: `caps: []` |
| `bemd_render/` | Colores, estilos, composición, barras, panel lateral de 3 pestañas, paleta, revisión de cambios, efectos | Nada del sistema: `caps: []` |
| `bemd_app/` | Ventana, teclado, ratón, archivos, papelera, estado, configuración, `--bench` | Archivos, terminal y entorno |
| `bemd_app/c/` | El único C: SDL3, Pango, Cairo, librsvg, libjpeg, libwebp e inotify (el aviso de Linux cuando cambian archivos) | Las bibliotecas nativas |
| `bemd_app/reference/` | Imágenes de referencia, una por elemento | – |
| `bench/` | Percentiles e informe (paquete `bemd_bench`) | Nada: `caps: []` |
| `docs/DESIGN.md` | Medidas, decisiones, contrato entre paquetes, límites conocidos | – |

`caps` es la lista de permisos de un paquete en Blood. Con `caps: []`, el compilador rechaza el acceso a archivos, terminal y entorno.

| Vas a cambiar | Empieza por |
|---|---|
| Cómo se lee el Markdown | `bemd_core/blocks.blood`, `bemd_core/inline.blood` |
| Colores del código o un lenguaje nuevo | `bemd_core/highlight.blood` |
| La revisión de cambios externos | `bemd_core/diff.blood`, `bemd_render/diff_panel.blood` |
| El plegado | `bemd_core/fold.blood`, `bemd_render/folds.blood`, `bemd_render/fold_ui.blood` |
| Buscar en la carpeta | `bemd_core/folder_search.blood`, `bemd_app/folder_search_io.blood`, `bemd_render/sidebar_search.blood` |
| Crear, renombrar o tirar | `bemd_app/file_ops.blood`, `bemd_render/file_menu.blood` (el menú de clic derecho) |
| La paleta `Ctrl+T` | `bemd_render/unified_palette.blood` |
| El menú `/` | `bemd_render/slash_menu.blood`. Cuándo se abre y cómo inserta, en `bemd_app/editor.blood` |
| El botón de copiar del código | `bemd_render/code_badge.blood` |
| Un color | `bemd_render/theme.blood`, el único sitio con colores. Cambia `DARK` y `LIGHT`, y pinta siempre con la `Palette` que recibes |
| Qué tema se usa y cuándo cambia | `Session.follow_theme` en `bemd_app/main.blood` y `bp_system_theme` en `bemd_app/c/bemd_platform.c` |
| Un tamaño o un margen | `bemd_render/style.blood` |
| Lo que hace una tecla o un clic | `bemd_app/editor.blood` |
| Un atajo | Además, la ayuda de `bemd_render/help.blood` y la tabla del `README.md` |
| `bemd show`, `bemd -` o los borradores | `parse_show`, `show` y `Session.draft` en `bemd_app/main.blood`. Pruébalo también con `./scripts/test_show.sh`, tras compilar |
| Guardar, abrir o vigilar el disco | `bemd_app/files.blood` |
| Una clave de `config.toml` | `bemd_app/config.blood` y la tabla del `README.md` |

## Invariantes

Un cambio que rompa uno de estos puntos no se acepta. Si tu tarea parece exigirlo, para y pregunta.

1. **Las dependencias van en un solo sentido:** `bemd_app` → `bemd_render` → `bemd_core` → `md` y `syntax`.
2. **`bemd_core` y `bemd_render` conservan `caps: []`.** Si necesitan algo de fuera, se lo piden a un servicio, como `Shaper` (medir texto) y `Painter` (pintar). La app lo cumple con Pango y Cairo; los tests, con versiones falsas.
3. **El C solo traduce.** Convierte llamadas y eventos. Toda decisión de edición vive en Blood, donde se puede probar.
4. **Cada estructura compartida con C tiene dos copias iguales.** Un `@repr(C)` en Blood y su espejo en `bemd_app/c/bemd_platform.h`. Cambia los dos lados y su `_Static_assert` en el mismo commit. El `_Static_assert` vigila el lado C: un campo cambiado solo en Blood compila y corrompe memoria.
5. **El archivo se conserva byte a byte.** Abrir y guardar sin editar lo deja idéntico: `\r\n`, espacios finales y último salto de línea incluidos. Guardar escribe un temporal, lo asegura en disco y lo renombra.
6. **En reposo, 0 % de CPU.** Sin efectos ni plazos pendientes, `Session.timeout_ms` devuelve `-1` y el bucle duerme en `SDL_WaitEvent`. Con `fx.is_active()`, despierta cada 16 ms. Todo efecto nuevo tiene que terminar solo.
7. **Una tecla recompone un bloque.** El trabajo por tecla no crece con el tamaño del documento.
8. **Editar pasa siempre por `Document.splice`,** y su `Change` llega a `View.apply`. Así pantalla, bloques e historial no se separan.

## Reglas de Blood 0.0.20

| Regla | Qué escribir |
|---|---|
| No existe `import` | El nombre completo: `bemd_core.Selection.at(0)`. El paquete se declara en `package.blood` |
| Un trozo de texto sin anotar puede copiar memoria | `let t: view str = s[a..b]` |
| Cortar en mitad de una letra UTF-8 aborta | Offsets en frontera de letra: `prev_boundary` y `next_boundary` |
| `v[i]` fuera de rango aborta | `v.get_view(i)` para mirar y `v.get_cloned(i)` para copiar; ambos devuelven `Option` |
| Una función anónima no se guarda en variables ni en campos | Pásala directamente como argumento: `xs.filter { x => x.ok }` |
| **Desbordar un entero aborta también en release** | Comprueba antes de restar dos `u64`. Usa `wrapping_add` solo si dar la vuelta es lo que buscas |
| Los parámetros se prestan | `mut` para modificar, `move` para ceder |
| Los efectos se declaran | `fn f() -> T needs { Servicio } fails { Error }` |

`blood guide` explica cada tema sin conexión: `blood guide testing`, `blood guide ffi`, `blood guide effects`.
`blood show --docs NOMBRE` enseña una función, y `blood map --sig bemd_core` las de un paquete.

## Trabajar

1. **Reproduce.** En un fallo, escribe primero el test que falla.
2. **Edita y prueba solo lo cercano:** `blood test bemd_core -k "texto del nombre"`.
3. **Mira el resultado** si cambia la pantalla: `./bemd --render-smoke /tmp/bemd.png archivo.md` guarda un fotograma sin abrir ventana. Con `--theme light`, en claro; con `--mode split`, en Doble.
4. **Pasa la puerta de calidad.**
5. **Actualiza los documentos** si cambió un atajo, una clave, una medida o un límite.

Los comentarios explican el porqué, y solo cuando no es obvio. Código, tests y documentos se escriben en español.

## Puerta de calidad

Obligatoria antes de cada commit:

```sh
blood check && blood lint && blood test \
  && blood build bemd_app.main -o ./bemd && ./bemd --bench
```

- **`blood check` y `blood lint` van uno detrás de otro.** A la vez, uno interrumpe al otro con `source was superseded`.
- **`blood lint` muestra líneas `advice`.** Son sugerencias. No añadas nuevas sin motivo.
- **`--bench` falla si la máquina está ocupada.** Mira la «referencia de CPU» de cada ronda: si sube, repite con los demás programas cerrados. Compara siempre con `main`, medido en la misma máquina y en el mismo momento.
- **Si algo no pasa, dilo,** con su salida. No subas los límites de `bemd_app/bench.blood` para que pase.

## Imágenes de referencia

`bemd_app/reference_tests.blood` compara cada elemento con su PNG de `bemd_app/reference/`.
Si falla, imprime cuántos píxeles cambian. Para guardar las imágenes nuevas:

```sh
BEMD_UPDATE_REFERENCE=1 blood test bemd_app
git diff --stat -- bemd_app/reference
```

| Situación | Qué hacer |
|---|---|
| Cambiaste el aspecto a propósito | Actualiza, abre cada PNG modificado y súbelos en el mismo commit |
| El test falla y no buscabas cambiar el aspecto | **No actualices.** Es una regresión: busca la causa |
| Cambian imágenes que no tienen que ver con tu cambio | **No actualices.** Tu cambio llega más lejos de lo que crees |
| Falla en tu máquina sin haber tocado nada | **No actualices.** Compara tus versiones de Pango, Cairo y las fuentes |

## Commits

`tipo(ámbito): resumen`, con los tipos de [`CONTRIBUTING.md`](CONTRIBUTING.md#commits). Un commit, un cambio.
No subas `./bemd`, `.blood/` ni archivos temporales.

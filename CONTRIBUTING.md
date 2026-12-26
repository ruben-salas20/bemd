# Contribuir a `bemd`

Gracias por querer mejorar `bemd`. Aquí está cómo prepararlo, qué se espera de un cambio y cómo enviarlo.

- **¿Un fallo o una idea?** Abre una [issue](https://github.com/ruben-salas20/bemd/issues/new/choose).
- **¿Un cambio grande?** Abre antes una issue. Así acordamos el diseño y no pierdes trabajo.
- **¿Un problema de seguridad o de pérdida de datos?** Sigue [`SECURITY.md`](SECURITY.md).

`bemd` deja fuera a propósito las pestañas, las fórmulas, Mermaid, exportar a PDF, el corrector y los complementos.

## Requisitos

| Qué | Versión o paquete en Arch Linux |
|---|---|
| Linux x86-64 | Se desarrolla en Wayland |
| [Blood](https://github.com/anomalyco/blood) | `0.0.20` exacta |
| Clang | 16 o posterior |
| SDL3, Pango, Cairo, librsvg, libjpeg y libwebp, con archivos de desarrollo | `sdl3`, `pango`, `cairo`, `librsvg`, `libjpeg-turbo`, `libwebp` |
| Noto Serif y Noto Serif Display | `noto-fonts` |
| Adwaita Sans | `adwaita-fonts` |
| JetBrainsMono Nerd Font | `ttf-jetbrains-mono-nerd` |

Las fuentes importan: sin ellas, el sistema usa otras y fallan las pruebas de imagen.

`bemd_app/package.blood` busca las cabeceras en las rutas de Arch. En otra distribución quizá tengas que ajustar `include_dirs` o `c_flags`.

## Primeros pasos

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood build bemd_app.main -o ./bemd
./bemd README.md
```

Compilar necesita espacio temporal. Si `/tmp` está lleno, define `TMPDIR` en otro disco.

## Flujo de trabajo

1. Crea una rama desde `main`: `git switch -c fix/nombre-corto`.
2. Escribe el test que falla y después el cambio.
3. Prueba solo lo cercano mientras editas: `blood test bemd_core -k "texto del nombre"`.
4. Pasa la puerta de calidad.
5. Abre el pull request.

```sh
blood check && blood lint && blood test \
  && blood build bemd_app.main -o ./bemd && ./bemd --bench
```

`blood lint` muestra sugerencias (`advice`) que ya existían. Tu cambio no debe añadir otras sin motivo.

## Código

Las reglas que no se pueden romper están en [`AGENTS.md`](AGENTS.md#invariantes), y sirven igual para personas. En resumen:

- `bemd_app` depende de `bemd_render`, y este de `bemd_core`. Nunca al revés.
- `bemd_core` y `bemd_render` no tocan el sistema: `caps: []`.
- El C solo traduce entre Blood y las bibliotecas nativas.
- El archivo de la persona se conserva byte a byte.
- En reposo no se dibuja nada.

El código, los comentarios y los documentos se escriben en español. Un comentario explica el porqué, y solo cuando no es obvio.

## Pruebas

Cada cambio de comportamiento lleva su prueba. Elige el tipo que encaje:

| Tipo | Cuándo usarla | Ejemplo |
|---|---|---|
| **Oráculo:** compara con otra implementación de confianza | Una versión rápida de algo que también se puede hacer entero | «analizar por ventana equivale a analizar todo» |
| **Con semilla:** ediciones al azar que se pueden repetir | Búfer, bloques, historial, alturas | Un test que recibe `seed: u64` |
| **Sin memoria:** `@budget(max_heap_allocs: 0)` | Código que corre en cada tecla o fotograma | «teclear en el búfer no pide memoria» |
| **De imagen:** compara con un PNG guardado | Cambios de aspecto | `bemd_app/reference_tests.blood` |
| **De rendimiento:** `./bemd --bench` | Edición, composición, pintado y scroll | – |

Para buscar fallos con más semillas:

```sh
blood test bemd_core -k "analizar por ventana" --seeds 0:500
```

Si aparece un fallo, deja en el pull request la semilla que lo repite.

### Imágenes de referencia

Actualízalas solo si querías cambiar el aspecto:

```sh
BEMD_UPDATE_REFERENCE=1 blood test bemd_app
```

Abre cada PNG modificado antes de subirlo. Si cambió alguno que no esperabas, es una regresión. [`AGENTS.md`](AGENTS.md#imágenes-de-referencia) explica cada caso.

### Límites de rendimiento

`./bemd --bench` termina con error si se incumple alguno:

| Medida | Límite |
|---|---|
| Mediana por tecla | Menos de 0.25 ms |
| Percentil 99 por tecla (99 de cada 100 tardan menos) | Menos de 0.60 ms |
| Percentil 99 al desplazarse por 1.46 MB | Menos de 1 ms |
| Fotogramas dibujados en reposo | Ninguno |

Cierra los programas pesados antes de medir. Si dudas de una cifra, mide también `main` en ese momento y compara.

## Commits

`tipo(ámbito): resumen`. El ámbito es opcional.

| Tipo | Para qué |
|---|---|
| `feat` | Algo nuevo para quien usa `bemd` |
| `fix` | Corregir un fallo |
| `perf` | Hacerlo más rápido o ligero, con las cifras de antes y después |
| `docs` | Solo documentación |
| `test` | Solo pruebas |
| `refactor` | Reordenar código sin cambiar lo que hace |

Ejemplo: `fix(tablas): conserva la alineación al quitar una columna`.

## Antes de abrir el pull request

- [ ] La puerta de calidad pasa entera, o explicas qué no pasa y por qué.
- [ ] El comportamiento nuevo tiene su prueba.
- [ ] Si cambia la pantalla, adjuntas capturas de antes y después.
- [ ] Si cambia un atajo, están al día la ayuda (`F1`) y el `README.md`.
- [ ] Si cambia una medida o una decisión, está al día `docs/DESIGN.md`.
- [ ] El pull request trata de una sola cosa.

Al contribuir aceptas que tu código se publique con la [licencia MIT](LICENSE).

## Qué cambia y por qué

<!-- Lo importante primero. Enlaza la issue: «Closes #12». -->

## Cómo se comprobó

- [ ] `blood check`
- [ ] `blood lint`, sin sugerencias nuevas
- [ ] `blood test`
- [ ] `blood build bemd_app.main -o ./bemd`
- [ ] `./bemd --bench`

<!-- Si tocas edición, composición, pintado o scroll, pega las «Puertas obligatorias» de antes y después. -->

## Aspecto

- [ ] No cambia, o adjunto capturas de antes y después.
- [ ] Si actualicé `bemd_app/reference/`, abrí cada PNG y todos los cambios son intencionados.

## Repaso

- [ ] El comportamiento nuevo tiene su prueba.
- [ ] `bemd_core` y `bemd_render` siguen con `caps: []`, y el C solo traduce.
- [ ] Si cambié una estructura `@repr(C)`, cambié su espejo en C y su `_Static_assert`.
- [ ] Están al día el `README.md`, la ayuda (`F1`) y `docs/DESIGN.md`, si les afecta.

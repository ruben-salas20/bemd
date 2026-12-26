#!/usr/bin/env bash
# Prueba `bemd show` con el programa ya compilado: tuberías, códigos de salida, segundo plano y texto de vuelta.
# Los tests de Blood no llegan aquí: hacen falta un proceso y una entrada estándar de verdad. No enseña ninguna ventana.
set -uo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."

bemd="$PWD/${1:-bemd}"
[[ -x $bemd ]] || { echo "test_show.sh: falta $bemd; compílalo antes" >&2; exit 2; }
work=$(mktemp -d)
pids=()
cleanup() {
    for pid in "${pids[@]}"; do kill -KILL "$pid" 2>/dev/null; done
    rm -rf -- "$work"
}
trap cleanup EXIT

export SDL_VIDEO_DRIVER=offscreen XDG_STATE_HOME="$work/state" XDG_CONFIG_HOME="$work/config"
state="$XDG_STATE_HOME/bemd/state.toml"
mkdir -p "$XDG_STATE_HOME/bemd"
printf 'last_file = "/tmp/otro.md"\nfont_size = 20.0\n' >"$state"
cp "$state" "$work/state.before"

failed=0
check() { if [[ $2 == "$3" ]]; then echo "bien  $1"; else echo "MAL   $1: esperaba «$2», salió «$3»"; failed=1; fi; }

# Cuando el proceso `$1` atiende la ventana, SIGTERM equivale a cerrarla.
close_window() {
    local signals
    for _ in $(seq 200); do
        signals=$(awk '/^SigCgt/ {print $2}' "/proc/$1/status" 2>/dev/null) || return 1
        if [[ -n $signals ]] && (( 0x$signals & 0x4000 )); then break; fi
        sleep 0.05
    done
    sleep 0.3
    kill -TERM "$1"
}

# Los errores de uso y de texto salen antes de abrir nada.
"$bemd" show --help >"$work/out" 2>&1; check "--help termina bien" 0 $?
grep -q 'bemd show' "$work/out"; check "--help explica show" 0 $?
printf '\xff\xfe' | "$bemd" show 2>"$work/err"; check "rechaza lo que no es UTF-8" 1 $?
grep -q 'UTF-8' "$work/err"; check "y dice por qué" 0 $?
head -c 17000000 /dev/zero | tr '\0' a | "$bemd" show 2>/dev/null; check "rechaza más de 16 MB" 1 $?
"$bemd" show --nada 2>/dev/null; check "rechaza una opción desconocida" 2 $?
if command -v script >/dev/null; then
    script -qec "'$bemd' show" /dev/null </dev/null >"$work/err"; check "en un terminal sin texto, falla" 1 $?
    grep -q 'heredoc' "$work/err"; check "y explica cómo pasarlo" 0 $?
fi

# --stdout devuelve el mismo texto, byte a byte. Más de 64 KB obliga a leer por trozos.
{ printf '# Título\r\n\r\nniño  \r\n'; for i in $(seq 9000); do echo "Línea $i"; done; printf 'sin salto final'; } >"$work/in.md"
"$bemd" show --stdout <"$work/in.md" >"$work/out.md" & pids+=($!); round=$!
printf -- '- uno\n' >"$work/stdin"
"$bemd" show --stdout -t Prueba --read -- '- texto' >"$work/arg.md" & pids+=($!); arg=$!
"$bemd" - <"$work/stdin" >"$work/dash.out" & pids+=($!); dash=$!
for pid in $round $arg $dash; do close_window "$pid"; done
wait "$round"; check "--stdout termina bien" 0 $?
cmp -s "$work/in.md" "$work/out.md"; check "--stdout devuelve los mismos bytes" 0 $?
wait "$arg"; check "el texto puede ir como argumento" "- texto" "$(cat "$work/arg.md")"
wait "$dash"; check "bemd - espera al cierre" 0 $?
check "bemd - no escribe nada" "" "$(cat "$work/dash.out")"

# Sin --wait vuelve enseguida, suelta la tubería de quien llama y la ventana sigue en otra sesión.
mark="segundo-plano-$$"
seen=$(printf '# Uno\n' | timeout 5 "$bemd" show -t "$mark" 2>&1); check "show vuelve sin esperar" 0 $?
check "show no escribe nada" "" "$seen"
child=$(pgrep -f -- "show -t $mark" | head -n1)
[[ -n $child ]]; check "la ventana sigue abierta" 0 $?
if [[ -n $child ]]; then
    pids+=("$child")
    check "en su propia sesión" "$child" "$(ps -o sid= -p "$child" | tr -d ' ')"
    check "sin la salida de quien llamó" /dev/null "$(readlink "/proc/$child/fd/1")"
    close_window "$child"
    for _ in $(seq 100); do kill -0 "$child" 2>/dev/null || break; sleep 0.05; done
    kill -0 "$child" 2>/dev/null; check "y se cierra" 1 $?
fi

# Sin sesión gráfica, la ventana no se abre y quien llamó se entera. Con los controladores de una sesión fijados,
# SDL no prueba a pintar directamente sobre la tarjeta gráfica.
mark="sin-pantalla-$$"
env -u WAYLAND_DISPLAY -u DISPLAY -u XDG_RUNTIME_DIR SDL_VIDEO_DRIVER=wayland,x11 \
    timeout 10 "$bemd" show -t "$mark" "# hola" >"$work/out" 2>"$work/err"
check "sin sesión gráfica, falla" 1 $?
grep -q 'no pude abrir la ventana' "$work/err"; check "y dice por qué en stderr" 0 $?
check "sin escribir en la salida" "" "$(cat "$work/out")"
pgrep -f -- "show -t $mark" >/dev/null; check "y no deja ningún proceso" 1 $?

cmp -s "$state" "$work/state.before"; check "state.toml sigue igual" 0 $?
exit $failed

#!/usr/bin/env bash
# Instala bemd en ~/.local, sin sudo.
set -euo pipefail

usage() {
    cat <<'USAGE'
Uso: ./scripts/install.sh [--build] [--set-default]

  --build         compila aunque ya exista ./bemd
  --set-default   abre los archivos Markdown con bemd
  -h, --help      muestra esta ayuda
USAGE
}

build=false
set_default=false
for arg in "$@"; do
    case "$arg" in
        --build) build=true ;;
        --set-default) set_default=true ;;
        -h | --help) usage; exit 0 ;;
        *) printf 'install.sh: no entiendo «%s»\n\n' "$arg" >&2; usage >&2; exit 2 ;;
    esac
done

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."

bin_dir="$HOME/.local/bin"
apps_dir="$HOME/.local/share/applications"
icon_theme="$HOME/.local/share/icons/hicolor"

if $build || [[ ! -x ./bemd ]]; then
    PATH="$HOME/.blood/bin:$PATH"
    if ! command -v blood >/dev/null; then
        echo "install.sh: no encuentro blood. Instálalo o añádelo al PATH." >&2
        exit 1
    fi
    echo "Compilando bemd…"
    blood build bemd_app.main -o ./bemd
else
    echo "Uso el ./bemd que ya existe. Para compilarlo de nuevo: --build"
fi

install -Dm755 ./bemd "$bin_dir/bemd"
install -Dm644 assets/bemd.svg "$icon_theme/scalable/apps/bemd.svg"
install -Dm644 assets/bemd.desktop "$apps_dir/bemd.desktop"
# GTK no usa su caché de iconos si la carpeta del tema es más reciente.
touch "$icon_theme"

if command -v update-desktop-database >/dev/null; then
    update-desktop-database "$apps_dir"
fi

if $set_default; then
    if ! command -v xdg-mime >/dev/null; then
        echo "install.sh: bemd quedó instalado, pero falta xdg-mime para asociar los archivos Markdown." >&2
        exit 1
    fi
    # Sin esta carpeta, xdg-mime no guarda nada y aun así termina sin error.
    mkdir -p "${XDG_CONFIG_HOME:-$HOME/.config}"
    xdg-mime default bemd.desktop text/markdown
    if [[ "$(xdg-mime query default text/markdown)" != bemd.desktop ]]; then
        echo "install.sh: bemd quedó instalado, pero no pude asociarlo con los archivos Markdown." >&2
        exit 1
    fi
    echo "Los archivos Markdown se abren con bemd."
fi

echo "bemd quedó instalado en $bin_dir/bemd"
case ":$PATH:" in
    *":$bin_dir:"*) ;;
    *) echo "Aviso: $bin_dir no está en el PATH. Añádelo para que el lanzador encuentre bemd." >&2 ;;
esac

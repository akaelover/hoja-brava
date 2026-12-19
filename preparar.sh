#!/usr/bin/env bash
# Descarga NESRecomp y recomp-ui en las versiones probadas y aplica los parches.
set -euo pipefail
cd "$(dirname "$0")"

traer() { # carpeta url versión
    if [[ -e $1 ]]; then
        echo "La carpeta $1 ya existe. Bórrala tú si quieres empezar de cero." >&2
        exit 1
    fi
    git clone "$2" "$1"
    git -C "$1" checkout --quiet "$3"
    git -C "$1" submodule update --init --recursive
}

traer nesrecomp https://github.com/mstan/nesrecomp.git c254e7e455b6937635afc0dc90866f6c28247891
traer recomp-ui https://github.com/mstan/recomp-ui.git 78206efd99cda2f9e1345377c4e5421dfdc61906

git -C nesrecomp apply ../patches/nesrecomp.patch
git -C recomp-ui apply ../patches/recomp-ui.patch
git -C recomp-ui apply ../patches/recomp-ui-sin-logos.patch

echo "Listo. Copia tu juego como mario3.nes y compila (mira el README)."

#!/bin/sh
# Собирает строго изолированный Snap из проверенного DEB для Ubuntu amd64.
# Требуются snapd, dpkg и значок из каталога play дистрибутива.
set -eu
deb=$(realpath "$1")
icon=$(realpath "$2")
test "$(dpkg-deb -f "$deb" Architecture)" = amd64
test "$(dpkg-deb -f "$deb" Package)" = minesweeper-3d-shoal
version=$(dpkg-deb -f "$deb" Version)
src=$(dirname "$(realpath "$0")")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
dpkg-deb -x "$deb" "$work/deb"
root=$work/root
mkdir -p "$root/bin" "$root/meta/gui" "$root/gnome-platform" "$root/gpu-2404" "$root/data-dir"
mv "$work/deb/opt/SHOAL" "$root/app"
test -x "$root/app/Shoal/Binaries/Linux/Shoal-Linux-Shipping"
test -x "$root/app/Shoal.sh"
chmod -R u-s,g-s "$root/app"
install -m755 "$src/start" "$root/bin/start"
install -m644 "$icon" "$root/meta/gui/icon.png"
sed "s/@VERSION@/$version/g" "$src/snap.yaml.in" > "$root/meta/snap.yaml"
cat > "$root/meta/gui/minesweeper-3d-shoal.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Minesweeper 3D: SHOAL
Name[ru]=Сапёр 3D: SHOAL
Name[kk]=Сапер 3D: SHOAL
Exec=minesweeper-3d-shoal
Icon=${SNAP}/meta/gui/icon.png
Categories=Game;LogicGame;
Terminal=false
DESKTOP
snap pack --compression=xz "$root" .

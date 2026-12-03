# Compilation de GIMX

## Linux — Ubuntu 26.04

Le workflow GitHub Actions installe les dépendances des dépôts Ubuntu 26.04, récupère tous les sous-modules et compile le projet complet. Pour reproduire cette compilation :

```sh
sudo apt-get update
sudo apt-get install --yes \
  build-essential pkg-config git gettext \
  libwxgtk3.2-dev libgtk-3-dev libsdl2-dev libxml2-dev libusb-1.0-0-dev \
  libbluetooth-dev libncurses-dev libmhash-dev \
  libcurl4-openssl-dev libxi-dev libx11-dev xterm xdg-utils
make -j$(nproc)
```
Installation :

```sh
sudo make install
```
Les interfaces doivent pouvoir lire les périphériques d’entrée. Si GIMX affiche une erreur d’accès, vérifiez les exécutables installés et les périphériques présents :

```sh
cat /etc/linuxmint/info
command -v gimx sixaddr bdaddr hcirevision gimx-config gimx-fpsconfig gimx-launcher
```
Les commandes ci-dessous créent la règle udev et donnent au groupe `input` l’accès aux périphériques. Le bit setgid permet aux outils GIMX concernés d’utiliser ce groupe pendant leur exécution. Cet accès porte sur les entrées système accessibles au groupe `input`.

```sh
sudo groupadd --force input
printf '%s\n' 'KERNEL=="event*", NAME="input/%k", MODE="0660", GROUP="input"' | sudo tee /etc/udev/rules.d/99-gimx-input.rules
printf '%s\n' 'KERNEL=="js*", NAME="input/%k", MODE="0660", GROUP="input"' | sudo tee -a /etc/udev/rules.d/99-gimx-input.rules
sudo udevadm control --reload-rules
sudo udevadm trigger --subsystem-match=input
sudo chgrp input /usr/bin/gimx-config /usr/bin/gimx-fpsconfig /usr/bin/gimx-launcher
sudo chmod g+s /usr/bin/gimx-config /usr/bin/gimx-fpsconfig /usr/bin/gimx-launcher
```

Fermez puis relancez les applications après le rechargement udev. Vérifiez les chemins si GIMX est installé ailleurs que dans `/usr/bin`. Si la capture reste bloquée, essayez « Événements de fenêtre » dans le menu « Avancé » de l’application.

Les interfaces Linux utilisent GTK 3 pour harmoniser les menus avec le thème clair/sombre GIMX.

Après une modification d’en-tête, exécuter `make clean` avant de reconstruire : les Makefiles historiques ne suivent pas toujours les dépendances entre en-têtes et objets.

## Windows — MSYS2 UCRT64

Utiliser le terminal UCRT64 et installer les outils et bibliothèques :

```sh
pacman -Syu
pacman -S --needed base-devel git mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-wxwidgets3.2-msw mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-libxml2 mingw-w64-ucrt-x86_64-libusb mingw-w64-ucrt-x86_64-curl mingw-w64-ucrt-x86_64-ncurses mingw-w64-ucrt-x86_64-gettext mingw-w64-ucrt-x86_64-pkgconf
git submodule update --init --recursive
make clean
make -j$(nproc)
```

La recette du launcher choisit le wxWidgets 3.3.4 local (`Dependencies/wxWidgets-3.3.4`) s’il est présent; sinon elle utilise le `wx-config` de l’environnement, généralement wxWidgets 3.2 dans UCRT64. Les autres interfaces gardent leur configuration wxWidgets habituelle. La CI GitHub compile l’application complète sans générer d’installateur.

## Tests logiciels Force Feedback

```sh
make -C core/test/haptic test
```

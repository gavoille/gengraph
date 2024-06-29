# GenGraph: make installation packages

Please do not modify directly files in this folder, make copies.

## Arch Linux’s Pacman

Put the tag of the version you want to use in the `pkgver` variable of the
PKGBUILD file, e.g.:
```
pkgver=v6.0
```

Then go to the folder of the PKGBUILD with a terminal and run:
```
makepkg -g
```
Use the result to replace the `sha256sums` array of the PKGBUILD, e.g.:
```
sha256sums=('9589585bd48bfe894db6b6a55909b99a130687b025a97627891989f86654c1ef')
```

Then your PKGBUILD is ready to be uploaded.

To test it:
```
makepkg
sudo pacman -U gengraph-v6.0-1-x86_64.pkg.tar.zst
gengraph
```

<h1 align="center">eZeus</h1>

eZeus is an open-source implementation of Zeus: Master of Olympus game

[Watch trailers](https://www.youtube.com/@eZeus-e)

Please note that eZeus is not an exact copy of the original game. There are some minor differences, most of which are accidental, as well as optional additional features (such as a new walker implementation and the ability to build two cities at once). eZeus supports the original game’s adventures, and the overall experience should be similar to the original.

## How To Play

To play eZeus you will need original game files (Zeus: Master of Olympus base game and Poseidon expansion).

Currently only English and Polish versions are supported due to font glyphs limitations.

Only windows binaries are provided. If you want to play on Linux you have to build eZeus yourself.

[You can download eZeus from GitHub](https://github.com/MaurycyLiebner/eZeus/releases)

## How To Build on macOS

You need these dependencies for x86 and ARM Builds: 
```
softwareupdate --install-rosetta
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
arch -x86_64 /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
brew install sdl2 sdl2_mixer sdl2_image sdl2_ttf git qt make dylibbundler fluid-synth
arch -x86_64 /usr/local/bin/brew install sdl2 sdl2_mixer sdl2_image sdl2_ttf git qt make dylibbundler fluid-synth
```
Clone the eZeus repository:
```
git clone --recurse-submodules https://github.com/MaurycyLiebner/eZeus
```
Than simply execute compile_apple.sh script. All is done automatic. At the End you should have 2 new folders. build_arm and build_x86. Follow the instructions at the end of the script.

Or you could DL ready to go Binaries straight forward here:
https://github.com/MacThings/eZeus/releases/tag/Zeus-Binaries

## How To Build on Linux

On Debian or Ubuntu, install the build dependencies.

```sh
sudo apt install git g++ make qmake6 libnoise-dev \
  libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev libsdl2-mixer-dev
```

Clone the repository, generate a Makefile with qmake, and build the game.

```sh
git clone --recurse-submodules https://github.com/MaurycyLiebner/eZeus
cd eZeus
mkdir -p build
(cd build && qmake6 ../eZeus.pro)
make -C build -j4
```

If `qmake6` is unavailable, use the path to your Qt 6 `qmake` executable.
For a custom libnoise installation, replace the qmake command above with this
one. Set `INCLUDEPATH` to the parent directory of `libnoise/`.

```sh
(cd build && qmake6 ../eZeus.pro \
  'INCLUDEPATH+=/path/to/include' 'LIBS+=-L/path/to/lib')
```

The executable is `build/eZeus`. Set up the game files as described in
[How To Play](#how-to-play) and the release description, then copy the executable
to `Zeus and Poseidon/eZeus/Bin` and run it from there.

## Authors

**Maurycy Liebner** - 2021 - 2025 - [MaurycyLiebner](https://github.com/MaurycyLiebner)

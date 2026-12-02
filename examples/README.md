# Examples

Programs built with x80cc, with their sources. Each folder has its own README
with the machines, how to build and the keys. Ready images for every machine
are on the website: https://x80cc.zx-pk.com/en/examples/

| Example | What it is | Machines |
|---|---|---|
| [hello](hello/) | The first program: `printf` in a loop and `puts` | any |
| [tetris](tetris/) | Colour Tetris, one C file for every machine | 16 |
| [jpeg](jpeg/) | JPEG viewer: picojpeg decoding on the 8080 | Specialist, MSX, Master System |
| [almazy](almazy/) | Almazy, a game in the spirit of Boulder Dash | 16 |
| [zoo](zoo/) | Zoo, a 1990 game for the Specialist translated into C | 9 |
| [sokoban](sokoban/) | Sokoban from bravegnu/sokoban, compiled with x80cc | 17 |
| [own-machine](own-machine/) | A machine x80cc does not know: `--target=bin`, BIOS calls and a cartridge, shown on the MSX | any |

You need x80cc 0.11.0 or newer and sjasmplus 1.24.0 or newer (in `bin` beside
`x80cc`). Download x80cc from the
[releases](https://github.com/CityAceE/x80cc/releases) or the website.

The terms of use of x80cc are in [TERMS.md](../TERMS.md). The examples are
here to read, build and learn from; the authors of each are named in its README.

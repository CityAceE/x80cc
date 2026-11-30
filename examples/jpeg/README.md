# JPEG viewer

Decodes a baseline JPEG on the 8080 and draws it block by block on the
Specialist's colour screen.

The decoder is [picojpeg](https://github.com/richgel999/picojpeg) by Rich
Geldreich (public domain): `picojpeg.c` and `picojpeg.h` as they are, with no
changes. It was written for 8-bit microcontrollers: it hands the picture over
one block (8x8 to 16x16 pixels) at a time and needs only a few kilobytes of
memory. `view.c`, the output to the screen, is ours.

## Build

```
x80cc --target=specialist -O2 -o view.rks view.c picojpeg.c
```

or `build.bat`, with `x80cc` on the PATH or named in the `X80CC` variable.
Load `view.rks` into the Specialist and run it from 0000h (in Emu80: File -
Load and run).

## Your own picture

Save a baseline (not progressive) JPEG, greyscale or colour, as `picture.jpg`
and build again: `picture.h` puts it into the program with the C23 `#embed`
directive, no script needed. A picture larger than the screen (384x256) is
shown reduced. It must fit the machine's memory with the viewer: a few
kilobytes are fine, 20 KB is too much.

## Colour and speed

The screen is 384x256, eight pixels to a byte, and a byte has one colour of
eight on black. So each 8 pixels of a row get one colour - white if they are
nearly grey, otherwise those of red, green and blue that are brighter than the
middle - and which of the eight are lit is decided by a 4x4 ordered dither.

On a 2 MHz machine a 384x256 picture takes 3.5-6 minutes, 160x120 about a
minute; the image appears block by block. Most of the time goes to decoding:
the inverse cosine transform with `long` multiplications, YCbCr to RGB, and
Huffman codes read bit by bit.

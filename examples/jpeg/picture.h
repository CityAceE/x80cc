/* picture.h -- the JPEG the viewer shows, put in by C23 #embed.
 *
 * Any baseline (not progressive) JPEG will do, greyscale or colour, with any of the usual chroma
 * subsamplings: save it as picture.jpg beside this file, or change the name below. A picture
 * larger than the screen (384x256) is shown reduced. It must fit the machine's memory together
 * with the viewer: a few kilobytes are fine, 20 KB is too much.
 */
static const unsigned char picture[] = {
#embed "picture.jpg"
};

#pragma once
#include "fits_reader.h"

namespace fits {

// Débayérisation « superpixel » : chaque bloc 2x2 donne un pixel RGB.
// Entrée : mosaïque (channels == 1, bayer == true). Sortie : image 3 plans (w/2 x h/2).
Image debayerSuperpixel(const Image& mosaic);

} // namespace fits

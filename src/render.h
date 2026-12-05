#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "fits_reader.h"

namespace fits {

// Vignette 32 bits BGRA, lignes de haut en bas.
struct Bitmap {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> bgra;
};

// Pipeline complet : lecture décimée -> débayérisation -> réduction -> étirement -> BGRA.
// Le plus grand côté de la vignette vaut au plus maxSize.
bool renderThumbnail(ByteSource& src, int maxSize, Bitmap& out, std::string* err);

} // namespace fits

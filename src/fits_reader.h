#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace fits {

// Source d'octets à accès aléatoire (fichier, IStream...).
struct ByteSource {
    virtual ~ByteSource() = default;
    // Lit exactement n octets à partir de offset. Retourne false si impossible.
    virtual bool read(uint64_t offset, void* buf, size_t n) = 0;
};

struct Header {
    int bitpix = 0;
    int naxis = 0;
    int64_t naxes[3] = {0, 0, 0};
    double bzero = 0.0;
    double bscale = 1.0;
    std::string bayerpat;   // "RGGB", "BGGR", "GRBG", "GBRG" ou vide
    int xbayroff = 0;
    int ybayroff = 0;
    bool topDown = false;   // ROWORDER = 'TOP-DOWN'
    uint64_t dataOffset = 0;
};

// Image décimée en float, plans séparés : data[c*w*h + y*w + x].
// Les lignes sont dans l'ordre du fichier (ligne 0 = première ligne du fichier).
struct Image {
    int width = 0;
    int height = 0;
    int channels = 0;       // 1 ou 3
    bool bayer = false;     // mosaïque CFA (channels == 1)
    std::string bayerpat;
    int xbayroff = 0;
    int ybayroff = 0;
    bool topDown = false;
    std::vector<float> data;
};

// Trouve le premier HDU contenant une image 2D/3D.
bool findImageHeader(ByteSource& src, Header& out, std::string* err);

// Lit l'image en la sous-échantillonnant pour obtenir environ 2*targetSize
// pixels sur le plus grand côté (ne lit que les lignes nécessaires).
bool readImage(ByteSource& src, int targetSize, Image& out, std::string* err);

} // namespace fits

#include "render.h"

#include <algorithm>
#include <cmath>

#include "debayer.h"
#include "stretch.h"

namespace fits {
namespace {

// Réduction par moyenne de zone (ignore les NaN).
std::vector<float> resizeArea(const float* in, int w, int h, int nw, int nh) {
    std::vector<float> out(size_t(nw) * nh);
    for (int oy = 0; oy < nh; ++oy) {
        int y0 = int(int64_t(oy) * h / nh);
        int y1 = std::max(y0 + 1, int(int64_t(oy + 1) * h / nh));
        for (int ox = 0; ox < nw; ++ox) {
            int x0 = int(int64_t(ox) * w / nw);
            int x1 = std::max(x0 + 1, int(int64_t(ox + 1) * w / nw));
            double sum = 0;
            int cnt = 0;
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x) {
                    float v = in[size_t(y) * w + x];
                    if (std::isfinite(v)) { sum += v; ++cnt; }
                }
            out[size_t(oy) * nw + ox] = cnt ? float(sum / cnt) : NAN;
        }
    }
    return out;
}

} // namespace

bool renderThumbnail(ByteSource& src, int maxSize, Bitmap& out, std::string* err) {
    maxSize = std::max(maxSize, 1);
    Image img;
    if (!readImage(src, maxSize, img, err)) return false;
    if (img.bayer) {
        img = debayerSuperpixel(img);
        if (img.width == 0 || img.height == 0) {
            if (err) *err = "image trop petite";
            return false;
        }
    }

    const int w = img.width, h = img.height;
    const double scale = std::min(1.0, double(maxSize) / std::max(w, h));
    const int nw = std::max(1, int(std::lround(w * scale)));
    const int nh = std::max(1, int(std::lround(h * scale)));
    const size_t n = size_t(nw) * nh;

    std::vector<uint8_t> planes[3];
    for (int c = 0; c < img.channels; ++c) {
        const float* p = img.data.data() + size_t(c) * w * h;
        std::vector<float> small = (nw == w && nh == h) ? std::vector<float>(p, p + size_t(w) * h)
                                                        : resizeArea(p, w, h, nw, nh);
        planes[c].resize(n);
        autoStretch(small.data(), n, planes[c].data());
    }
    if (img.channels == 1) planes[1] = planes[2] = planes[0];

    // L'origine FITS est en bas à gauche : on retourne verticalement,
    // sauf si le fichier déclare ROWORDER = 'TOP-DOWN'.
    out.width = nw;
    out.height = nh;
    out.bgra.resize(n * 4);
    for (int y = 0; y < nh; ++y) {
        const int sy = img.topDown ? y : nh - 1 - y;
        for (int x = 0; x < nw; ++x) {
            const size_t s = size_t(sy) * nw + x;
            uint8_t* d = &out.bgra[(size_t(y) * nw + x) * 4];
            d[0] = planes[2][s];
            d[1] = planes[1][s];
            d[2] = planes[0][s];
            d[3] = 255;
        }
    }
    return true;
}

} // namespace fits

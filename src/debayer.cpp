#include "debayer.h"

namespace fits {

Image debayerSuperpixel(const Image& in) {
    Image out;
    out.width = in.width / 2;
    out.height = in.height / 2;
    out.channels = 3;
    out.topDown = in.topDown;
    const size_t n = size_t(out.width) * out.height;
    out.data.assign(n * 3, 0.0f);
    if (n == 0) return out;

    // Couleur (0=R, 1=G, 2=B) de chaque position du bloc 2x2, décalages appliqués.
    int color[2][2];
    for (int dy = 0; dy < 2; ++dy)
        for (int dx = 0; dx < 2; ++dx) {
            char ch = in.bayerpat[((dy + in.ybayroff) & 1) * 2 + ((dx + in.xbayroff) & 1)];
            color[dy][dx] = ch == 'R' ? 0 : ch == 'G' ? 1 : 2;
        }

    float* planes[3] = {out.data.data(), out.data.data() + n, out.data.data() + 2 * n};
    for (int y = 0; y < out.height; ++y) {
        for (int x = 0; x < out.width; ++x) {
            float sum[3] = {0, 0, 0};
            int cnt[3] = {0, 0, 0};
            for (int dy = 0; dy < 2; ++dy)
                for (int dx = 0; dx < 2; ++dx) {
                    int c = color[dy][dx];
                    sum[c] += in.data[size_t(2 * y + dy) * in.width + (2 * x + dx)];
                    ++cnt[c];
                }
            size_t o = size_t(y) * out.width + x;
            for (int c = 0; c < 3; ++c) planes[c][o] = cnt[c] ? sum[c] / cnt[c] : 0.0f;
        }
    }
    return out;
}

} // namespace fits

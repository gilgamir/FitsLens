#pragma once
#include <cstddef>
#include <cstdint>

namespace fits {

// Auto-étirement de type STF (PixInsight) : médiane + MAD, écrêtage des ombres
// et fonction de transfert des tons moyens pour amener le fond à ~25 %.
// Les valeurs non finies (NaN/Inf) donnent 0.
void autoStretch(const float* in, size_t n, uint8_t* out);

} // namespace fits

#pragma once

#include <cstdint>
#include <vector>

// Codifica una imagen RGB de 8 bits como PNG sin comprimir (bloques "stored"),
// así no hace falta zlib.
std::vector<std::uint8_t> encode_png(const std::vector<std::uint8_t>& rgb, int width, int height);

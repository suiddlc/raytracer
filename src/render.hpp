#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "scene.hpp"

struct Options {
    int width = 960;
    int height = 540;
    int samples = 100;
    int depth = 30;      // rebotes máximos
    int threads = 0;     // 0 = todos los núcleos
    std::uint64_t seed = 1;
};

// Devuelve los píxeles RGB de 8 bits, fila a fila desde arriba.
// El resultado no depende del número de hilos.
// progress(filas_hechas) se llama desde los hilos, de uno en uno.
std::vector<std::uint8_t> render(const Scene& scene, const Options& opt,
                                 const std::function<void(int)>& progress = {});

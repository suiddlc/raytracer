#include <charconv>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <system_error>

#include "png.hpp"
#include "render.hpp"
#include "scene.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {

constexpr const char* usage =
    "uso: raytracer ESCENA [opciones]\n"
    "\n"
    "  -o ARCHIVO     imagen de salida (render.png)\n"
    "  --ancho N      ancho en píxeles (960)\n"
    "  --alto N       alto en píxeles (540)\n"
    "  --muestras N   rayos por píxel (100)\n"
    "  --rebotes N    rebotes máximos (30)\n"
    "  --hilos N      hilos a usar (todos)\n"
    "  --semilla N    semilla del ruido (1)\n"
    "  -h, --help     esta ayuda\n";

long long integer(const std::string& option, const std::string& text, long long min, long long max) {
    long long v = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), v);
    if (error != std::errc{} || end != text.data() + text.size() || v < min || v > max) {
        throw std::runtime_error(option + " espera un entero entre " + std::to_string(min) + " y " +
                                 std::to_string(max) + ", no '" + text + "'");
    }
    return v;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {
        Options opt;
        std::string input;
        std::string output = "render.png";

        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            const auto value = [&]() -> std::string {
                if (i + 1 >= argc) throw std::runtime_error("falta el valor de " + arg);
                return argv[++i];
            };
            const auto number = [&](long long min, long long max) {
                return integer(arg, value(), min, max);
            };

            if (arg == "-h" || arg == "--help") {
                std::cout << usage;
                return 0;
            } else if (arg == "-o") {
                output = value();
            } else if (arg == "--ancho") {
                opt.width = static_cast<int>(number(1, 8192));
            } else if (arg == "--alto") {
                opt.height = static_cast<int>(number(1, 8192));
            } else if (arg == "--muestras") {
                opt.samples = static_cast<int>(number(1, 100000));
            } else if (arg == "--rebotes") {
                opt.depth = static_cast<int>(number(1, 1000));
            } else if (arg == "--hilos") {
                opt.threads = static_cast<int>(number(1, 512));
            } else if (arg == "--semilla") {
                opt.seed = static_cast<std::uint64_t>(number(0, 1000000000));
            } else if (arg.size() > 1 && arg[0] == '-') {
                throw std::runtime_error("opción desconocida: " + arg);
            } else if (input.empty()) {
                input = arg;
            } else {
                throw std::runtime_error("solo se admite una escena");
            }
        }
        if (input.empty()) {
            std::cerr << usage;
            return 2;
        }

        if (std::filesystem::is_directory(input)) throw std::runtime_error(input + " es una carpeta");
        std::ifstream file(input);
        if (!file) throw std::runtime_error("no se puede abrir " + input);
        const Scene scene = parse_scene(file);

        std::error_code ignored;
        if (std::filesystem::equivalent(input, output, ignored)) {
            throw std::runtime_error("la salida es el mismo archivo que la escena");
        }
        // se abre antes de renderizar para fallar pronto si la ruta no sirve
        std::ofstream out(output, std::ios::binary);
        if (!out) throw std::runtime_error("no se puede escribir " + output);

        const auto start = std::chrono::steady_clock::now();
        int shown = -1;
        const auto pixels = render(scene, opt, [&](int done) {
            const int percent = done * 100 / opt.height;
            if (percent != shown) {
                shown = percent;
                std::fprintf(stderr, "\r%3d%%", percent);
            }
        });
        const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;

        const auto png = encode_png(pixels, opt.width, opt.height);
        out.write(reinterpret_cast<const char*>(png.data()), static_cast<std::streamsize>(png.size()));
        out.close();
        if (!out) throw std::runtime_error("error escribiendo " + output);

        std::fprintf(stderr, "\r%s (%dx%d) en %.1f s\n", output.c_str(), opt.width, opt.height,
                     elapsed.count());
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}

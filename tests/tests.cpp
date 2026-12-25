#include <cstdio>
#include <sstream>
#include <stdexcept>
#include <string>

#include "png.hpp"
#include "render.hpp"
#include "scene.hpp"

static int failures = 0;

#define CHECK(cond)                                                  \
    do {                                                             \
        if (!(cond)) {                                               \
            std::printf("falla %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                              \
        }                                                            \
    } while (0)

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

static Scene parse(const std::string& text) {
    std::istringstream in(text);
    return parse_scene(in);
}

static bool rejects(const std::string& text, const std::string& expected) {
    try {
        parse(text);
    } catch (const std::runtime_error& e) {
        return std::string(e.what()).find(expected) != std::string::npos;
    }
    return false;
}

static void test_vectors() {
    CHECK(near(dot({1, 2, 3}, {4, 5, 6}), 32));
    CHECK(near(cross({1, 0, 0}, {0, 1, 0}).z, 1));
    CHECK(near(length(normalize({3, 4, 12})), 1));
    CHECK(near(reflect({1, -1, 0}, {0, 1, 0}).y, 1));
    // con el mismo índice a los dos lados el rayo no se desvía
    const Vec3 in = normalize({1, -1, 0});
    const Vec3 out = refract(in, {0, 1, 0}, 1.0);
    CHECK(near(out.x, in.x) && near(out.y, in.y));
}

static void test_intersections() {
    const Scene s = parse("material m mate 1 1 1\nesfera 0 0 0 1 m\n");
    auto hit = intersect(s, {{0, 0, 5}, {0, 0, -1}}, 1e-4, 100);
    CHECK(hit && near(hit->t, 4) && hit->front && near(hit->normal.z, 1));

    hit = intersect(s, {{0, 0, 0}, {0, 0, -1}}, 1e-4, 100);  // desde dentro
    CHECK(hit && near(hit->t, 1) && !hit->front && near(hit->normal.z, 1));

    CHECK(!intersect(s, {{0, 3, 5}, {0, 0, -1}}, 1e-4, 100));  // pasa por encima
    CHECK(!intersect(s, {{0, 0, 5}, {0, 0, 1}}, 1e-4, 100));   // queda detrás
    CHECK(!intersect(s, {{0, 0, 5}, {0, 0, -1}}, 1e-4, 3));    // demasiado lejos

    const Scene p = parse("material m mate 1 1 1\nplano 0 m\nesfera 0 1 0 0.5 m\n");
    hit = intersect(p, {{0, 5, 0}, {0, -1, 0}}, 1e-4, 100);  // gana lo más cercano
    CHECK(hit && near(hit->t, 3.5));
    hit = intersect(p, {{3, 2, 0}, {0, -1, 0}}, 1e-4, 100);
    CHECK(hit && near(hit->t, 2) && near(hit->normal.y, 1));
    CHECK(!intersect(p, {{3, 2, 0}, {1, 0, 0}}, 1e-4, 100));  // paralelo al plano
}

static void test_parser() {
    const Scene s = parse(
        "\xEF\xBB\xBF# comentario\r\n"
        "camara 0 1 5  0 0 0  35 0.1\r\n"
        "cielo 0 0 0  1 1 1\r\n"
        "material suelo cuadros 1 1 1  0 0 0  0.5  # al final\r\n"
        "plano -1 suelo\r\n");
    CHECK(near(s.camera.vfov, 35) && near(s.camera.aperture, 0.1));
    CHECK(s.materials.size() == 1 && s.planes.size() == 1 && s.spheres.empty());

    CHECK(rejects("cubo 1\n", "línea 1: instrucción desconocida"));
    CHECK(rejects("\nesfera 0 0 0 1 nada\n", "línea 2: material no definido"));
    CHECK(rejects("material m mate 1 1\n", "faltan datos"));
    CHECK(rejects("material m mate 1 1 1 1\n", "sobra"));
    CHECK(rejects("material m mate 1 1 x\n", "no es un número"));
    CHECK(rejects("material m mate 1 1 2abc\n", "no es un número"));
    CHECK(rejects("material m mate nan 1 1\n", "no es un número"));
    CHECK(rejects("material m mate -1 0 0\n", "negativo"));
    CHECK(rejects("material m oro 1 1 1\n", "tipo de material"));
    CHECK(rejects("material m mate 1 1 1\nmaterial m mate 1 1 1\n", "repetido"));
    CHECK(rejects("material m metal 1 1 1 2\n", "rugosidad"));
    CHECK(rejects("material m vidrio 0\n", "refracción"));
    CHECK(rejects("material m mate 1 1 1\nesfera 0 0 0 0 m\n", "radio"));
    CHECK(rejects("camara 0 5 0  0 0 0  40 0\n", "vertical"));
    CHECK(rejects("camara 1 1 1  1 1 1  40 0\n", "vertical"));
    CHECK(rejects("camara 0 0 5  0 0 0  180 0\n", "ángulo"));
}

static void test_render() {
    Options opt;
    opt.width = 32;
    opt.height = 18;
    opt.samples = 8;

    // sin objetos solo se ve el cielo
    const auto sky = render(parse("cielo 1 0 0  1 0 0\n"), opt);
    CHECK(sky.size() == 32u * 18u * 3u);
    CHECK(sky[0] == 255 && sky[1] == 0 && sky[2] == 0);

    // una luz enfrente llena el centro de su color
    const auto lamp = render(parse("camara 0 0 5  0 0 0  40 0\ncielo 0 0 0 0 0 0\n"
                                   "material l luz 0 1 0\nesfera 0 0 0 1 l\n"),
                             opt);
    const std::size_t center = (9 * 32 + 16) * 3;
    CHECK(lamp[center] == 0 && lamp[center + 1] == 255);
    CHECK(lamp[1] == 0);  // la esquina queda negra

    const Scene scene = parse(
        "camara 0 1 4  0 0.5 0  40 0.1\n"
        "material a cuadros 0.8 0.8 0.8 0.1 0.1 0.1 1\nmaterial b vidrio 1.5\n"
        "material c metal 0.8 0.6 0.2 0.3\nplano 0 a\n"
        "esfera 0 0.5 0 0.5 b\nesfera 1.1 0.5 0 0.5 c\n");
    opt.threads = 1;
    const auto one = render(scene, opt);
    opt.threads = 7;
    int calls = 0;
    const auto many = render(scene, opt, [&](int) { ++calls; });
    CHECK(one == many);  // mismo resultado con cualquier número de hilos
    CHECK(calls == opt.height);
    opt.seed = 2;
    CHECK(render(scene, opt) != one);
}

static void test_png() {
    const std::vector<std::uint8_t> rgb{255, 0, 0, 0, 255, 0};
    const auto png = encode_png(rgb, 2, 1);
    CHECK(png.size() > 8 && png[1] == 'P' && png[2] == 'N' && png[3] == 'G');
    // IEND siempre tiene el mismo CRC
    const std::size_t n = png.size();
    CHECK(png[n - 4] == 0xAE && png[n - 3] == 0x42 && png[n - 2] == 0x60 && png[n - 1] == 0x82);
    bool threw = false;
    try {
        encode_png(rgb, 3, 1);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

int main() {
    test_vectors();
    test_intersections();
    test_parser();
    test_render();
    test_png();
    if (failures == 0) std::printf("todo bien\n");
    return failures == 0 ? 0 : 1;
}

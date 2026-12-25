#include "render.hpp"

#include <algorithm>
#include <atomic>
#include <limits>
#include <mutex>
#include <thread>

namespace {

constexpr double pi = 3.14159265358979323846;

Vec3 trace(const Scene& scene, Ray ray, int depth, Rng& rng) {
    Vec3 light{0, 0, 0};
    Vec3 weight{1, 1, 1};  // cuánto aporta lo que encuentre el rayo desde aquí

    for (int bounce = 0; bounce < depth; ++bounce) {
        const auto hit = intersect(scene, ray, 1e-4, std::numeric_limits<double>::infinity());
        if (!hit) {
            const double a = 0.5 * (normalize(ray.dir).y + 1.0);
            return light + weight * ((1 - a) * scene.sky_bottom + a * scene.sky_top);
        }

        const Material& m = scene.materials[hit->material];
        Vec3 dir;
        Vec3 color = m.color;

        switch (m.kind) {
            case Kind::light:
                return light + weight * m.color;

            case Kind::checker: {
                const auto cell = std::floor(hit->point.x / m.param) + std::floor(hit->point.z / m.param);
                if (std::fmod(cell, 2.0) != 0) color = m.color2;
                [[fallthrough]];
            }
            case Kind::matte:
                dir = hit->normal + rng.unit_vector();
                if (dot(dir, dir) < 1e-12) dir = hit->normal;
                break;

            case Kind::metal:
                dir = normalize(reflect(ray.dir, hit->normal)) + m.param * rng.unit_vector();
                if (dot(dir, hit->normal) <= 0) return light;  // absorbido
                break;

            case Kind::glass: {
                color = {1, 1, 1};
                const double ratio = hit->front ? 1.0 / m.param : m.param;
                const Vec3 unit = normalize(ray.dir);
                const double cos_t = std::fmin(dot(-unit, hit->normal), 1.0);
                const double sin_t = std::sqrt(1.0 - cos_t * cos_t);
                // aproximación de Schlick
                double r0 = (1 - ratio) / (1 + ratio);
                r0 *= r0;
                const double reflectance = r0 + (1 - r0) * std::pow(1 - cos_t, 5);
                dir = (ratio * sin_t > 1.0 || reflectance > rng.uniform())
                          ? reflect(unit, hit->normal)
                          : refract(unit, hit->normal, ratio);
                break;
            }
        }

        weight = weight * color;
        ray = {hit->point, dir};
    }
    return light;
}

std::uint8_t to_byte(double linear) {
    const double gamma = std::sqrt(std::clamp(linear, 0.0, 1.0));
    return static_cast<std::uint8_t>(gamma * 255.0 + 0.5);
}

}  // namespace

std::vector<std::uint8_t> render(const Scene& scene, const Options& opt,
                                 const std::function<void(int)>& progress) {
    const Camera& cam = scene.camera;
    const double focus = length(cam.from - cam.at);
    const double half_h = std::tan(cam.vfov * pi / 360.0) * focus;
    const double half_w = half_h * opt.width / opt.height;
    const Vec3 w = normalize(cam.from - cam.at);
    const Vec3 u = normalize(cross(Vec3{0, 1, 0}, w));
    const Vec3 v = cross(w, u);

    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(opt.width) * opt.height * 3);
    std::atomic<int> next_row{0};
    std::mutex progress_mutex;
    int done = 0;

    const auto worker = [&] {
        for (int y = next_row++; y < opt.height; y = next_row++) {
            for (int x = 0; x < opt.width; ++x) {
                const std::uint64_t index = static_cast<std::uint64_t>(y) * opt.width + x;
                Rng rng(Rng(opt.seed).next() ^ Rng(index).next());
                Vec3 sum{0, 0, 0};
                for (int s = 0; s < opt.samples; ++s) {
                    const double px = 2 * (x + rng.uniform()) / opt.width - 1;
                    const double py = 1 - 2 * (y + rng.uniform()) / opt.height;
                    const Vec3 target = cam.at + (px * half_w) * u + (py * half_h) * v;
                    Vec3 origin = cam.from;
                    if (cam.aperture > 0) {
                        const double r = 0.5 * cam.aperture * std::sqrt(rng.uniform());
                        const double a = 2 * pi * rng.uniform();
                        origin = origin + (r * std::cos(a)) * u + (r * std::sin(a)) * v;
                    }
                    sum = sum + trace(scene, {origin, target - origin}, opt.depth, rng);
                }
                const Vec3 c = sum / opt.samples;
                std::uint8_t* out = &pixels[index * 3];
                out[0] = to_byte(c.x);
                out[1] = to_byte(c.y);
                out[2] = to_byte(c.z);
            }
            if (progress) {
                const std::lock_guard<std::mutex> lock(progress_mutex);
                progress(++done);
            }
        }
    };

    int threads = opt.threads > 0 ? opt.threads : static_cast<int>(std::thread::hardware_concurrency());
    threads = std::clamp(threads, 1, opt.height);
    std::vector<std::thread> pool;
    for (int i = 1; i < threads; ++i) pool.emplace_back(worker);
    worker();
    for (std::thread& t : pool) t.join();
    return pixels;
}

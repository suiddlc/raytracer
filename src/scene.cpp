#include "scene.hpp"

#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

std::optional<Hit> intersect(const Scene& scene, const Ray& ray, double t_min, double t_max) {
    std::optional<Hit> best;

    const auto record = [&](double t, Vec3 outward, int material) {
        const bool front = dot(ray.dir, outward) < 0;
        best = Hit{t, ray.at(t), front ? outward : -outward, front, material};
        t_max = t;
    };

    for (const Sphere& s : scene.spheres) {
        const Vec3 oc = s.center - ray.origin;
        const double a = dot(ray.dir, ray.dir);
        const double h = dot(ray.dir, oc);
        const double c = dot(oc, oc) - s.radius * s.radius;
        const double disc = h * h - a * c;
        if (disc < 0) continue;
        const double root = std::sqrt(disc);
        double t = (h - root) / a;
        if (t <= t_min || t >= t_max) t = (h + root) / a;
        if (t <= t_min || t >= t_max) continue;
        record(t, (ray.at(t) - s.center) / s.radius, s.material);
    }

    for (const Plane& p : scene.planes) {
        if (std::fabs(ray.dir.y) < 1e-12) continue;
        const double t = (p.y - ray.origin.y) / ray.dir.y;
        if (t <= t_min || t >= t_max) continue;
        record(t, Vec3{0, 1, 0}, p.material);
    }

    return best;
}

namespace {

struct Line {
    std::istringstream in;
    int number;

    [[noreturn]] void fail(const std::string& what) const {
        throw std::runtime_error("línea " + std::to_string(number) + ": " + what);
    }
    std::string word() {
        std::string w;
        if (!(in >> w)) fail("faltan datos");
        return w;
    }
    double number_value() {
        const std::string w = word();
        std::size_t used = 0;
        double v = 0;
        try {
            v = std::stod(w, &used);
        } catch (const std::exception&) {
            used = 0;
        }
        if (used != w.size() || !std::isfinite(v)) fail("'" + w + "' no es un número");
        return v;
    }
    Vec3 vec() {
        const double x = number_value();
        const double y = number_value();
        const double z = number_value();
        return {x, y, z};
    }
    Vec3 color() {
        const Vec3 c = vec();
        if (c.x < 0 || c.y < 0 || c.z < 0) fail("un color no puede ser negativo");
        return c;
    }
};

Material read_material(Line& line) {
    const std::string type = line.word();
    Material m;
    if (type == "mate") {
        m.color = line.color();
    } else if (type == "metal") {
        m.kind = Kind::metal;
        m.color = line.color();
        m.param = line.number_value();
        if (m.param < 0 || m.param > 1) line.fail("la rugosidad va de 0 a 1");
    } else if (type == "vidrio") {
        m.kind = Kind::glass;
        m.param = line.number_value();
        if (m.param <= 0) line.fail("el índice de refracción debe ser positivo");
    } else if (type == "luz") {
        m.kind = Kind::light;
        m.color = line.color();
    } else if (type == "cuadros") {
        m.kind = Kind::checker;
        m.color = line.color();
        m.color2 = line.color();
        m.param = line.number_value();
        if (m.param <= 0) line.fail("el tamaño del cuadro debe ser positivo");
    } else {
        line.fail("tipo de material desconocido: " + type);
    }
    return m;
}

}  // namespace

Scene parse_scene(std::istream& in) {
    Scene scene;
    std::map<std::string, int> names;
    std::string text;

    for (int number = 1; std::getline(in, text); ++number) {
        // BOM que añaden algunos editores de Windows
        if (number == 1 && text.rfind("\xEF\xBB\xBF", 0) == 0) text.erase(0, 3);
        if (const auto hash = text.find('#'); hash != std::string::npos) text.erase(hash);

        Line line{std::istringstream(text), number};
        std::string keyword;
        if (!(line.in >> keyword)) continue;

        const auto material_ref = [&] {
            const std::string name = line.word();
            const auto it = names.find(name);
            if (it == names.end()) line.fail("material no definido: " + name);
            return it->second;
        };

        if (keyword == "camara") {
            Camera& c = scene.camera;
            c.from = line.vec();
            c.at = line.vec();
            c.vfov = line.number_value();
            c.aperture = line.number_value();
            if (c.vfov <= 0 || c.vfov >= 180) line.fail("el ángulo de visión va entre 0 y 180");
            if (c.aperture < 0) line.fail("la apertura no puede ser negativa");
            const Vec3 view = c.from - c.at;
            if (length(cross(Vec3{0, 1, 0}, view)) <= 1e-9 * length(view)) {
                line.fail("la cámara no puede mirar en vertical ni estar sobre su objetivo");
            }
        } else if (keyword == "cielo") {
            scene.sky_bottom = line.color();
            scene.sky_top = line.color();
        } else if (keyword == "material") {
            const std::string name = line.word();
            if (names.count(name)) line.fail("material repetido: " + name);
            scene.materials.push_back(read_material(line));
            names[name] = static_cast<int>(scene.materials.size()) - 1;
        } else if (keyword == "esfera") {
            const Vec3 center = line.vec();
            const double radius = line.number_value();
            if (radius <= 0) line.fail("el radio debe ser positivo");
            scene.spheres.push_back({center, radius, material_ref()});
        } else if (keyword == "plano") {
            const double y = line.number_value();
            scene.planes.push_back({y, material_ref()});
        } else {
            line.fail("instrucción desconocida: " + keyword);
        }

        if (std::string extra; line.in >> extra) line.fail("sobra '" + extra + "'");
    }
    if (in.bad()) throw std::runtime_error("error leyendo la escena");
    return scene;
}

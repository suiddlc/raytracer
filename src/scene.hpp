#pragma once

#include <istream>
#include <optional>
#include <vector>

#include "vec3.hpp"

struct Ray {
    Vec3 origin, dir;
    Vec3 at(double t) const { return origin + t * dir; }
};

enum class Kind { matte, metal, glass, light, checker };

struct Material {
    Kind kind = Kind::matte;
    Vec3 color{0.5, 0.5, 0.5};
    Vec3 color2{};      // segundo color de los cuadros
    double param = 0;   // rugosidad, índice de refracción o tamaño del cuadro
};

struct Sphere {
    Vec3 center;
    double radius;
    int material;
};

struct Plane {  // horizontal, a la altura y
    double y;
    int material;
};

struct Camera {
    Vec3 from{0, 1, 4};
    Vec3 at{0, 0.5, 0};
    double vfov = 40;      // grados
    double aperture = 0;   // 0 = todo enfocado
};

struct Scene {
    Camera camera;
    Vec3 sky_bottom{1, 1, 1};
    Vec3 sky_top{0.5, 0.7, 1.0};
    std::vector<Material> materials;
    std::vector<Sphere> spheres;
    std::vector<Plane> planes;
};

struct Hit {
    double t;
    Vec3 point;
    Vec3 normal;  // siempre en contra del rayo
    bool front;   // el rayo llega desde fuera
    int material;
};

std::optional<Hit> intersect(const Scene& scene, const Ray& ray, double t_min, double t_max);

// Lee una escena de texto. Lanza std::runtime_error indicando la línea.
Scene parse_scene(std::istream& in);

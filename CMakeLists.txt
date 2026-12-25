cmake_minimum_required(VERSION 3.16)
project(raytracer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/W4 /WX /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

find_package(Threads REQUIRED)

add_library(core src/scene.cpp src/render.cpp src/png.cpp)
target_include_directories(core PUBLIC src)
target_link_libraries(core PUBLIC Threads::Threads)

add_executable(raytracer src/main.cpp)
target_link_libraries(raytracer PRIVATE core)

enable_testing()
add_executable(tests tests/tests.cpp)
target_link_libraries(tests PRIVATE core)
add_test(NAME unidad COMMAND tests)

foreach(escena demo noche)
  add_test(NAME escena_${escena}
           COMMAND raytracer ${CMAKE_SOURCE_DIR}/escenas/${escena}.txt
                   --ancho 64 --alto 36 --muestras 4 -o ${escena}.png)
endforeach()

add_test(NAME ayuda COMMAND raytracer --help)
add_test(NAME sin_escena COMMAND raytracer)
add_test(NAME escena_inexistente COMMAND raytracer no-existe.txt)
add_test(NAME numero_invalido COMMAND raytracer x.txt --ancho 0)
add_test(NAME opcion_invalida COMMAND raytracer --nada)
set_tests_properties(sin_escena escena_inexistente numero_invalido opcion_invalida
                     PROPERTIES WILL_FAIL TRUE)

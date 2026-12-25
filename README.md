# raytracer

Trazador de rayos en C++17, sin dependencias. Lee una escena de un archivo de texto y la guarda como PNG.

![Esferas de espejo, vidrio y oro sobre un suelo de cuadros](img/demo.png)

![La misma idea de noche, iluminada solo por dos esferas de luz](img/noche.png)

## Qué hace

- Esferas y planos horizontales.
- Materiales: mate, metal (con rugosidad), vidrio, luz y suelo de cuadros.
- Antialiasing, sombras y reflejos por muestreo, y desenfoque de cámara.
- Usa todos los núcleos. La imagen sale igual con 1 hilo que con 16.
- Escribe el PNG a mano (sin comprimir, así que pesa alrededor de 1,5 MB a 960×540).

## Compilar

Hace falta CMake 3.16 o más y un compilador con C++17 (GCC, Clang o MSVC).

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Uso

```
./build/raytracer escenas/demo.txt -o demo.png
```

Con Visual Studio el ejecutable queda en `build\Release\raytracer.exe`.

| Opción | Por defecto | |
|---|---|---|
| `-o ARCHIVO` | `render.png` | imagen de salida |
| `--ancho N` / `--alto N` | 960 / 540 | tamaño |
| `--muestras N` | 100 | rayos por píxel; más muestras, menos ruido |
| `--rebotes N` | 30 | rebotes máximos de cada rayo |
| `--hilos N` | todos | hilos a usar |
| `--semilla N` | 1 | cambia el patrón de ruido |

Las escenas con luces pequeñas, como `noche.txt`, necesitan muchas más muestras (la imagen de arriba usa 2000).

## Formato de escena

Una instrucción por línea; `#` empieza un comentario. Los colores van de 0 a 1 (las luces pueden pasar de 1). Un material se define antes de usarlo.

```
camara  px py pz  ox oy oz  angulo apertura   # posición, objetivo, ángulo vertical
cielo   r g b  r g b                          # color del horizonte y de arriba

material NOMBRE mate    r g b
material NOMBRE metal   r g b rugosidad       # 0 = espejo
material NOMBRE vidrio  indice                # 1.5 es vidrio normal
material NOMBRE luz     r g b
material NOMBRE cuadros r g b  r g b  lado

esfera  x y z radio MATERIAL
plano   y MATERIAL
```

Si algo está mal, el programa dice en qué línea.

## Cómo funciona

Por cada píxel se lanzan varios rayos desde la cámara. Cada rayo rebota por la escena según el material que toca y va acumulando color hasta que llega a una luz, al cielo o agota los rebotes. El píxel es la media de todos.

El vidrio usa la ley de Snell con la aproximación de Schlick para decidir cuánto se refleja.

No hay estructura de aceleración: cada rayo prueba todos los objetos, así que está pensado para escenas pequeñas.

## Licencia

MIT

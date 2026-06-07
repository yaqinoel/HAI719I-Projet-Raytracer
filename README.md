# CPU Ray Tracer

A C++ ray tracing project developed for the *Programmation 3D* course. The project starts from a minimal OpenGL/GLUT viewer and extends it into a CPU ray tracer capable of rendering direct lighting, shadows, recursive reflection/refraction, textured surfaces, triangle meshes, and accelerated intersection queries.

The final scene is based on a Cornell-box setup with a Suzanne mesh, a mirror sphere, a glass sphere, textured walls, soft shadows, and multi-sample anti-aliasing.

## Final Render

This image shows the final Cornell-box scene rendered by the CPU ray tracer. It combines the main features implemented in the project: recursive ray tracing, soft shadows, a reflective sphere, a transparent glass sphere, a textured wall, and the Suzanne triangle mesh accelerated with a Kd-Tree.

![Final Cornell-box render](img/results/final-render.png)

## Runtime Comparison

The final report compares three versions of the renderer under the same scene setup: the original brute-force mesh traversal, the Kd-Tree accelerated version, and the OpenMP parallel version.

| Original traversal | Kd-Tree acceleration | Kd-Tree + OpenMP |
| --- | --- | --- |
| ![Original runtime](img/results/runtime-ori.png) | ![Kd-Tree runtime](img/results/runtime-kd-tree.png) | ![OpenMP runtime](img/results/runtime-openmp.png) |

## Highlights

- Ray-sphere, ray-plane, ray-square, and ray-triangle intersection tests.
- Cornell-box scene with correct nearest-hit selection across spheres, quads, and triangle meshes.
- Blinn-Phong shading with ambient, diffuse, and specular terms.
- Hard shadows and soft shadows through stochastic sampling of spherical area lights.
- Recursive ray tracing with configurable bounce depth.
- Mirror reflection using secondary reflected rays.
- Transparent glass material using Snell refraction, Fresnel reflection, Schlick approximation, and stochastic reflection/refraction branching.
- Triangle mesh support with barycentric interpolation of normals and texture coordinates.
- Kd-Tree acceleration structure for faster mesh intersection.
- PPM texture loading and UV-based diffuse color lookup.
- OpenMP parallel rendering with thread-local random number generators.
- Multi-sample anti-aliasing and stochastic indirect-light sampling.

## Technical Overview

### Camera Rays and Sampling

The renderer generates primary rays from the OpenGL camera. For each pixel, multiple random sub-pixel samples are traced to reduce aliasing. Screen coordinates are transformed into world-space directions using the inverse projection and model-view matrices.

The current renderer uses 100 samples per pixel by default and writes the final image to `rendu.ppm`.

### Geometry Intersections

The project implements analytic intersection tests for spheres and squares, then extends the same ray-scene pipeline to triangle meshes.

For triangle meshes, each triangle is tested through its supporting plane and barycentric coordinates. Once a valid hit is found, the closest intersection is kept, and vertex normals are interpolated with barycentric weights to avoid a faceted appearance.

### Lighting and Shadows

The shading model combines ambient, diffuse, and specular components. Shadow rays are cast from the hit point toward the light source to determine visibility.

For soft shadows, the renderer samples multiple points on an extended spherical light. The proportion of unoccluded samples controls the final visibility term, producing a soft penumbra instead of a binary hard shadow.

### Recursive Materials

Reflection and transparency are handled recursively:

- Mirror surfaces spawn reflected rays.
- Glass surfaces compute reflection and refraction based on the incident ray, surface normal, and material index of refraction.
- Fresnel behavior is approximated with Schlick's formula.
- Reflection/refraction branching is selected stochastically to avoid exponential ray growth.

The recursive path tracer is capped by a remaining-bounce counter. In the final report, a depth of 5 was used to show color bleeding and indirect-light contribution.

### Acceleration and Performance

To reduce the cost of mesh intersection, the project builds a Kd-Tree over triangle indices:

- Each node stores an axis-aligned bounding box.
- The split axis is selected from the longest box dimension.
- Triangles are sorted by centroid and split at the median.
- Leaves are created when the triangle count is small or the max depth is reached.
- During traversal, whole branches are skipped when the ray misses their bounding box.

Rendering is also parallelized with OpenMP. Pixel computation is independent, so the main render loop is distributed across CPU cores. Random sampling uses `thread_local std::mt19937` to avoid contention between threads.

## Scenes

The application contains four built-in scenes:

1. Single sphere.
2. Single square.
3. Cornell box with mirror and glass spheres.
4. Cornell box with Suzanne mesh, textured wall, mirror sphere, and glass sphere.

Press `+` in the viewer to switch scenes.

## Controls

| Key / Mouse | Action |
| --- | --- |
| `r` | Render the current camera view to `rendu.ppm` |
| `+` | Switch to the next scene |
| `w` | Toggle wireframe mode |
| `f` | Toggle fullscreen |
| Left drag | Rotate camera |
| Right drag | Move camera |
| Middle drag | Zoom |
| `q` / `Esc` | Quit |

## Build and Run

This repository currently includes a macOS-oriented Makefile using OpenGL, GLUT, and Homebrew `libomp`.

Install OpenMP:

```bash
brew install libomp
```

Build:

```bash
make
```

Run:

```bash
./main
```

Render:

1. Use the OpenGL viewer to choose the camera angle.
2. Press `+` to select the scene.
3. Press `r` to launch the CPU ray tracer.
4. The rendered image is saved as `rendu.ppm`.

## Project Structure

```text
.
|-- main.cpp                  # OpenGL viewer, camera ray generation, render loop
|-- src/
|   |-- Scene.h               # Scene setup, shading, shadows, recursive ray tracing
|   |-- Mesh.h / Mesh.cpp     # OFF loading, mesh drawing, Kd-Tree acceleration
|   |-- Sphere.h              # Sphere geometry and ray intersection
|   |-- Square.h              # Quad geometry, UVs, and ray intersection
|   |-- Triangle.h            # Triangle intersection and barycentric coordinates
|   |-- Material.h            # Material types and texture lookup
|   `-- Camera.*              # Trackball camera and OpenGL camera transforms
|-- data/
|   `-- suzanne.off           # Test mesh
`-- img/
    |-- results/              # Final render and runtime comparison images
    `-- sphereTextures/s7.ppm # PPM texture used in the scene
```

## Notes

This is a course project focused on implementing the main ray tracing concepts manually in C++. The renderer is intentionally CPU-based and educational: it favors explicit algorithms and step-by-step feature development over production rendering architecture.

Known limitations:

- The transparency shadow treatment is a heuristic rather than a physically exact caustic simulation.
- Recursive indirect lighting uses a manually weighted contribution, so energy is not strictly conserved.

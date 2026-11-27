#include <raylib.h>
#include <raymath.h>

#include <algorithm>
#include <cstddef>
#include <vector>

#include "grid.hpp"
#include "octtree.hpp"
#include "particle.hpp"
#include "physics.hpp"
#include "random.hpp"

int main() {

  // Window parameters
  constexpr float window_width{1280};
  constexpr float window_height{720};

  // Grid parameters
  constexpr float grid_width{400.0f};
  constexpr float grid_height{400.0f};
  constexpr float grid_length{400.0f};
  constexpr float grid_interval{25.0f};

  constexpr Grid XY{Vector3{0.0f, 0.0f, -grid_length / 2},
                    Vector3{1.0f, 0.0f, 0.0f},
                    Vector3{0.0f, 1.0f, 0.0f},
                    grid_width,
                    grid_height,
                    grid_interval,
                    RED};

  constexpr Grid XZ{Vector3{0.0f, -grid_height / 2, 0.0f},
                    Vector3{1.0f, 0.0f, 0.0f},
                    Vector3{0.0f, 0.0f, 1.0f},
                    grid_width,
                    grid_height,
                    grid_interval,
                    PURPLE};

  constexpr Grid YZ{Vector3{-grid_width / 2, 0.0f, 0.0f},
                    Vector3{0.0f, 1.0f, 0.0f},
                    Vector3{0.0f, 0.0f, 1.0f},
                    grid_width,
                    grid_height,
                    grid_interval,
                    BLACK};

  // Particle parameters
  constexpr Color colour{RED};
  constexpr float min_radius{3.5f};
  constexpr float max_radius{5.0f};
  constexpr float min_position{-grid_width / 2};
  constexpr float max_position{grid_width / 2};
  constexpr float min_velocity{-10.0f};
  constexpr float max_velocity{10.0f};
  constexpr int num_particles{5000};

  // Generate random
  Random random;

  std::vector<Particle> particles;
  particles.reserve(num_particles);

  for (int i{0}; i < num_particles; ++i) {
    float r{random.uniform(min_radius, max_radius)};

    Vector3 p{random.uniform(min_position, max_position),
              random.uniform(min_position, max_position),
              random.uniform(min_position, max_position)};

    Vector3 v{random.uniform(min_velocity, max_velocity),
              random.uniform(min_velocity, max_velocity),
              random.uniform(min_velocity, max_velocity)};

    particles.emplace_back(Particle{colour, r, p, v});
  }

  Cube bounds{{-grid_width / 2, -grid_height / 2, -grid_length / 2},
              grid_width};

  Octtree octtree{bounds, 0, 6};

  float max_particle_radius{0.0f};

  for (const auto &particle : particles) {
    max_particle_radius = std::max(max_particle_radius, particle.get_radius());
  }

  InitWindow(window_width, window_height, "3D Particle Collision Simulator");
  SetTargetFPS(60);
  Model sphere{LoadModelFromMesh(GenMeshSphere(1.0f, 12, 12))};

  Camera3D camera{.position{350.0f, 350.0f, 350.0f},
                  .target{0.0f, 0.0f, 0.0f},
                  .up{0.0f, 1.0f, 0.0f},
                  .fovy = 45.0f,
                  .projection = CAMERA_PERSPECTIVE};

  // Collision mode toggle (press O) and smoothed step time in milliseconds
  bool use_octree{true};
  double step_ms{0.0};

  auto try_collide = [](Particle &p1, Particle &p2) {
    auto hit{Physics::check_particle_collision(p1, p2)};
    if (hit) {
      Physics::resolve_particle_overlap(p1, p2, *hit);
      Physics::resolve_particle_velocity(p1, p2, *hit);
    }
  };

  while (!WindowShouldClose()) {

    const float delta_time{GetFrameTime()};

    if (IsKeyPressed(KEY_O)) {
      use_octree = !use_octree;
    }

    // Timed section: integration, broad phase and collision resolution
    const double t0{GetTime()};

    for (auto &particle : particles) {
      particle.update(delta_time);

      particle.resolve_boundary_collision(grid_width / 2, grid_height / 2,
                                          grid_length / 2);
    }

    if (use_octree) {
      octtree.clear();

      for (auto &particle : particles) {
        octtree.insert(&particle);
      }

      for (std::size_t i{0}; i < particles.size(); ++i) {
        for (auto *candidate :
             octtree.query(particles[i], max_particle_radius)) {
          const auto j{static_cast<std::size_t>(candidate - particles.data())};

          if (j <= i) {
            continue;
          }

          try_collide(particles[i], particles[j]);
        }
      }
    } else {
      for (std::size_t i{0}; i < particles.size(); ++i) {
        for (std::size_t j{i + 1}; j < particles.size(); ++j) {
          try_collide(particles[i], particles[j]);
        }
      }
    }

    const double ms{(GetTime() - t0) * 1000.0};
    step_ms = 0.95 * step_ms + 0.05 * ms;

    BeginDrawing();
    ClearBackground(RAYWHITE);
    DrawFPS(0, 0);
    DrawText(TextFormat("%s  step: %.2f ms",
                        use_octree ? "octree" : "brute force", step_ms),
             0, 24, 20, BLACK);

    BeginMode3D(camera);

    XY.DrawGridPlane();
    XZ.DrawGridPlane();
    YZ.DrawGridPlane();

    DrawCubeWires(Vector3{0.0f, 0.0f, 0.0f}, grid_width, grid_height,
                  grid_length, BLACK);

    for (auto &particle : particles) {
      DrawModel(sphere, particle.get_position(), particle.get_radius(),
                particle.get_colour());
    }

    EndMode3D();
    EndDrawing();
  }

  CloseWindow();

  return 0;
}

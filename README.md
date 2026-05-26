# Drone-and-Rooms

**Drone navigation simulation using Voronoi diagrams and Delaunay triangulation.**

A Qt/C++ desktop application that models a network of servers with coverage zones and simulates autonomous drone flight between them. The project demonstrates computational geometry algorithms applied to spatial partitioning and pathfinding.

---

## Features

- **Voronoi-based spatial partitioning** — each server owns a polygon zone computed from its neighbors, forming a fully tiled map
- **Delaunay triangulation** — ensures robust polygon triangulation with support for flippable edges and circumcircle checks
- **Drone physics simulation** — acceleration, deceleration, max speed, and orientation tracking
- **Shortest-path routing** — distance array computed between all servers, drones follow optimal links
- **JSON scene configuration** — define servers (name, position, color) and drones (start, target) in simple JSON files
- **Real-time 2D rendering** — animated visualization of drones moving through server zones
- **Interactive GUI** — load scenes, toggle graph overlay, start/stop drone movement, credits dialog

## Requirements

- **Qt 6.x** (Core, Widgets, GUI)
- C++17 or later
- qmake (included with Qt)

## Building

```bash
git clone https://github.com/oumniachiouikh/Drone-and-Rooms.git
cd Drone-and-Rooms
qmake DronesAndRooms.pro
make
```

Alternatively, open `DronesAndRooms.pro` in **Qt Creator** and click **Build**.

## Usage

1. Launch the application — `json/simple.json` loads automatically
2. Use the **File** menu to load other scenes (`json/arcane.json`)
3. Toggle **Show graph** to display server links
4. Click **Move drones** to start animation
5. Watch drones navigate across Voronoi cells toward their target servers

## Project structure

```
Drone-and-Rooms/
├── main.cpp                 # Application entry point
├── mainwindow.ui/.h/.cpp    # Main window (menu actions, JSON loader, animation timer, routing)
├── canvas.cpp/.h            # 2D rendering widget (draws servers, zones, links, drones)
├── serveranddrone.cpp/.h    # Server, Link, and Drone classes with movement physics
├── polygon.cpp/.h           # Polygon & Triangle (ear-clipping triangulation, Delaunay, containment)
├── trianglemesh.cpp/.h      # Triangle mesh data structure
├── vector2d.cpp/.h          # 2D vector arithmetic
├── determinant.cpp/.h       # 2×2, 3×3, 4×4 matrix determinants (Delaunay circumcircle test)
├── json/                    # Scene configuration files (simple.json, arcane.json)
├── media/                   # Application icons
└── html/                    # Doxygen-generated documentation
```

## Algorithms

| Algorithm | Purpose |
|-----------|---------|
| Voronoi diagram | Partition space into server coverage zones from Delaunay links |
| Ear-clipping triangulation | Decompose polygons into triangles for rendering and containment tests |
| Delaunay refinement | Improve triangle quality via flippable-edge detection |
| Dijkstra-like distance array | Compute shortest paths between all server pairs |
| PID-inspired drone motion | Smooth acceleration and deceleration toward waypoints |

## Author

**Oumnia Chiouikh** — M1 IOT, Université Marie et Louis Pasteur

*Project supervised within the LAS (Logiciels Adaptables et Systèmes) module.*

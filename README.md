# DronesAndRooms

Master 1 mini-project — Simulation of drone navigation between servers using Voronoi diagrams and Delaunay triangulation.

## Overview

A Qt/C++ desktop application that:
- Loads a **JSON configuration** describing servers (positions, names, colors) and drones (starting positions, target servers)
- Generates a **Voronoi diagram** partitioning the space into server coverage zones
- Computes **Voronoi links** between adjacent servers and **shortest paths** using Dijkstra-like distance arrays
- Animates **drone movement** along computed paths with acceleration/deceleration physics
- Visualizes everything on a 2D canvas with polygon triangulation (ear-clipping + Delaunay)

## Features

- JSON-based scene configuration (`json/simple.json`, `json/arcane.json`)
- Interactive GUI with load, show graph, move drones, and credits actions
- 2D rendering with walls, server areas, links, and drone animation
- Polygon triangulation for area computation and containment tests

## Requirements

- **Qt 6.x** (Core, Widgets, GUI modules)
- C++17 compiler
- qmake or cmake

## Building

```bash
cd DronesAndRooms
qmake DronesAndRooms.pro
make
```

Or open `DronesAndRooms.pro` in Qt Creator and build from there.

## Usage

1. Launch the application — it loads `json/simple.json` by default
2. Use menu to load other JSON files, show the graph, or start drone movement
3. Watch drones navigate across Voronoi cells toward their targets

## Project structure

```
DronesAndRooms/
  main.cpp              — Entry point
  mainwindow.ui/.h/.cpp — Main window (menu, JSON loading, animation timer)
  canvas.cpp/.h         — 2D rendering widget
  serveranddrone.cpp/.h — Server, Link, and Drone classes
  polygon.cpp/.h        — Polygon & Triangle (triangulation, containment, Delaunay)
  trianglemesh.cpp/.h   — Triangle mesh utilities
  vector2d.cpp/.h       — 2D vector math
  determinant.cpp/.h    — Matrix determinant (2x2, 3x3, 4x4) for Delaunay checks
  json/                 — JSON scene files
  media/                — Icons / images
  html/                 — Doxygen documentation
```

## Author

M1 LAS — Project supervised by [supervisor name]

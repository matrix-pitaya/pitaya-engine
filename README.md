**English** · [简体中文](./readme/README.CN.md)

<p align="center">
  <img src="./icon/default.png" alt="Pitaya" width="250" />
</p>

# 🐉 Pitaya Engine

[![Language](https://img.shields.io/badge/Language-C%2B%2B20-blue.svg)](https://en.cppreference.com/w/cpp/20) ![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey.svg) ![Compiler](https://img.shields.io/badge/Compiler-MSVC%20v143%20(VS2022)-purple.svg) [![License](https://img.shields.io/badge/License-MIT-green.svg)](https://opensource.org/license/mit)

**Pitaya Engine** is a **C++20** game engine for Windows. It combines an OpenGL renderer, Bullet physics, an entity component system, and C# scripting through Mono. The engine manages the lifetime of each module and exposes its services through a common interface.

---

## 🏗️ Architecture

Pitaya separates the application entry point, the engine loop, and the implementations of individual subsystems.

- **Application** provides `main`, prepares the launch environment, and calls `Engine::Execute`.
- **Engine** registers modules, starts them in dependency order, coordinates the frame loop, and shuts them down.
- **Modules** provide runtime services such as timing, rendering, physics, window management, and input.
- **Tools** support the editor and asset pipeline with importers, format conversion, and serialization.
- **Core** supplies shared building blocks such as singleton templates, object pools, and unique identifiers (UIDs and GUIDs).
- **Third-party libraries** provide graphics, physics, math, serialization, and other platform services.

---

## ✨ Key Features

- 🛠️ **Module lifecycle** — Each module follows the same startup and shutdown sequence. The engine controls the order so dependencies are ready when needed.
- 🧵 **Asynchronous logging** — A dedicated thread writes buffered messages to disk while the main thread continues processing frames.
- 📦 **Memory management** — Object pools reuse allocations to reduce heap traffic and fragmentation.
- 🎮 **Component-based gameplay** — Scripts use `GameObject` and its components to read and modify entities in the scene.
- 🧱 **Graphics and physics backends** — The renderer and physics simulator expose interfaces that keep OpenGL and Bullet details inside their respective backends.
- 🚀 **Dedicated render thread** — The main thread records commands into a buffer while the render thread processes the previous submission.
- ⚡ **Event system** — A shared event bus lets modules publish and handle events without calling one another directly.
- ⌨️ **Input** — Keyboard and mouse input supports both state polling and event callbacks.
- 🕒 **Timekeeping** — A shared high-resolution clock tracks elapsed time and frame deltas.
- 📥 **Asynchronous assets** — The main thread requests assets by GUID, worker threads load CPU data, and the render thread creates GPU resources. See the [asset pipeline guide (Chinese)](./docs/asset-pipeline.md).
- 🚦 **Asset lifetime** — Atomic reference counts track ownership. Separate CPU and GPU states let the engine keep the current asset available while a replacement loads.
- 🧩 **Task scheduling** — A shared worker pool runs background jobs and adjusts its thread count as demand changes.
- 🔒 **Thread-safe containers** — Synchronized queues, hash maps, and bidirectional maps support data exchange between threads.
- 🪟 **Thread management** — A C++ wrapper exposes native Windows thread operations through a typed interface.
- 🎨 **Render commands** — The renderer sorts draws by `SortKey` and packs commands into a byte stream for the render thread.
- 🏭 **Automatic batching** — Compatible draws that share a mesh and material use **GPU instancing** to reduce draw calls.
- 🔌 **Runtime interfaces** — Modules use `Context` to find services and `FuncTable` to invoke functions registered by the engine at startup.

---

## 🛠️ Tech Stack

| Area | Library | Role |
| --- | --- | --- |
| Graphics | [GLEW](https://glew.sourceforge.net/) / [OpenGL](https://www.opengl.org/) | OpenGL function loading and hardware-accelerated rendering |
| Windowing | [GLFW](https://www.glfw.org/) | Window creation and input handling |
| Physics | [Bullet Physics](https://pybullet.org/) | 3D collision detection and rigid body dynamics |
| Math | [GLM](https://github.com/g-truc/glm) | Vector and matrix operations for graphics |
| ECS | [EnTT](https://github.com/skypjack/entt) | Entity and component storage and queries |
| Serialization | [yaml-cpp](https://github.com/jbeder/yaml-cpp) | Configuration and scene serialization |
| Scripting | [Mono](https://www.mono-project.com/) | C# assembly loading, lifecycle callbacks, and entity and component bindings |

---

## 🚀 Getting Started

### Prerequisites

- Windows 10 or 11
- A graphics card and driver that support the OpenGL 4.6 core profile
- Visual Studio 2022 with the MSVC v143 C++ toolset
- Windows 10 SDK (10.0.x)
- .NET SDK and the .NET Framework 4.7.2 Targeting Pack for C# scripting

### Build and run

1. **Clone the repository** and switch to its directory.

   ```bash
   git clone --recursive https://github.com/matrix-pitaya/pitaya-engine.git
   cd pitaya-engine
   ```

2. **Download the dependency archive** from [GitHub Releases](https://github.com/matrix-pitaya/pitaya-engine/releases). Look for `Pitaya-Engine-third-mono-editor-vX.Y.Z.zip`. Extract the `thirdparty` directory beside `Pitaya.sln`.

3. **Prepare the runtime files** in `exe/x64/Release/`. Create the directory if necessary. Copy the entire `mono` directory from the archive into it, then copy the following DLLs into the same output directory.

   | Source directory | Files to copy |
   | --- | --- |
   | `thirdparty/mimalloc/dll/` | `mimalloc.dll`, `mimalloc-redirect.dll` |
   | `thirdparty/GLEW/dll/` | `glew32.dll` |
   | `thirdparty/GLFW/dll/` | `glfw3.dll` |

4. **Open `Pitaya.sln` in Visual Studio 2022.** Select **Release** and **x64**, then choose **Build → Rebuild Solution**. The `Application` project copies the native DLLs from `mono/bin/` next to `Pitaya.exe`.

5. **Set `Application` as the startup project** and press **F5** to launch the engine.

---

## 📂 Project Map

The runtime modules and tools live in their own directories at the repository root. See the [file system guide (Chinese)](./docs/file-system.md) for workspace paths, file writes, and automatic refresh.

```text
pitaya-engine/
├── Application/        # Entry point and launcher
├── Engine/             # Module registration and main loop
├── IO/                 # File system, mount points, and change notifications
├── Asset/              # Asset loading, caching, and lifetime management
├── Graphic/            # Graphics device and GPU resources
├── Render/             # Renderer and render pipeline
├── Physics/            # Physics simulation
├── Runtime/            # Scenes, components, and the scripting VM
├── Editor/             # Editor panels and script compilation
├── Import/             # Asset importers
├── Serialize/          # Serialization and deserialization
├── Core/               # Shared utilities and data structures
├── ScriptCore/         # C# engine API
├── Samples/Scripts/    # Example scripts for the default workspace
├── exe/                # Executables and runtime files
├── intermediate/       # Intermediate build files
├── library/            # Compiled libraries
├── built-in/           # Built-in resources
├── thirdparty/         # Third-party dependencies
├── docs/               # Project documentation
├── readme/             # README translations
│   ├── README.EN.md    # English
│   └── README.CN.md    # Simplified Chinese
├── README.md           # Repository home page (English)
└── Pitaya.sln          # Visual Studio solution
```

---

## 📅 Roadmap

- [x] Run game logic and rendering on separate threads.
- [x] Connect modules through a shared event bus and command queues.
- [x] Implement asynchronous logging with double buffering.
- [x] Coordinate subsystem startup and shutdown through a common lifecycle.
- [x] Load assets asynchronously by GUID and manage memory with object pools.
- [x] Provide a lightweight thread pool and thread-safe containers.
- [ ] Complete Mono integration and C# bindings for the engine API.
- [ ] Finish the ImGui editor, including the scene hierarchy and property inspector.
- [ ] Add a deferred rendering pipeline and image-based lighting for PBR materials.

---

## 📄 License

Pitaya Engine is available under the [MIT License](https://opensource.org/license/mit). You can use and modify it in commercial and noncommercial projects.

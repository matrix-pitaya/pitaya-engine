<img src="./icon/default.png" alt="Pitaya" style="zoom:8%;" />

# 🐉 Pitaya Engine 火龙果引擎

[![Language](https://img.shields.io/badge/Language-C%2B%2B20-blue.svg)](https://en.cppreference.com/w/cpp/20) [![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey.svg)]() [![Compiler](https://img.shields.io/badge/Compiler-MSVC%20v143%20(VS2022)-purple.svg)]() [![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

**Pitaya Engine** 是一个基于 **C++20** 开发的分层式游戏引擎。本项目旨在构建一个高内聚、低耦合的底层框架，通过清晰的模型抽象（如 Bootstrap、Internal 系统与 API 层）来实现现代引擎的设计思路。

---

## 🏗️ 架构设计 (Architecture)

Pitaya 采用严格的分层架构，确保核心逻辑与底层实现解耦：

*   **Application**: 宿主应用层封装，提供程序的物理启动入口`main` 函数。其职责极其轻量，仅负责拉起引擎的主体循环（Execute）。
*   **Engine**: 核心引擎层，作为引擎的大脑，专职负责生命周期总控（Bootstrap / Runtime）、主体循环、对底层各大模块（Modules）的集中注册与调度。
*   **Modules**: 核心子系统层，提供互相解耦的即插即用运行时模块，包含 时间（Time）、渲染管理（Renderer）、物理（Physics）、窗口（Window）、输入系统（Input）等。
*   **Tools**: 数据与工具层，处理资产流水线与引擎周边工具，包含资源导入转换（Importer）、序列化/反序列化（Serialization）及为未来编辑器提供核心支撑。
*   **Core**: 基础核心层，提供单例模板、对象池、全局唯一标识符（UID/GUID）及底层工具。
*   **Thirdparty**: 外部依赖库，包含渲染、物理、数学以及序列化工具。

---

## ✨ 核心特性 (Key Features)

- 🛠️ **模块化引导 (Bootstrap System):** 统一的引擎启动与关闭流程，确保子系统按依赖顺序初始化。
- 🧵 **异步日志系统 (Async Logging loop):** 基于线程接管的日志记录机制，确保磁盘 I/O 不影响主逻辑帧率。
- 📦 **高效内存管理:** 内置对象池（Object Pool）减少运行时内存碎片的产生。
- 🎮 **组件化开发 (Runtime Component):** 提供 GameObject 与 Component 抽象，方便扩展业务逻辑。
- 🧱 **解耦抽象接口:** 渲染（OpenGL）与物理（Bullet）后端高度抽象，易于替换与扩展。
- 🚀 **渲染主线程分离 (Thread Separation):** 实现渲染线程与逻辑线程解耦，通过指令队列实现异步渲染。
- ⚡ **全局事件系统 (Event System):** 基于消息总线的解耦通信机制，简化模块间交互。
- ⌨️ **输入系统 (Input System):** 支持状态轮询与事件回调，抽象了键盘、鼠标的底层输入。
- 🕒 **高精度时间系统 (Time System):** 毫秒级 deltaTime 计算与全局时钟管理。
- 📥 **异步资源管理系统(Async Asset System):** 多线程分层加载 / 释放资源，主线程提交请求、任务线程加载 CPU 数据、渲染线程创建 GPU 资源，结合引用计数保障生命周期安全。
- 🚦 **资源状态原子控制(Atomic State Flags):** CPU/GPU 双端原子标志位管控资源全生命周期，规避多线程竞态与访问异常。
- 🧩 **线程池任务系统(Thread Pool):** 轻量级线程池实现任务异步调度与优先级管理，最大化多核 CPU 利用率，减少线程创建 / 销毁开销。
- 🔒 **线程安全容器(Thread Safe Container):** 封装线程安全的队列、哈希表、双向表等容器，简化多线程场景下的并发编程。
- 🪟 **线程封装 (Thread Wrapper):** 对象化封装 Windows 原生线程操作，提供类型安全接口，兼顾易用性与原生能力。
- 🎨 **渲染命令系统 (Render Command System):** 渲染命令采用 POD 类型实现高效字节操作，通过 SortKey 排序保证渲染执行顺序与画面效果正确。
- 🏭 **自动合批系统 (Auto Batching System):** 基于渲染队列排序结果，动态聚合相同材质与网格的渲染指令，利用 **GPU Instancing** 技术大幅缩减 Draw Call，显著提升 CPU 提交效率与 GPU 吞吐量。
- 🔌 **动态接口注入系统 (Interface Injection System):** 构建以 **Context** 为核心的全局上下文环境，配合 **FuncTable**（函数指针映射表）实现逻辑单元的动态注入。子模块间不产生代码层面的强链接依赖，仅通过接口契约在运行时进行功能寻址与调用，显著提升了系统的灵活性与可扩展性。

---

## 🛠️ 技术栈 (Tech Stack)

| 类别              | 库文件                                                       | 用途                                                |
| :---------------- | :----------------------------------------------------------- | :-------------------------------------------------- |
| **Graphics**      | [GLEW](http://glew.sourceforge.net/) / [OpenGL](https://www.opengl.org/) | 图形驱动与硬件加速                                  |
| **Window**        | [GLFW](https://www.glfw.org/)                                | 窗口创建与输入处理                                  |
| **Physics**       | [Bullet Physics](https://pybullet.org/)                      | 3D 碰撞检测与动力学模拟                             |
| **Math**          | [GLM](https://github.com/g-truc/glm)                         | 针对 OpenGL 设计的数学库                            |
| **ECS**           | [EnTT](https://github.com/skypjack/entt)                     | 高性能 ECS 框架支持                                 |
| **Serialization** | [YAML-cpp](https://github.com/jbeder/yaml-cpp)               | 配置文件与场景序列化                                |
| **Scripting**     | [Mono](https://www.mono-project.com/)                        | 加载 C# 程序集、调度脚本生命周期、绑定实体与组件 |

---

## 🚀 快速开始 (Getting Started)

### 环境依赖
*   **操作系统:** Windows 10/11
*   **IDE:** Visual Studio 2022 (至少支持 MSVC v143)
*   **SDK:** Windows 10 SDK (10.0.xxxxx.x)
*   **C# 脚本:** .NET SDK 和 .NET Framework 4.7.2 目标包

### 编译运行
1.  **克隆仓库:**
    
    ```bash
    git clone --recursive https://github.com/matrix-pitaya/pitaya-engine.git
    ```
    
    下载GitHub仓库Release中的 `Pitaya-Engine-third-mono-editor-vx.x.x.zip` 压缩包并解压缩 `thirdparty` 文件夹到`Pitaya.sln`目录。
    
2.  **打开工程:**
    使用 Visual Studio 2022 打开根目录下的 `Pitaya.sln`。
    
3.  **配置环境:**
    确保构建配置设为`Release` (x64)。
    
4.  **运行项目:**
    将 `mono` 文件夹和以下 `dll` 放到 `exe/x64/Release`。重新生成解决方案时，`Application` 会把 `mono/bin` 中的原生 DLL 复制到 `Pitaya.exe` 旁边。将 `Application` 设为启动项目并按 `F5` 运行。
    
    ```
    thirdparty/mimalloc/dll  中的  mimalloc.dll 和 mimalloc-redirect.dll
    thirdparty/GLEW/dll      中的  glew32.dll
    thirdparty/GLFW/dll      中的  glfw3.dll 
    ```

### 创建和挂载 C# 脚本

1. 放好完整的 Mono 目录后，用 `Release | x64` 生成 `Pitaya.sln`。引擎解决方案中唯一的 C# 项目是 `ScriptCore`，生成的 `Pitaya.ScriptCore.dll` 与编辑器工具 `Pitaya.ScriptTool.exe` 都放在 `Pitaya.exe` 旁。Windows 编辑器通过 Mono 启动脚本工具，使用 Roslyn、.NET Framework 4.7.2 参考程序集和 Mono.Cecil 0.11。
2. 在 Project 面板空白处右键选择 **Create → C# Script**，输入类名，例如 `Spin`。默认生成 `Asset/Script/Spin.cs`，也可以右键选择该目录下的子文件夹。模板类继承 `Pitaya.Behaviour`。
3. 在 **Preferences → Scripting** 中设置 **Auto Refresh & Compile Scripts**。默认开启，选项随工作区保存在 `imgui.ini`。关闭后可在该页或 Project 右键菜单选择 **Compile Scripts**。播放和暂停期间不会重新编译，Stop 后才会处理变更。编译失败时请查看 Console，编辑器会保留上次成功的程序集和脚本列表。
4. 选中实体，打开 **Inspector → Add Component**，输入类名或完整类型名并选择脚本。列表显示继承 `Pitaya.Behaviour`、有无参构造函数的非抽象、非泛型顶层类。同名类会显示命名空间。也可以从 Project 将已编译的脚本拖到 Hierarchy 的目标实体或 Inspector。每个实体可挂多个脚本，同一个脚本可以重复挂载。每次挂载都有独立的实例，可通过各自的 **Script** 下拉框更换类型。
5. 要测试移动效果，给两个初始位置不同、没有动态刚体的 Cube 分别添加 `PlayerController`。点击 Play 后两个 Cube 会沿 X 轴正方向移动。暂停后移动停止，恢复后继续。Stop 会卸载脚本，场景保留运行结束时的位置。

### 在 Visual Studio 中编辑工作区脚本

首次打开工作区时，Editor 会在根目录补齐 `GameLogic.sln` 和 `GameLogic.csproj`。用 Visual Studio 打开这个 `GameLogic.sln` 即可获得 C# 补全和类型检查。工作区项目直接引用引擎目录的 `Pitaya.ScriptCore.dll`。移动引擎或工作区后，可在 **Preferences → External Tools → Regenerate project files** 更新引用。此操作不编译脚本，也不改写自建工程。

Visual Studio 和 Editor 都只编译 `Asset/Script/**/*.cs`，输出到工作区的 `lib/GameLogic.dll`。生成引擎时不会构建工作区脚本。默认工作区为 `exe/x64/Release/workspace`。首次生成 Release 版编辑器时，构建脚本会将 [示例脚本](Samples/Scripts) 复制到该工作区，跳过已有同名文件。后续构建不会恢复你删除的示例。请单独备份或版本管理自己的工作区，仓库默认忽略 `exe/`。

### 脚本中的输入、时间和 GameObject

脚本继承 `Pitaya.Behaviour` 后，从 `Awake` 开始就能使用 `gameObject`。`gameObject.name` 可读写，`gameObject.transform` 与原有的 `transform` 指向同一个变换。实体销毁或切换场景后，旧引用的 `gameObject.isValid` 和 `entity.isValid` 都会返回 `false`。

每个运行帧在输入采样后、脚本回调前，虚拟机分别调用 `Input` 和 `Time` 的私有同步方法，各更新一次缓存。脚本读取 `Input`、`Time.delta` 和 `Time.fixedDelta` 时直接使用 C# 缓存。同一帧内的多次 `FixedUpdate` 看到相同的按键状态，单次触发的操作建议放在 `Update`。原先直接调用 `Time.GetDelta()` 或 `Time.GetFixedDelta()` 的脚本需改用对应属性并重新编译。

| C# 接口 | 与 C++ 一致的含义 |
| --- | --- |
| `Input.GetKeyDown(KeyCode.D)` | 按住期间每帧为真，包含刚按下的那一帧 |
| `Input.GetKeyPressed(KeyCode.Space)` | 刚按下的那一帧为真 |
| `Input.GetKeyReleased(KeyCode.Mouse0)` | 刚松开鼠标左键的那一帧为真 |

将下面的脚本保存为 `KeyboardMover.cs` 并挂到一个没有动态刚体的实体上。按住 D 沿 X 轴移动，按空格回到局部原点。

```csharp
using Pitaya;

public sealed class KeyboardMover : Behaviour
{
    public void Update()
    {
        if (Input.GetKeyPressed(KeyCode.Space))
            gameObject.transform.localPosition = Vector3.zero;
        else if (Input.GetKeyDown(KeyCode.D))
            gameObject.transform.localPosition += Vector3.right * 5f * Time.delta;
    }
}
```

`gameObject.SetActive(false)` 会立即改变 `activeSelf`。`activeInHierarchy` 在 `GameWorld.LateUpdate` 处理父子层级后更新，脚本在下一次 `BeginFrame` 同步启停。停用后可从 Inspector 或其他仍在运行的脚本重新激活。

脚本 API 默认不保证线程安全。由 C# 调用方确保在主线程回调里访问 `GameObject`、`Entity`、`Transform`、`Input` 和 `Time`。需要后台计算时，先在主线程复制数值，再将计算结果安全地传回主线程，在 `Update` 中确认实体仍有效后写回。引擎保留场景和实体有效性检查，不检查调用线程。

---

## 📂 目录导航 (Project Map)

```text
Pitaya/
├── Application/				# 程序入口
├── Engine/						# 引擎层
├── Modules/					# 引擎子模块层
├── Tools/						# 工具层
├── Core/						# 核心层
├── ScriptCore/					# C# 引擎 API
├── Samples/Scripts/			# 默认工作区的 C# 示例源码
├── exe/						# 可执行程序输出目录
├── intermediate/				# 中间产物，如编译文件、临时文件等
├── library/					# 项目库文件
├── built-in/					# 内置资源文件
├── thirdparty/					# 第三方依赖与库文件
├── docs/						# 项目文档
├── README.md					# 项目说明文档
└── pitaya.sln					# VS Solution 解决方案文件
```

---

## 📅 路线图 (Roadmap)

- [x] **核心架构**：实现主逻辑线程与渲染线程的物理分离。
- [x] **通信机制**：全局解耦事件总线与指令队列系统。
- [x] **日志系统**：非阻塞式异步双缓冲日志系统。
- [x] **基础框架**：基于 Bootstrap 的子系统生命周期管理。
- [x] **资源管理**：基于 GUID 的异步资源加载与内存池管理。
- [x] **线程池与安全容器**：完成轻量级线程池与核心线程安全容器的封装。
- [ ] **脚本系统**：集成 Mono 运行时，完成 C# 脚本 API 绑定。
- [ ] **编辑器界面**：集成 ImGui 并构建实时场景树与属性查看器。
- [ ] **渲染增强**：引入延迟渲染管线 (Deferred Rendering) 与 PBR 环境光。

---

## 📄 许可证 (License)

本项目基于 **[MIT License](LICENSE)** 协议开源。你可以自由地在商业或非商业项目中引用、修改。


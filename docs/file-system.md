# Pitaya 文件系统

`Pitaya::IO::FileSystem` 由 Engine 管理，与 AssetHub 并列。`FileSystem::Initialize()` 建立挂载表，运行期间只读。退出时，`FileSystem::Shutdown()` 停止监听，已提交的后台任务仍可使用挂载路径。等后台任务退出、编辑器和资产模块清理完成，`FileSystem::Release()` 再清空挂载表。

| 虚拟前缀 | 物理目录 | 权限 |
| --- | --- | --- |
| `engine:/` | 可执行文件目录下的 `resource` | 只读 |
| `project:/` | 工作区的 `Asset/Resource` | 读写 |
| `script:/` | 工作区的 `Asset/Script` | 读写 |
| `scene:/` | 工作区的 `Asset/Scene` | 读写 |
| `cache:/` | 工作区的 `Library/Artifacts` | 读写 |
| `save:/` | 工作区的 `Save` | 读写 |

工作区默认位于程序旁的 `workspace`，传入项目标记文件时使用其父目录。`Pitaya::Core::GetExecutableDirectory()` 和 `Pitaya::Core::GetWorkspace()` 在首次调用时分别解析路径，后续返回常量引用。EXE 与各 DLL 分别缓存一次。内嵌的 RC 资源仍由 `LoadBuiltInRC` 读取。Project 面板从 `Asset` 展示目录，资产 GUID 只在 `Asset/Resource` 下注册。

## 模块分工

- `Core/Utils/ApplicationPaths.h` 查询并缓存可执行文件目录和工作区。Engine 用这两个目录初始化挂载表。
- `Core/Utils/Path.h` 提供物理路径规范化、比较、相对路径解析和 UTF-8 转换，只依赖标准库。
- `Core/Utils/File.h` 提供不依赖 Context 的文件读取和报告生成。配置导入在文件系统初始化前读取文本，再调用 `DeserializeFromString`。启动器和日志模块也可以直接生成文件。
- 业务模块包含 `IO/Common/FuncTable.h`。物理路径和虚拟路径的文件操作都通过 `FuncTable<FileSystem>` 进入模块。配置导出使用普通的文件写入流程。
- `IO/FileSystem.h` 定义模块及其内部类。`MountTable` 解析挂载路径并检查权限，私有的 `FileLocation` 只记录路径及可选文件源。`FileWatcher` 在主线程合并并发布变更。其私有结构体 `WatchContext` 在类内完整定义，Windows 的监听句柄、异步请求和缓冲区由平台宏隔离。
- `IO/FileSystem.cpp` 实现文件操作和 `FileWatcher` 的启动、轮询与停止。监听启用时才分配 `WatchContext`。Windows 上停止监听时，先取消并等待未完成的目录读取，再释放句柄和缓冲区。目录遍历同步调用访问函数，返回 `false` 会提前停止并返回 `ReadFailed`。
- `IO/Common/FileWriter.h` 保存单次写入的状态，并内联实现写入、提交和未提交时的清理。通过 `Pitaya::IO::OpenWrite(path, writer, mode)` 打开后，直接调用 `writer.Write(...)` 和 `writer.Commit()`。读写期间不要跨越文件源或文件系统的生命周期。

## 调用方式

```cpp
#include<IO/Common/FuncTable.h>

const auto& root = Pitaya::IO::GetRoot(Pitaya::IO::Directory::Project);
eastl::string source;
const auto status = Pitaya::IO::ReadText("project:/Shaders/Basic.vert", source);
```

- 用 `GetRoot` 获取目录。用 `ResolvePath` 解析带前缀的文件名，拒绝绝对后缀、未知前缀和 `..`。写入时传 `FileAccess::Write`。物理路径为显式主机访问，适用于外部场景对话框和编译工具。挂载规则不限制传入原生路径的代码。
- `TransformToVirtualPath` 把磁盘路径转回挂载路径。解析模型依赖时，`Pitaya::Core::ResolveRelativePath` 允许同一根目录内的父级相对引用。路径检查无法防止外部进程在验证与打开之间替换目录链接。
- `ReadText` 和 `ReadBinary` 可以限制最大字节数。大文件使用 `OpenRead` 和 `FileWriter` 流式传输。所有操作同步执行。耗时工作由调用方通过现有 TaskScheduler 调度。
- `WriteText`、`WriteBinary` 和 `FileWriter` 要求目标父目录已存在。`CreateNew` 独占发布，`Replace` 在关闭临时文件后替换目标，默认采用此模式。两者用同目录临时文件，未提交时自动清理。`Append` 直接追加，无法撤销。该接口不承诺断电持久性。

## 文件通知

编辑器通过 `MOUNT_SHOULDWATCHFILES_HOOK` 请求监听 `Asset` 目录。`FileSystem::Startup()` 在所有模块初始化完成后调用 `INVOKE_SHOULDWATCHFILES_HOOK`，默认关闭监听。Windows 下启用时会先启动异步目录通知，再由 AssetHub 扫描资源，这样扫描期间的修改也能被记录。

`Engine::BeginFrame()` 最先调用 `INVOKE_PREBEGINFRAME_HOOK`，随后同步文件变更并通知 AssetHub。编辑器在同帧的 `PreUpdate` 更新 Project 面板缓存并标记脚本变更。主线程可通过 `Pitaya::IO::GetFileChanges()` 读取，返回的 span 在下一次同步或停止监听时失效，后台任务需要复制路径。没有变更时无需扫描资产树。

连续写入合并后再通知，静默期为 75 ms，最长等待 300 ms。批次过大或系统缓冲区溢出时发布 `Rescan`。后台导入失败时保留已发布的版本。脚本编译遵守编辑器的自动编译选项和 Play 状态。监听不可用时仍能手动重导入，脚本和 Project 面板保留定期检查。

## 只读文件源

初始化时可通过 `FileMount` 将某个虚拟前缀交给自定义 `FileSource`。文件源接收挂载点内的相对路径，负责查询文件大小和按限制读取字节。文件系统不拥有该对象，调用方必须保证对象在文件系统释放前有效，且支持多个工作线程并发读取。

- `ReadText`、`ReadBinary`、`GetFileSize`、`IsFile` 和 `Exists` 支持自定义文件源。未命中的文件不会回退到磁盘。写入、`ResolvePath`、原生流和目录枚举仍要求物理文件系统。
- 着色器、STB 纹理和 Assimp 模型可以直接使用虚拟文件名。模型依赖允许在同一挂载点内通过 `../` 引用，独立传入的物理模型限制在其父目录内。
- 默认仍使用原生目录。资产注册、元数据、导入缓存和目录监听依赖磁盘。只读接口供后续包格式接入，目前没有实现打包工具和包内资产索引。

## 验证

构建 `Pitaya.sln` 的 Release x64 后，用临时工作区启动编辑器。在 `Asset` 目录下创建、修改、重命名和删除文件，确认 Project 面板更新。保存并重新打开场景，验证文件读写。退出编辑器后，确认工作区目录可以正常重命名。

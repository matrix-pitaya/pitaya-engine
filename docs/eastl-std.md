# Pitaya 中 EASTL 与 C++ 标准库的使用界限

**引擎内部的动态数组、关联容器和持有型字符串优先用 EASTL。通用工具、算法、并发和文件系统优先用 `std`。** 对接已有接口时，优先沿用接口接受的类型，减少复制和分配。

本约定适用于 Pitaya 的 C++ 业务代码。第三方库和外部接口保留各自的类型约定。

## 选型速查

| 场景 | 默认选择 | 项目示例或例外 |
| --- | --- | --- |
| 动态数组、连续缓冲区 | `eastl::vector<T>` | [SlotMap](../Core/Container/SlotMap.h) 的稠密存储、渲染命令和物理快照 |
| 哈希表、集合 | `eastl::unordered_map`、`eastl::unordered_set`、`eastl::set` | [物理刚体注册表](../Physics/Frontend/PhysicsSimulator.h)、[脚本类型缓存](../Runtime/Frontend/VirtualMachine.h) |
| 固定长度的数组成员 | `std::array<T, N>` | [输入状态](../Input/InputMonitor.h) 可以直接按帧赋值。函数内的局部数组保留原有写法 |
| 非持有的连续数据 | `std::span<const T>` | 物理模块通过 `span` 暴露快照，调用方无需复制整个容器 |
| 队列、双端队列 | `std::queue`、`std::deque` | [任务队列](../Task/TaskScheduler.h)、[控制台历史记录](../Editor/GUI/Panel/ConsolePanel.h) |
| 引擎内部文本 | 持有用 `eastl::string`，借用用 `eastl::string_view` | 任务名称、脚本类型名、日志消息 |
| 路径、文件流、YAML 和外部文本接口 | `std::filesystem::path`、`std::string`、`std::string_view` | [目录缓存](../Editor/GUI/Panel/ProjectPanel.h) 直接用路径做键，[YAML 子节点缓存](../Serialize/Backend/YAML/YAMLSerializeContext.h) 用 `std::string` 做键，两者都使用 `std::unordered_map` |
| 返回值、可选值、多种载荷 | `std::pair`、`std::optional`、`std::variant`、`std::visit` | [资产操作](../Render/Command/ResourceCommand.h) 用 `std::variant` 保存不同类型的载荷 |
| 回调与并发 | `std::function`、`std::atomic`、`std::mutex`、`std::condition_variable` | 任务回调用 `std::function`，模块 `FuncTable` 沿用现有函数指针签名 |
| 独占所有权 | `std::unique_ptr`、`std::make_unique` | [序列化工厂](../Serialize/Serializable.cpp) 返回独占的上下文。引擎模块仍按既有生命周期管理，传递内核时使用非持有指针 |
| 算法、转发、类型工具 | `std::sort`、`std::move`、`std::forward`、`std::initializer_list` 和标准类型特征 | [Renderer](../Render/Frontend/Renderer.h) 直接用 `std::sort` 排序 `eastl::vector` 中的索引 |

## 字符串与数据所有权

1. **只在调用期间读取**时，传递 `string_view` 或 `std::span<const T>`。视图只借用数据，源对象销毁或缓冲区重新分配后，原视图可能失效。
2. **跨帧、异步执行或长期缓存**时，让接收方持有数据，或确保底层存储在整个使用期间都有效。例如 [TaskScheduler::Job](../Task/TaskScheduler.h) 接收名称视图，再用 `eastl::string` 保存名称，避免任务执行时访问已销毁的临时字符串。
3. **已有目标类型**时，直接生成该类型。例如路径传给文件接口时保留 `std::filesystem::path`，同步写入 YAML 时可以传入 `guid.ToString().data()`，其指向的文本以空字符结尾。

[EASTL-STD-Transformer.h](../Core/Utils/EASTL-STD-Transformer.h) 只负责两套库之间的字符串和字符串视图转换，模板参数表示目标类型。返回视图时不复制字符，返回持有型字符串时会复制内容。

例如从配置读取脚本类型名时，[Script](../Runtime/Component/Script.h) 会把名称写入自己的固定缓冲区。传入视图即可，省去中间的 `eastl::string`。

```cpp
#include<Core/Utils/EASTL-STD-Transformer.h>
#include<Runtime/Component/Script.h>

bool SetScriptName(Pitaya::Runtime::Script& script, const std::string& name)
{
    const auto view = Pitaya::Core::STD2EASTL<eastl::string_view>(name);
    return script.SetScriptTypeName(view);
}
```

需要独立保存时使用 `Pitaya::Core::STD2EASTL<eastl::string>(name)`。反向转换使用 `Pitaya::Core::EASTL2STD<std::string_view>(value)` 或 `Pitaya::Core::EASTL2STD<std::string>(value)`。不要保存由 `path.string()` 等临时对象生成的视图。

### 字符串工具的输入与返回值

[`StringSource`](../Core/Utils/Type.h) 表示能提供字符串视图的源类型，包括两套库的字符串、字符串视图和窄字符 C 字符串。使用 [String.h](../Core/Utils/String.h) 时可以直接传入源类型。

| 调用 | 结果 |
| --- | --- |
| `ToLower(text)`，`text` 为可写的字符串左值或 `char[N]` | 原地修改，返回 `void` |
| `ToUpper(view)`，`view` 为任一库的字符串视图 | 返回新的 `eastl::string` |
| `ToLower<std::string>(text)` | 返回独立的 `std::string`，即使原文可写也保留原文 |
| `ToStringView<std::string_view>(text)` | 借用原有字符，不复制。省略模板参数时返回 `eastl::string_view`，禁止直接借用临时持有型字符串 |
| `CopyStringToCharArray(text, dest)` | 按目标数组容量截断并补 `\0`。目标为指针时使用 `CopyStringToBuffer(text, dest, size)` |

大小写转换逐字节调用 `std::tolower` 或 `std::toupper`。需要保留内嵌空字符时，用带长度的视图传入数据。

## 容器与接口的例外

- **哈希函数**　直接使用 EASTL 哈希容器时，保留容器支持的默认哈希。[ThreadSafeHashMap](../Core/Container/ThreadSafe/ThreadSafeHashMap.h) 等通用封装使用 [`DefaultHash<Key>`](../Core/Utils/Type.h)，在编译期优先选择可调用的 `std::hash<Key>`，否则回退到 `eastl::hash<Key>`。显式传入哈希器时使用调用方指定的类型。
- **混用两套类型**　容器和元素可以独立选择。例如 [ThreadSafeBidirectionalMap](../Core/Container/ThreadSafe/ThreadSafeBidirectionalMap.h) 用 `eastl::vector<std::pair<Key1, Key2>>` 返回键值对。只读接口能接收 `span` 时，直接传递原缓冲区。
- **枚举名称**　固定名称用 `GetXXXName(value)` 返回指向字符串字面量的 `const char*`。需要视图时用 [`StringViewType`](../Core/Utils/Type.h) 约束返回类型，`ToString(value)` 默认返回 `eastl::string_view`，`ToString<std::string_view>(value)` 返回标准库视图。示例见 [TextureAPI](../Import/Common/TextureAPI.h)。
- **对象内部缓存的文本**　[GUID::ToString](../Core/Identifier/GUID.h) 默认返回 `eastl::string_view`，也可以指定 `guid.ToString<std::string_view>()`。视图借用 GUID 内部的 36 个字符，赋值后内容会改变，对象销毁或容器迁移后视图可能失效。需要独立保存或从临时 GUID 取值时，显式调用 `ToString<eastl::string>()` 或 `ToString<std::string>()`。
- **动态生成的文本**　使用 `StringType` 返回持有型字符串，避免返回指向局部缓冲区的视图。
- **限定字符串所属的库**　`STDStringOrView` 接受 `std::string` 和 `std::string_view`，`EASTLStringOrView` 接受 `eastl::string` 和 `eastl::string_view`。两者都排除字符指针和数组。[跨库转换函数](../Core/Utils/EASTL-STD-Transformer.h) 使用这两个约束限定返回类型。

## 性能与构建

当前 [Release x64 配置](../Directory.Build.targets) 通过 `EASTL_USER_CONFIG_HEADER` 接入 [EASTLAllocator](../Core/Allocate/EASTL-Allocator.h)，由 mimalloc 分配内存。业务代码直接包含小写路径的头文件，例如 `#include<eastl/vector.h>`。

在 MSVC 19.44、EASTL 3.27、Release x64 下，`eastl::string` 对象占 24 字节，能内联保存 23 字节。`std::string` 对象占 32 字节，能内联保存 15 字节。这些数字随实现和构建配置变化。批量保存 20 字节名称时 EASTL 可以减少堆分配，临时拼接或调用标准库接口时 `std::string` 也可能更快。

为性能调整选型前，先检查重复转换、扩容和锁内复制，再用实际数据规模在 Release x64 下比较耗时和分配次数。优先优化完整调用流程。

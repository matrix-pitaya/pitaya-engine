# Pitaya C++ 命名规范

适用于引擎和编辑器新增或调整的 C++ 接口。第三方库、平台 API 和必须匹配外部签名的接口沿用各自的约定。

## 函数动词

**按调用产生的效果选择动词。** 读取属性用 `Get`，允许调用方直接修改内部缓冲区用 `Access`。两者都可以返回引用。

| 前缀 | 调用者可以预期的行为 | 示例 |
| --- | --- | --- |
| `Get` | 查询属性、当前值或只读视图。可以返回值、常量引用或视图 | `FileSystem::GetRoot()`、`FileSystem::GetFileChanges()` |
| `Access` | 借用可写对象或容器。模块仍持有它，调用时不清空内容 | `AssetHub::AccessResourceCommands()` |
| `Take` | 取走待处理的数据。成功后，原队列或请求槽中不再保留这些数据 | `Renderer::TakeResourceResults()`、`StateMachine::TakeGameplayRequest()` |
| `Acquire` | 取得资源的使用权，或接手待执行的工作。注明何时释放、归还或完成 | `ResourceDispatcher::AcquireCommands()` |
| `Peek` | 查看下一项，保留队列内容和读取位置 | 例如可将预览下一条命令的接口命名为 `PeekNextCommand()` |

区分 `Take` 和 `Acquire` 时，关注调用后的责任。取走一条请求并清空待处理位置用 `Take`。临时借用池中的资源用 `Acquire`，通常与 `Release` 配对。渲染线程的 `AcquireCommands()` 则在当前批次为空时接手下一批命令，由 `Execute()` 处理到完成。

其他常用动词按操作含义选择。写入属性用 `Set`，提交工作用 `Submit`，同步状态用 `Synchronize`。布尔查询用 `Is` 表示当前状态、`Has` 表示是否存在、`Should` 表示是否应执行，例如 `IsPaused()`、`HasPendingCommands()`、`ShouldRunGameplay()`。

## 资产和渲染之间的数据交接

[AssetHub](../Asset/AssetHub.h) 持有三个容器。[Engine](../Engine/Engine.cpp) 在主线程借用它们，由 [Renderer](../Render/Frontend/Renderer.h) 执行交接。

| AssetHub 接口 | 调用时机 | 谁改变容器内容 |
| --- | --- | --- |
| `AccessResourceCommands()` | `EndFrame` | `Renderer::SubmitResources()` 交接资源命令，提交后源容器为空 |
| `AccessRetiredMaterials()` | `EndFrame` | `Renderer::SubmitResources()` 处理待回收的材质 ID，随后清空列表 |
| `AccessResourceResults()` | `BeginFrame` | `Renderer::TakeResourceResults()` 把渲染回执移入这个队列，调用前队列必须为空，随后 `AssetHub::Synchronize()` 逐条消费 |

以 `Engine::BeginFrame()` 为例，先借用空队列，再取走回执，最后更新资产状态。

```cpp
const auto key = Pitaya::Core::PassKey<Pitaya::Engine::Engine>();
auto& results = this->modules.AssetHub->AccessResourceResults(key);
this->modules.Renderer->TakeResourceResults(key, results);
this->modules.AssetHub->Synchronize(key);
```

用 `auto&` 接收可写引用，避免复制容器。`PassKey` 限制调用权限，不提供线程同步。交接时按接口约定使用引用，避免把内部容器引用捕获到异步任务中。

## 标识符和回调

| 对象 | 写法 | 示例 |
| --- | --- | --- |
| 命名空间、类型、枚举值 | `PascalCase` | `Pitaya::Asset::AssetHub`、`GameplayRequest::Play` |
| 函数 | `PascalCase`，优先用动词开头 | `LoadAsset()`、`SubmitResources()` |
| 参数、局部变量、私有成员 | `camelCase` | `nativeWindow`、`retiredMaterials` |
| 公开数据字段、类内命名常量 | `PascalCase` | `ResourceCommand::Revision`、`FileSystem::MountTable::Mounts` |
| 宏 | 大写字母和下划线 | `MODULE`、`INVOKE_SHOULDRUNGAMEPLAY_HOOK` |

线程执行函数与静态入口按 `XXXThread` 和 `XXXThreadEntry` 成对命名。`RegisterThread()` 注册静态入口，入口将上下文转回模块指针，再调用对应的成员函数。例如 `RenderThreadEntry()` 将窗口参数转交给 `RenderThread()`，由后者执行渲染循环。

[Module](../Context/Common/Module.h) 和各模块的 `Factory`、`Callback` 按 `Create / Destroy`、`Initialize / Release`、`Startup / Shutdown` 成对排列。每个操作先写 `On<操作>Completed`，再写 `On<操作>Failed`。引擎实际执行顺序为 `Create → Initialize → Startup → Shutdown → Release → Destroy`。

[FuncTable](../Asset/Common/FuncTable.h) 的函数指针用 `On<操作>`，对应的转发函数用 `InvokeOn<操作>`。例如 `OnLoadMesh` 对应 `InvokeOnLoadMesh()`。

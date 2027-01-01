# Pitaya 资产管线

## 工作区和编辑器

把模型、贴图、材质和渲染目标放在工作区的 `Asset/Resource` 下。相对于这个目录的虚拟路径以 `project:/` 开头。编辑器的 Project 面板从 `Asset` 展示文件，脚本仍使用 `Asset/Script`。

引擎通过 [FileSystem](file-system.md) 解析挂载目录和读写文件。编辑器收到文件变化时，在主线程按 GUID 汇总需要更新的已加载资产，再交给任务线程导入。手动 Reimport 仍然可用。

首次加载工作区时，注册表扫描支持的文件。每个项目资产的 GUID 存在同名的 `.meta` 里，例如 `Chair.obj.meta`。**移动、改名、提交版本库时，把源文件和它的 .meta 一起处理。** 复制为独立资产时只复制源文件。启动时遇到重复 GUID 会隔离冲突记录，已有的异常元数据不会被覆盖。内建资源沿用固定 GUID。

| 操作 | 结果 |
| --- | --- |
| 把模型拖到 Scene | 创建带 MeshRenderer 的实体，默认放在原点 |
| 把模型拖到 Inspector 的 Mesh 字段 | 更换选中实体的模型 |
| 把 `.mat` 拖到 Material Override 的槽位或添加区域 | 覆盖对应材质，空槽沿用模型材质 |
| 把 `.rt` 拖到 Camera 的 Target | 使用该渲染目标 |
| 把 `.hdr` 拖到 Scene | 更新天空盒。可在 Scene 的 View 菜单恢复默认天空盒 |
| 在 Project 右键选择 Reimport | 请求重新导入。修改 `.mtl` 或 `.bin` 后，可通过此操作刷新已加载的关联模型 |
| 在编辑模式选择 File → Save Scene As 或 Open Scene | 保存或打开 `.scene` 文件，默认目录为 `Asset/Scene` |

场景使用 YAML，资产引用保存 GUID。加载先构造新场景，验证通过后才替换当前场景。未注册的非空 GUID、无效层级或格式错误会使加载失败。加载成功表示引用已建立，相关 GPU 资源仍可能在排队。场景读写限制为 256 层。场景切换会更新场景版本，脚本和物理回写都按版本区分实体。

场景保存当前编辑器支持的层级、元数据、变换、光源、相机、网格、材质覆盖、刚体、盒碰撞体和脚本类型绑定。脚本对象的运行时字段、物理句柄和 GPU 句柄不保存。当前需要显式打开场景，启动时仍创建默认场景。

## 主线程接口

```cpp
Pitaya::Core::GUID id;
if (Pitaya::Asset::GetAssetGUIDByPath("project:/Models/Chair.obj", id))
{
    auto request = Pitaya::Asset::RequestAsset<Pitaya::Asset::Mesh>(id,
        [](Pitaya::Asset::RequestState state, const auto& mesh)
        {
            if (state == Pitaya::Asset::RequestState::Completed && mesh.IsReady())
                Pitaya::Log::Info("Submeshes: {}", mesh->SubMeshs.size());
        });
}
```

- 用 `LoadAsset<T>` 获取共享引用。需要通知时使用 `RequestAsset<T>`。即使命中缓存，回调也由主线程在同步阶段派发。回调中追加的请求会留给下一轮。
- `AssetRequest::Cancel()` 取消当前订阅，其他订阅仍然有效。正常派发时回调可收到 `Cancelled`。引擎退出会丢弃尚未交付的回调。需要在回调里操作实体时，先校验场景版本和实体有效性。
- 长期持有 `AssetRef<T>`。在主线程按需调用 `Get()`，不要跨帧保留返回的裸指针。重载时 `GetState()` 表示最新尝试，`IsReady()` 表示当前是否还有可用版本。失败后可能同时看到 `Failed` 和 `IsReady() == true`。
- `ReloadAsset(id)` 刷新已加载条目及已知源文件依赖。首次加载仍用 `LoadAsset<T>`。编辑器的 Reimport 会处理首次加载。刷新由用户显式触发。
- 释放所有引用后，非内建资产进入回收候选。每帧最多检查 64 项，观察到零引用后至少等待 120 帧。对象仍被组件、依赖或请求持有时会保留。

## 线程和依赖

`AssetHub` 内部的 `AssetRegistry` 维护路径和 GUID 的映射，解析模型引用的材质。`AssetSourceIndex` 记录已加载资产使用的源文件，重导入时据此找出受影响的资产。`AssetRequests` 负责在主线程派发请求回调。

1. 主线程向 `AssetHub` 发起加载，内部的 `AssetCache` 按类型和 GUID 合并重复请求。同一纹理在不同材质槽中共享同一个条目。
2. TaskScheduler 执行文件读取、解码、依赖解析和缓存读写。计算源文件指纹和读写缓存产物的代码封装在 `AssetHub.cpp` 的 `AssetLoader` 内。工作线程只投递 CPU 结果。
3. Engine 在 BeginFrame 收取渲染回执并调用 AssetHub 的 Synchronize。此阶段独立于 Play 和暂停。CPU 结果按约 2 ms 的软预算接入，单项任务不能中途打断。
4. Engine 在 EndFrame 提交资源命令。AssetHub 的提交缓冲区和 ResourceDispatcher 的待处理、执行缓冲区各预留 64 条命令。待处理区为空时直接交换存储，有积压时按顺序移动追加，容量不足时自动扩容。渲染线程只在上一批执行完后接收下一批。
5. Renderer 在锁内交接缓冲区，释放锁并等待相关帧的栅栏后，ResourceDispatcher 通过 GraphicsDevice 创建或销毁资源。GraphicsRegistry 管理底层句柄。每次最多处理 5 条命令，软预算为 2 ms。每条命令执行后立即释放其导入数据，跨帧保留读取位置，整批完成后清空并复用容量。
6. 主线程校验版本后发布新数据，过期回执只触发回收。旧 GPU 资源的销毁经过渲染队列和帧栅栏。

启动时，Engine 先完成所有模块的 `Initialize()`。文件监听和线程池启动后，`AssetHub::Startup()` 再扫描资产、开放请求并加载内置资源。

退出时，Engine 先调用 `FileSystem::Shutdown()` 停止监听，再调用 `AssetHub::Shutdown()` 拒绝新的加载和重载，取消尚未派发的回调。已有资产仍可供脚本和场景清理使用。线程池等待已提交的任务结束，渲染线程排空已接收的命令。所有模块关闭后，Engine 按依赖顺序释放资源。图形设备释放后，`AssetHub::Release()` 清理缓存，随后 `FileSystem::Release()` 清空挂载表。

模型优先使用同目录下与材质同名的 `.mat`。缺失时按模型描述创建当前版本的内存材质，不会写回用户的文件。Shader 是材质的必需依赖。网格和贴图可以分批就绪，贴图按 PBR 槽位回退到白、黑或平面法线贴图。

## 贴图用途与导入缓存

二维纹理统一使用 `LoadAsset<Texture>(id)` 加载。每个 GUID 对应一套导入设置，材质槽只保存引用。新建贴图的 `.meta` 会写入默认设置。原有两行格式仍然有效，按默认设置导入。修改已有文件时，保留 `PitayaAsset 1` 和原 GUID 行，在后面添加下面的配置即可。

```yaml
Texture:
  Usage: Color
  GenerateMipmap: true
  Filter: Linear
  AddressMode: Repeat
```

- 底色和自发光贴图通常使用 `Color`（sRGB）。法线、金属度、粗糙度、环境遮蔽等数据贴图应设为 `Linear`。HDR 图像由解码器识别并保留浮点格式。
- `GenerateMipmap` 可选 `true` 或 `false`，`Filter` 可选 `Linear` 或 `Nearest`，`AddressMode` 可选 `Repeat` 或 `ClampToEdge`。
- 导入模型时，只有显式声明的法线槽会自动绑定法线。高度图不会当作切线空间法线使用。若 OBJ 将实际法线图写入 `map_Bump`，可在同名 `.mat` 的 `Textures.uNormalMap.GUID` 中指定该贴图，并将贴图的 `Usage` 设为 `Linear`。缺少法线贴图时使用平面法线。
- 贴图源文件和 `.meta` 都参与缓存指纹计算。启用监听后，修改配置会触发已加载贴图的重载。配置错误时保留上次成功发布的纹理，修正并保存即可重试。

`Library/Artifacts` 保存可重建的本地 CPU 产物，涵盖纹理、Cubemap、Shader、静态和蒙皮模型、天空盒。材质与渲染目标直接读取描述文件。缓存按 GUID、资源类型和输入内容指纹区分，版本、校验和或长度验证失败时自动重新导入。单个产物超过 512 MiB 时跳过缓存。旧指纹文件当前不会自动清理。关闭引擎后可删除该缓存目录来释放空间。

只有当缓存二进制布局不兼容，或导入逻辑改变导致相同输入的旧结果失效时，才需要由引擎开发者提升 `ArtifactCodec::Version`。修改源文件、贴图设置、渲染逻辑或普通业务代码都不需要改这个数字。它与 `.meta` 文件头的格式版本和运行时重载的 `Revision` 各自独立。

## 常驻材质池

`ResourceDispatcher` 持有私有成员 `materialPool`，渲染前端和后端通过 `GetMaterialPool()` 获取同一个池的引用。主线程在材质首次参与绘制时分配 SSBO 空间。同一个材质的多个实例或多个渲染通道共用一个字节偏移。标准 PBR 材质占 96 字节，更大的布局连续占用多个槽位。槽位 0 保存默认材质，六个纹理槽连回退贴图都不可用时会暂时使用默认颜色和粗糙度。

每帧只对每个可见材质检查一次参数和纹理句柄。首次使用、参数变化、贴图就绪或重载时才提交更新。渲染线程把快照中的纹理句柄转换成采样器 ID，再写入对应的 SSBO 区间。扩容时在 GPU 上复制旧数据，未变化的材质无需重新上传。

材质卸载或成功重载后，旧槽位在上一帧的 GPU 栅栏完成并交接下一帧后才可复用。重载失败时沿用原材质和原槽位。池按需扩容，空闲槽位可供相同大小的材质复用，运行时不会自动缩小缓冲区。

## 验证

先用 Visual Studio 构建 `Pitaya.sln` 的 Release x64，再从项目根目录执行以下命令。第二条命令会启动需要 OpenGL 4.6 的测试窗口，使用独立工作区，结束后自动关闭。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/RunAssetTests.ps1 All
powershell -NoProfile -ExecutionPolicy Bypass -File tests/integration/RunAssetSmoke.ps1
```

测试工作区位于 `intermediate/AssetTests`。RequestTests 会故意触发一次回调异常，RegistryTests 会构造无效及重复元数据，用于验证后续工作仍能继续。

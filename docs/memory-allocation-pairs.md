# Pitaya 内存分配与释放配对

**按分配来源选择释放接口。持有所有权的一方在最后一次使用后释放一次。** 跨模块传递指针时，要明确调用方是在借用还是接管所有权。

## 配对速查

| 申请或创建 | 释放或销毁 | 要点 |
| --- | --- | --- |
| `Pitaya::Core::Allocate(size)` | `Pitaya::Core::Free(ptr)` | 原始内存，由 mimalloc 分配 |
| `Pitaya::Core::AllocateAligned(size, alignment)` | `Pitaya::Core::FreeAligned(ptr, alignment)` | 传入申请时使用的对齐值 |
| `Pitaya::Core::New<T>(...)` | `Pitaya::Core::Delete(ptr)` | 保留原始对象指针和具体类型，由 `Delete` 调用析构函数并释放内存 |
| `PITAYA_NEW(T, ...)` | `PITAYA_DELETE(ptr)` | 与宏对应的销毁接口，同样使用原始对象指针和具体类型 |
| `ObjectPool<T>::Get()` | 同一个对象池的 `Release(ptr)` | 归还给池，由对象池管理存储 |
| `malloc`、`calloc`、`realloc` 返回的有效指针 | `free(ptr)` | 使用对应的 CRT。`realloc` 成功后由返回值代表当前内存块 |
| `new T`、`new T[n]` | 分别用 `delete ptr`、`delete[] ptr` | 保留单对象和数组的配对 |
| `mi_malloc`、`mi_calloc`、`mi_realloc` 返回的有效指针 | `mi_free(ptr)` | 使用同一套 mimalloc 实例 |
| `HeapAlloc(heap, ...)` | `HeapFree(heap, 0, ptr)` | 使用同一个 Windows 堆句柄 |
| `VirtualAlloc(...)` 保留的区域 | `VirtualFree(base, 0, MEM_RELEASE)` | 释放整段区域时传入最初保留区域的基址，大小参数为 `0` |
| `stbi_load(...)` | `stbi_image_free(ptr)` | 调用库提供的释放接口 |
| `mono_gchandle_new(...)` | `mono_gchandle_free(handle)` | 释放 GC 句柄，托管对象仍由 Mono GC 回收 |

项目实现见 [Allocate.h](../Core/Allocate/Allocate.h)、[ObjectPool.h](../Core/Container/ObjectPool.h) 和 [StbImageTextureImporter.cpp](../Import/TextureImporter/Backend/StbImage/StbImageTextureImporter.cpp)。Windows 参数见 [HeapFree 文档](https://learn.microsoft.com/en-us/windows/win32/api/heapapi/nf-heapapi-heapfree) 和 [VirtualFree 文档](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualfree)。

## CRT 重定向与 Mono

Windows Release x64 启用 mimalloc 重定向时，走动态 CRT 的 `malloc/free` 等调用会进入 mimalloc，源码继续使用原来的 CRT 配对。直接调用 `HeapAlloc` 或 `VirtualAlloc` 会绕过这个入口。 [mimalloc Windows 重定向文档](https://github.com/microsoft/mimalloc/blob/v3.2.8/readme.md#dynamic-override-on-windows)

Mono 原生代码调用动态 CRT 时走同样的重定向路径。C# `new` 和 `mono_object_new()` 创建的对象由 SGen 管理。Pitaya 保留 `mono_gchandle_new()` 返回的句柄，在卸载脚本域前释放尚存的句柄。 [MonoVirtualMachine.cpp](../Runtime/Backend/Mono/MonoVirtualMachine.cpp) [Mono SGen 文档](https://www.mono-project.com/docs/advanced/garbage-collector/sgen/)

## 跨 DLL 的所有权

- **借用指针**　调用方在约定的有效期内使用。比如 `Module::GetKernel()` 返回的内核由模块工厂创建和销毁。
- **移交所有权**　创建方提供配对的销毁接口，接管的一方在用完后调用它。例如 Engine 创建对象并交给 Editor 时，由 Editor 调用 Engine 提供的销毁函数。销毁前先结束仍在使用对象的异步工作。 [Module.h](../Context/Common/Module.h)

## 对象与底层存储的生命周期

`std::construct_at` 在已有存储上构造对象，`std::destroy_at` 调用对象的析构函数。底层存储由其所有者按原有分配方式回收。比如 Mono 后端在 `backendStorage` 中构造 `MonoVirtualMachineContext`，释放时用 `Core::Delete()` 销毁它持有的虚拟机，再用 `std::destroy_at()` 结束 Context 的生命周期。 [MonoVirtualMachine.cpp](../Runtime/Backend/Mono/MonoVirtualMachine.cpp)

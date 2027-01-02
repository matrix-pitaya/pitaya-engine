#include<Engine/Engine.h>
#include<Task/TaskScheduler.h>
#include<Log/Logger.h>
#include<Thread/ThreadTracker.h>
#include<Graphic/GraphicsDevice.h>
#include<Time/Chronometer.h>
#include<Input/InputMonitor.h>
#include<Event/EventDispatcher.h>
#include<IO/FileSystem.h>
#include<Config/Configurator.h>
#include<Window/Frontend/Window.h>
#include<Physics/Frontend/PhysicsSimulator.h>
#include<Physics/Specific/BodyDescription.h>
#include<Asset/AssetHub.h>
#include<Render/Frontend/Renderer.h>
#include<Render/RenderPipeline.h>
#include<Runtime/Frontend/VirtualMachine.h>
#include<Runtime/GameWorld.h>
#include<Runtime/GameScene.h>
#include<Runtime/Component/Transform.h>
#include<Runtime/Component/MeshRenderer.h>
#include<Runtime/Component/Camera.h>
#include<Runtime/Component/MaterialOverride.h>
#include<Runtime/Component/Disabled.h>
#include<Runtime/Component/Light.h>
#include<Runtime/Component/BoxCollider.h>
#include<Runtime/Component/Parent.h>
#include<Runtime/Component/RigidBody.h>
#include<Hook/def.h>
#include<Core/Utils/ApplicationPaths.h>

#include<eastl/string_view.h>
#include<array>
#include<functional>
#include<utility>
#include<cstddef>
#include<cstdint>

namespace
{
#pragma region IO
    std::span<const Pitaya::IO::FileChange> ENGINE_CALL OnGetFileChanges()
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->GetFileChanges();
    }
    const std::filesystem::path& ENGINE_CALL OnGetRoot(Pitaya::IO::Directory directory)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->GetRoot(directory);
    }
    std::filesystem::path ENGINE_CALL OnGetNativePath(const std::filesystem::path& path, Pitaya::IO::FileAccess access)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->GetNativePath(path, access);
    }
    std::filesystem::path ENGINE_CALL OnResolvePath(const std::filesystem::path& path, Pitaya::IO::FileAccess access)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->ResolvePath(path, access);
    }
    bool ENGINE_CALL OnTransformToVirtualPath(const std::filesystem::path& path, const std::filesystem::path& base, std::filesystem::path& result)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->TransformToVirtualPath(path, base, result);
    }
    bool ENGINE_CALL OnExists(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->Exists(path);
    }
    bool ENGINE_CALL OnIsFile(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->IsFile(path);
    }
    bool ENGINE_CALL OnIsDirectory(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->IsDirectory(path);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnGetFileSize(const std::filesystem::path& path, uintmax_t& size)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->GetFileSize(path, size);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnGetLastWriteTime(const std::filesystem::path& path, std::filesystem::file_time_type& time)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->GetLastWriteTime(path, time);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnCreateDirectories(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->CreateDirectories(path);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnCopyFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->CopyFileTo(source, target, replace);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnMoveFileTo(const std::filesystem::path& source, const std::filesystem::path& target, bool replace)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->MoveFileTo(source, target, replace);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnRemoveFile(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->RemoveFile(path);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnEnumerateDirectory(const std::filesystem::path& path, bool recursive, std::filesystem::directory_options options,
        void* context, bool (*visit)(void*, const std::filesystem::directory_entry&))
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->EnumerateDirectory(path, recursive, options, context, visit);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnOpenRead(const std::filesystem::path& path, std::ifstream& stream, bool atEnd)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->OpenRead(path, stream, atEnd);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnOpenWrite(const std::filesystem::path& path, Pitaya::IO::FileWriter& writer, Pitaya::IO::FileWriteMode mode)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->OpenWrite(path, writer, mode);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnReadBinary(const std::filesystem::path& path, eastl::vector<std::byte>& data, size_t limit)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->Read(path, data, limit);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnReadText(const std::filesystem::path& path, std::string& text, size_t limit)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->Read(path, text, limit);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnReadEASTLText(const std::filesystem::path& path, eastl::string& text, size_t limit)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->Read(path, text, limit);
    }
    Pitaya::IO::FileResult ENGINE_CALL OnWriteBinary(const std::filesystem::path& path, std::span<const std::byte> data, Pitaya::IO::FileWriteMode mode)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::IO::FileSystem>()->WriteBinary(path, data, mode);
    }
#pragma endregion


#pragma region Time
    float ENGINE_CALL Ondelta() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Time::Chronometer>()->Getdelta();
    }
    float ENGINE_CALL OnFixedDelta() noexcept
    {
        return Pitaya::Physics::PhysicsSimulator::FixedTimestep;
    }
    float ENGINE_CALL OnUnscaledDelta() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Time::Chronometer>()->GetUnscaledDelta();
    }
    float ENGINE_CALL OnTimeScale() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Time::Chronometer>()->GetTimeScale();
    }
    float ENGINE_CALL OnFramerate() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Time::Chronometer>()->GetFramerate();
    }
    double ENGINE_CALL OnSeconds() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Time::Chronometer>()->Seconds();
    }
    int64_t ENGINE_CALL OnMilliseconds() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Time::Chronometer>()->Milliseconds();
    }
#pragma endregion


#pragma region Log
    void ENGINE_CALL OnLog(Pitaya::Log::LogLevel level, eastl::string_view info) noexcept
    {
        Pitaya::Engine::Context::Instance().GetModule<Pitaya::Log::Logger>()->Write(level, info);
    }
#pragma endregion


#pragma region Thread
    Pitaya::Core::Thread::Identifier ENGINE_CALL OnRegisterThread(Pitaya::Thread::ThreadType type, eastl::string_view name, void(*entry)(void*, void*), void* context, void* args)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Thread::ThreadTracker>()->RegisterThread(type, name, entry, context, args);
    }
    bool ENGINE_CALL OnJoinThread(Pitaya::Core::Thread::Identifier id) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Thread::ThreadTracker>()->JoinThread(id);
    }
    bool ENGINE_CALL OnUnregisterThread(Pitaya::Core::Thread::Identifier id) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Thread::ThreadTracker>()->UnregisterThread(id);
    }
    eastl::string_view ENGINE_CALL OnGetThreadName(Pitaya::Core::Thread::Identifier id) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Thread::ThreadTracker>()->GetThreadName(id);
    }
    eastl::string_view ENGINE_CALL OnGetCurrentThreadName() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Thread::ThreadTracker>()->GetCurrentThreadName();
    }
    bool ENGINE_CALL OnGetThreadIsRunning(Pitaya::Core::Thread::Identifier id) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Thread::ThreadTracker>()->GetThreadIsRunning(id);
    }
    bool ENGINE_CALL OnGetIsInThread(Pitaya::Thread::ThreadType type) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Thread::ThreadTracker>()->GetIsInThread(type);
    }
#pragma endregion


#pragma region Event
    Pitaya::Event::EventToken ENGINE_CALL OnSubscribe(Pitaya::Event::EventType type, void (*OnCallBack)(void*, Pitaya::Event::Event), void* listener) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Event::EventDispatcher>()->Subscribe(type, OnCallBack, listener);
    }
    bool ENGINE_CALL OnUnSubscribe(Pitaya::Event::EventToken eventToken) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Event::EventDispatcher>()->UnSubscribe(eventToken);
    }
    void ENGINE_CALL OnEmit(Pitaya::Event::Event event) noexcept
    {
        Pitaya::Engine::Context::Instance().GetModule<Pitaya::Event::EventDispatcher>()->Emit(event);
    }
#pragma endregion


#pragma region Input
    bool ENGINE_CALL OnGetKeyDown(Pitaya::Input::KeyCode keyCode) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Input::InputMonitor>()->GetKeyDown(keyCode);
    }
    bool ENGINE_CALL OnGetKeyPressed(Pitaya::Input::KeyCode keyCode) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Input::InputMonitor>()->GetKeyPressed(keyCode);
    }
    bool ENGINE_CALL OnGetKeyReleased(Pitaya::Input::KeyCode keyCode) noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Input::InputMonitor>()->GetKeyReleased(keyCode);
    }
    const std::array<uint8_t, Pitaya::Input::KeyCodeCount>& ENGINE_CALL OnGetKeyStates() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Input::InputMonitor>()->GetKeyStates();
    }
#pragma endregion


#pragma region Task
    void ENGINE_CALL OnPostJob(std::function<void()> func, eastl::string_view name, bool trace) noexcept
    {
        Pitaya::Engine::Context::Instance().GetModule<Pitaya::Task::TaskScheduler>()->PostJob(std::move(func), name, trace);
    }
#pragma endregion


#pragma region Asset
    Pitaya::Asset::AssetRef<Pitaya::Asset::Texture> ENGINE_CALL OnLoadTexture(const Pitaya::Core::GUID& guid)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->LoadAsset<Pitaya::Asset::Texture>(guid);
    }
    Pitaya::Asset::AssetRef<Pitaya::Asset::Shader> ENGINE_CALL OnLoadShader(const Pitaya::Core::GUID& guid)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->LoadAsset<Pitaya::Asset::Shader>(guid);
    }
    Pitaya::Asset::AssetRef<Pitaya::Asset::Mesh> ENGINE_CALL OnLoadMesh(const Pitaya::Core::GUID& guid)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->LoadAsset<Pitaya::Asset::Mesh>(guid);
    }
    Pitaya::Asset::AssetRef<Pitaya::Asset::Material> ENGINE_CALL OnLoadMaterial(const Pitaya::Core::GUID& guid)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->LoadAsset<Pitaya::Asset::Material>(guid);
    }
    Pitaya::Asset::AssetRef<Pitaya::Asset::RenderTarget> ENGINE_CALL OnLoadRenderTarget(const Pitaya::Core::GUID& guid)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->LoadAsset<Pitaya::Asset::RenderTarget>(guid);
    }
    Pitaya::Asset::AssetRef<Pitaya::Asset::SkyBox> ENGINE_CALL OnLoadSkyBox(const Pitaya::Core::GUID& guid)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->LoadAsset<Pitaya::Asset::SkyBox>(guid);
    }
    template<AssetType T>
    const T* ENGINE_CALL OnFindBuiltIn(const Pitaya::Core::GUID& guid)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->FindBuiltIn<T>(guid);
    }
    bool ENGINE_CALL OnGetAssetPathByGUID(const Pitaya::Core::GUID& guid, std::filesystem::path& out)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->GetAssetPathByGUID(guid, out);
    }
    bool ENGINE_CALL OnGetAssetGUIDByPath(const std::filesystem::path& path, Pitaya::Core::GUID& out)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->GetAssetGUIDByPath(path, out);
    }
    bool ENGINE_CALL OnReloadAsset(const Pitaya::Core::GUID& id)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->ReloadAsset(id);
    }
    bool ENGINE_CALL OnRegisterAssetFile(const std::filesystem::path& inputPath, const std::filesystem::path& basePath, std::filesystem::path& out_virtualpath, Pitaya::Core::GUID& out_guid)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->RegisterAssetFile(inputPath, basePath, out_virtualpath, out_guid);
    }
    void ENGINE_CALL OnTrackRequest(Pitaya::Asset::AssetRequest request, std::function<Pitaya::Asset::AssetStatus()> status)
    {
        Pitaya::Engine::Context::Instance().GetModule<Pitaya::Asset::AssetHub>()->Track(std::move(request), std::move(status));
    }
#pragma endregion


#pragma region Config
    Pitaya::Render::API ENGINE_CALL OnGetRenderAPI() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Config::Configurator>()->GetRenderAPI();
    }
    bool ENGINE_CALL OnGetEnableVSync() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Config::Configurator>()->GetEnableVSync();
    }
    Pitaya::Graphic::FrameBufferSpecification OnGetMainSceneSpec() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Config::Configurator>()->GetMainSceneSpec();
    }
    Pitaya::Graphic::FrameBufferSpecification OnGetMainPingPongSpec() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Config::Configurator>()->GetMainPingPongSpec();
    }
    Pitaya::Graphic::FrameBufferSpecification OnGetMainFinalSpec() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Config::Configurator>()->GetMainFinalSpec();
    }
#pragma endregion


#pragma region Window
    void* ENGINE_CALL OnGetNativeWindow()
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Window::Window>()->GetNativeWindow();
    }
    glm::uvec2 ENGINE_CALL OnGetWindowSize()
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Window::Window>()->GetWindowSize();
    }
#pragma endregion


#pragma region Graphic
    void ENGINE_CALL OnDestroyAllGPUResource()
    {
        Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->DestroyAllGPUResource();
    }

    bool ENGINE_CALL OnLinkVertexArray(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle vaoHandle,
        Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle vboHandle, Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle eboHandle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->LinkVertexArray(vaoHandle, vboHandle, eboHandle);
    }

    Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle ENGINE_CALL OnCreateVertexArray()
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::VertexArray>();
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle ENGINE_CALL OnCreateVertexBuffer(const float* vertices, uint32_t size, Pitaya::Graphic::BufferLayout layout)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::VertexBuffer>(vertices, size, layout);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle ENGINE_CALL OnCreateIndexBuffer(const uint32_t* indices, uint32_t count)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::IndexBuffer>(indices, count);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle ENGINE_CALL OnCreateShaderVF(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::Shader>(vertexSource, vertexSize, fragmentSource, fragmentSize);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle ENGINE_CALL OnCreateShaderVFG(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize, const char* geometrySource, size_t geometrySize)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::Shader>(vertexSource, vertexSize, fragmentSource, fragmentSize, geometrySource, geometrySize);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle ENGINE_CALL OnCreateTexture2D(const void* data, int width, int height, Pitaya::Graphic::PixelFormat format, bool isGenerateMipmap, bool isNearest, Pitaya::Graphic::Texture2D::AddressMode addressMode)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::Texture2D>(data, width, height, format, isGenerateMipmap, isNearest, addressMode);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle ENGINE_CALL OnCreateTextureCubemap(const void** datas, const int* widths, const int* heights, Pitaya::Graphic::PixelFormat format, bool isGenerateMipmap, bool isNearest)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::TextureCubemap>(datas, widths, heights, format, isGenerateMipmap, isNearest);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle ENGINE_CALL OnCreateEmptyTextureCubemap(int size, int mipLevels, Pitaya::Graphic::PixelFormat format)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::TextureCubemap>(size, mipLevels, format);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle ENGINE_CALL OnCreateTexture2DArray(int width, int height, int layers, Pitaya::Graphic::PixelFormat format)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::Texture2DArray>(width, height, layers, format);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle ENGINE_CALL OnCreateUniformBuffer(uint32_t size, uint32_t bindingPoint)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::UniformBuffer>(size, bindingPoint);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle ENGINE_CALL OnCreateFrameBuffer(const Pitaya::Graphic::FrameBufferSpecification& spec)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::FrameBuffer>(spec);
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle ENGINE_CALL OnCreateEmptyFrameBuffer()
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::FrameBuffer>();
    }
    Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle ENGINE_CALL OnCreateShaderStorageBuffer(uint32_t size, uint32_t bindingPoint)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Create<Pitaya::Graphic::ShaderStorageBuffer>(size, bindingPoint);
    }

    bool ENGINE_CALL OnDestroyVertexArray(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::VertexArray>(handle);
    }
    bool ENGINE_CALL OnDestroyVertexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::VertexBuffer>(handle);
    }
    bool ENGINE_CALL OnDestroyIndexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::IndexBuffer>(handle);
    }
    bool ENGINE_CALL OnDestroyShader(Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::Shader>(handle);
    }
    bool ENGINE_CALL OnDestroyTexture2D(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::Texture2D>(handle);
    }
    bool ENGINE_CALL OnDestroyTextureCubemap(Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::TextureCubemap>(handle);
    }
    bool ENGINE_CALL OnDestroyTexture2DArray(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::Texture2DArray>(handle);
    }
    bool ENGINE_CALL OnDestroyUniformBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::UniformBuffer>(handle);
    }
    bool ENGINE_CALL OnDestroyFrameBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::FrameBuffer>(handle);
    }
    bool ENGINE_CALL OnDestroyShaderStorageBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle handle)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Destroy<Pitaya::Graphic::ShaderStorageBuffer>(handle);
    }

    bool ENGINE_CALL OnGetVertexArray(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle handle, Pitaya::Graphic::VertexArray& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::VertexArray>(handle, outItem);
    }
    bool ENGINE_CALL OnGetVertexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle handle, Pitaya::Graphic::VertexBuffer& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::VertexBuffer>(handle, outItem);
    }
    bool ENGINE_CALL OnGetIndexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle handle, Pitaya::Graphic::IndexBuffer& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::IndexBuffer>(handle, outItem);
    }
    bool ENGINE_CALL OnGetShader(Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle handle, Pitaya::Graphic::Shader& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::Shader>(handle, outItem);
    }
    bool ENGINE_CALL OnGetTexture2D(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle handle, Pitaya::Graphic::Texture2D& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::Texture2D>(handle, outItem);
    }
    bool ENGINE_CALL OnGetTextureCubemap(Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle handle, Pitaya::Graphic::TextureCubemap& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::TextureCubemap>(handle, outItem);
    }
    bool ENGINE_CALL OnGetTexture2DArray(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle handle, Pitaya::Graphic::Texture2DArray& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::Texture2DArray>(handle, outItem);
    }
    bool ENGINE_CALL OnGetUniformBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle handle, Pitaya::Graphic::UniformBuffer& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::UniformBuffer>(handle, outItem);
    }
    bool ENGINE_CALL OnGetFrameBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle handle, Pitaya::Graphic::FrameBuffer& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::FrameBuffer>(handle, outItem);
    }
    bool ENGINE_CALL OnGetShaderStorageBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle handle, Pitaya::Graphic::ShaderStorageBuffer& outItem)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Graphic::GraphicsDevice>()->Get<Pitaya::Graphic::ShaderStorageBuffer>(handle, outItem);
    }
#pragma endregion


#pragma region GameWorld
    bool ENGINE_CALL OnSaveScene(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Runtime::GameWorld>()->SaveScene(path);
    }
    bool ENGINE_CALL OnLoadScene(const std::filesystem::path& path)
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Runtime::GameWorld>()->LoadScene(path);
    }
    std::pair<Pitaya::Runtime::GameScene*, uint32_t> ENGINE_CALL OnGetActiveSceneAndVersion() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Runtime::GameWorld>()->GetActiveSceneAndVersion();
    }
#pragma endregion


#pragma region VirtualMachine
    Pitaya::Runtime::ManagedMemoryStats ENGINE_CALL OnGetManagedMemoryStats() noexcept
    {
        return Pitaya::Engine::Context::Instance().GetModule<Pitaya::Runtime::VirtualMachine>()->GetManagedMemoryStats();
    }
#pragma endregion
}

int Pitaya::Engine::Engine::Execute(int argc, char** argv)
{
    if (!Initialize())
        return -1;

    while (IsRunning())
    {
        BeginFrame();
        FixedUpdate();
        Update();
        LateUpdate();
        Render();
        EndFrame();
        FrameSync();
    }

    Release();
    return 0;
}
void Pitaya::Engine::Engine::Terminate()
{
    Release();
}

bool Pitaya::Engine::Engine::Initialize()
{
    // bind the context before any module or worker uses it.
    Pitaya::Engine::Context::Instance().resolve = &Pitaya::Engine::Engine::Resolver::Invoke;

    // inject functables
    do
    {
#pragma region IO
        this->funcTables.FileSystem.OnGetFileChanges = OnGetFileChanges;
        this->funcTables.FileSystem.OnGetRoot = OnGetRoot;
        this->funcTables.FileSystem.OnGetNativePath = OnGetNativePath;
        this->funcTables.FileSystem.OnResolvePath = OnResolvePath;
        this->funcTables.FileSystem.OnTransformToVirtualPath = OnTransformToVirtualPath;
        this->funcTables.FileSystem.OnExists = OnExists;
        this->funcTables.FileSystem.OnIsFile = OnIsFile;
        this->funcTables.FileSystem.OnIsDirectory = OnIsDirectory;
        this->funcTables.FileSystem.OnGetFileSize = OnGetFileSize;
        this->funcTables.FileSystem.OnGetLastWriteTime = OnGetLastWriteTime;
        this->funcTables.FileSystem.OnCreateDirectories = OnCreateDirectories;
        this->funcTables.FileSystem.OnCopyFileTo = OnCopyFileTo;
        this->funcTables.FileSystem.OnMoveFileTo = OnMoveFileTo;
        this->funcTables.FileSystem.OnRemoveFile = OnRemoveFile;
        this->funcTables.FileSystem.OnEnumerateDirectory = OnEnumerateDirectory;
        this->funcTables.FileSystem.OnOpenRead = OnOpenRead;
        this->funcTables.FileSystem.OnOpenWrite = OnOpenWrite;
        this->funcTables.FileSystem.OnReadBinary = OnReadBinary;
        this->funcTables.FileSystem.OnReadText = OnReadText;
        this->funcTables.FileSystem.OnReadEASTLText = OnReadEASTLText;
        this->funcTables.FileSystem.OnWriteBinary = OnWriteBinary;
#pragma endregion

#pragma region Asset
		// inject asset functables
        this->funcTables.AssetHub.OnLoadTexture = OnLoadTexture;
        this->funcTables.AssetHub.OnLoadShader = OnLoadShader;
        this->funcTables.AssetHub.OnLoadMesh = OnLoadMesh;
        this->funcTables.AssetHub.OnLoadMaterial = OnLoadMaterial;
        this->funcTables.AssetHub.OnLoadRenderTarget = OnLoadRenderTarget;
        this->funcTables.AssetHub.OnLoadSkyBox = OnLoadSkyBox;
        this->funcTables.AssetHub.OnFindBuiltInTexture = OnFindBuiltIn<Pitaya::Asset::Texture>;
        this->funcTables.AssetHub.OnFindBuiltInShader = OnFindBuiltIn<Pitaya::Asset::Shader>;
        this->funcTables.AssetHub.OnFindBuiltInMesh = OnFindBuiltIn<Pitaya::Asset::Mesh>;
        this->funcTables.AssetHub.OnFindBuiltInMaterial = OnFindBuiltIn<Pitaya::Asset::Material>;
        this->funcTables.AssetHub.OnFindBuiltInRenderTarget = OnFindBuiltIn<Pitaya::Asset::RenderTarget>;
        this->funcTables.AssetHub.OnFindBuiltInSkyBox = OnFindBuiltIn<Pitaya::Asset::SkyBox>;
        this->funcTables.AssetHub.OnGetAssetPathByGUID = OnGetAssetPathByGUID;
        this->funcTables.AssetHub.OnGetAssetGUIDByPath = OnGetAssetGUIDByPath;
        this->funcTables.AssetHub.OnRegisterAssetFile = OnRegisterAssetFile;
        this->funcTables.AssetHub.OnReloadAsset = OnReloadAsset;
        this->funcTables.AssetHub.OnTrackRequest = OnTrackRequest;
#pragma endregion


#pragma region Time
		// inject time functables
        this->funcTables.Chronometer.Ondelta = Ondelta;
        this->funcTables.Chronometer.OnFixedDelta = OnFixedDelta;
        this->funcTables.Chronometer.OnUnscaledDelta = OnUnscaledDelta;
        this->funcTables.Chronometer.OnTimeScale = OnTimeScale;
        this->funcTables.Chronometer.OnFramerate = OnFramerate;
        this->funcTables.Chronometer.OnMilliseconds = OnMilliseconds;
        this->funcTables.Chronometer.OnSeconds = OnSeconds;
#pragma endregion


#pragma region Log
		// inject log functables
        this->funcTables.Logger.OnLog = OnLog;
#pragma endregion


#pragma region Thread
		// inject thread functables
        this->funcTables.ThreadTracker.OnRegisterThread = OnRegisterThread;
        this->funcTables.ThreadTracker.OnJoinThread = OnJoinThread;
        this->funcTables.ThreadTracker.OnUnregisterThread = OnUnregisterThread;
        this->funcTables.ThreadTracker.OnGetThreadName = OnGetThreadName;
        this->funcTables.ThreadTracker.OnGetCurrentThreadName = OnGetCurrentThreadName;
        this->funcTables.ThreadTracker.OnGetThreadIsRunning = OnGetThreadIsRunning;
        this->funcTables.ThreadTracker.OnGetIsInThread = OnGetIsInThread;
#pragma endregion


#pragma region Event
		// inject event functables
        this->funcTables.EventDispatcher.OnSubscribe = OnSubscribe;
        this->funcTables.EventDispatcher.OnUnSubscribe = OnUnSubscribe;;
        this->funcTables.EventDispatcher.OnEmit = OnEmit;
#pragma endregion


#pragma region Input
		// inject input functables
        this->funcTables.InputMonitor.OnGetKeyDown = OnGetKeyDown;
        this->funcTables.InputMonitor.OnGetKeyPressed = OnGetKeyPressed;
        this->funcTables.InputMonitor.OnGetKeyReleased = OnGetKeyReleased;
        this->funcTables.InputMonitor.OnGetKeyStates = OnGetKeyStates;
#pragma endregion


#pragma region Task
		// inject task functables
        this->funcTables.TaskScheduler.OnPostJob = OnPostJob;
#pragma endregion


#pragma region Config
		// inject config functables
        this->funcTables.Configurator.OnGetRenderAPI = OnGetRenderAPI;
        this->funcTables.Configurator.OnGetEnableVSync = OnGetEnableVSync;
        this->funcTables.Configurator.OnGetMainSceneSpec = OnGetMainSceneSpec;
        this->funcTables.Configurator.OnGetMainPingPongSpec = OnGetMainPingPongSpec;
        this->funcTables.Configurator.OnGetMainFinalSpec = OnGetMainFinalSpec;
#pragma endregion


#pragma region Window
		// inject window functables
        this->funcTables.Window.OnGetNativeWindow = OnGetNativeWindow;
        this->funcTables.Window.OnGetWindowSize = OnGetWindowSize;
#pragma endregion


#pragma region Graphic
		// inject gpu functables
        this->funcTables.GraphicsDevice.OnDestroyAllGPUResource = OnDestroyAllGPUResource;

        this->funcTables.GraphicsDevice.OnLinkVertexArray = OnLinkVertexArray;

        this->funcTables.GraphicsDevice.OnCreateVertexArray = OnCreateVertexArray;
        this->funcTables.GraphicsDevice.OnCreateVertexBuffer = OnCreateVertexBuffer;
        this->funcTables.GraphicsDevice.OnCreateIndexBuffer = OnCreateIndexBuffer;
        this->funcTables.GraphicsDevice.OnCreateShaderVF = OnCreateShaderVF;
        this->funcTables.GraphicsDevice.OnCreateShaderVFG = OnCreateShaderVFG;
        this->funcTables.GraphicsDevice.OnCreateTexture2D = OnCreateTexture2D;
        this->funcTables.GraphicsDevice.OnCreateTextureCubemap = OnCreateTextureCubemap;
        this->funcTables.GraphicsDevice.OnCreateEmptyTextureCubemap = OnCreateEmptyTextureCubemap;
        this->funcTables.GraphicsDevice.OnCreateTexture2DArray = OnCreateTexture2DArray;
        this->funcTables.GraphicsDevice.OnCreateUniformBuffer = OnCreateUniformBuffer;
        this->funcTables.GraphicsDevice.OnCreateFrameBuffer = OnCreateFrameBuffer;
        this->funcTables.GraphicsDevice.OnCreateEmptyFrameBuffer = OnCreateEmptyFrameBuffer;
        this->funcTables.GraphicsDevice.OnCreateShaderStorageBuffer = OnCreateShaderStorageBuffer;

        this->funcTables.GraphicsDevice.OnDestroyVertexArray = OnDestroyVertexArray;
        this->funcTables.GraphicsDevice.OnDestroyVertexBuffer = OnDestroyVertexBuffer;
        this->funcTables.GraphicsDevice.OnDestroyIndexBuffer = OnDestroyIndexBuffer;
        this->funcTables.GraphicsDevice.OnDestroyShader = OnDestroyShader;
        this->funcTables.GraphicsDevice.OnDestroyTexture2D = OnDestroyTexture2D;
        this->funcTables.GraphicsDevice.OnDestroyTextureCubemap = OnDestroyTextureCubemap;
        this->funcTables.GraphicsDevice.OnDestroyTexture2DArray = OnDestroyTexture2DArray;
        this->funcTables.GraphicsDevice.OnDestroyUniformBuffer = OnDestroyUniformBuffer;
        this->funcTables.GraphicsDevice.OnDestroyFrameBuffer = OnDestroyFrameBuffer;
        this->funcTables.GraphicsDevice.OnDestroyShaderStorageBuffer = OnDestroyShaderStorageBuffer;

        this->funcTables.GraphicsDevice.OnGetVertexArray = OnGetVertexArray;
        this->funcTables.GraphicsDevice.OnGetVertexBuffer = OnGetVertexBuffer;
        this->funcTables.GraphicsDevice.OnGetIndexBuffer = OnGetIndexBuffer;
        this->funcTables.GraphicsDevice.OnGetShader = OnGetShader;
        this->funcTables.GraphicsDevice.OnGetTexture2D = OnGetTexture2D;
        this->funcTables.GraphicsDevice.OnGetTextureCubemap = OnGetTextureCubemap;
        this->funcTables.GraphicsDevice.OnGetTexture2DArray = OnGetTexture2DArray;
        this->funcTables.GraphicsDevice.OnGetUniformBuffer = OnGetUniformBuffer;
        this->funcTables.GraphicsDevice.OnGetFrameBuffer = OnGetFrameBuffer;
        this->funcTables.GraphicsDevice.OnGetShaderStorageBuffer = OnGetShaderStorageBuffer;
#pragma endregion


#pragma region GameWorld
		// inject game world functable
        this->funcTables.GameWorld.OnSaveScene = OnSaveScene;
        this->funcTables.GameWorld.OnLoadScene = OnLoadScene;
        this->funcTables.GameWorld.OnGetActiveSceneAndVersion = OnGetActiveSceneAndVersion;
#pragma endregion


#pragma region VirtualMachine
        this->funcTables.VirtualMachine.OnGetManagedMemoryStats = OnGetManagedMemoryStats;
#pragma endregion

    } while (false);

    // verify functables
#define MODULE(Namespace, Type) \
    if (!this->funcTables.Type.Verify()) { throw std::runtime_error("Engine [FuncTable] Miss [" #Type "]!"); }
#include<Context/Common/ModuleList.inc>
#undef MODULE

    // create modules
    do
    {
        if (!this->modules.Chronometer.Create()) { throw std::runtime_error("Engine [Module] [Chronometer] Create Fail!"); }
        if (!this->modules.TaskScheduler.Create()) { throw std::runtime_error("Engine [Module] [TaskScheduler] Create Fail!"); }
        if (!this->modules.ThreadTracker.Create()) { throw std::runtime_error("Engine [Module] [ThreadTracker] Create Fail!"); }
        if (!this->modules.EventDispatcher.Create()) { throw std::runtime_error("Engine [Module] [EventDispatcher] Create Fail!"); }
        if (!this->modules.Logger.Create()) { throw std::runtime_error("Engine [Module] [Logger] Create Fail!"); }
        if (!this->modules.GraphicsDevice.Create()) { throw std::runtime_error("Engine [Module] [GraphicsDevice] Create Fail!"); }
        if (!this->modules.InputMonitor.Create()) { throw std::runtime_error("Engine [Module] [InputMonitor] Create Fail!"); }
        if (!this->modules.AssetHub.Create()) { throw std::runtime_error("Engine [Module] [AssetHub] Create Fail!"); }
        if (!this->modules.FileSystem.Create()) { throw std::runtime_error("Engine [Module] [FileSystem] Create Fail!"); }
        if (!this->modules.RenderPipeline.Create()) { throw std::runtime_error("Engine [Module] [RenderPipeline] Create Fail!"); }
        if (!this->modules.Configurator.Create()) { throw std::runtime_error("Engine [Module] [Configurator] Create Fail!"); }
        if (!this->modules.Renderer.Create()) { throw std::runtime_error("Engine [Module] [Renderer] Create Fail!"); }
        if (!this->modules.Window.Create()) { throw std::runtime_error("Engine [Module] [Window] Create Fail!"); }
        if (!this->modules.PhysicsSimulator.Create()) { throw std::runtime_error("Engine [Module] [PhysicsSimulator] Create Fail!"); }
        if (!this->modules.GameWorld.Create()) { throw std::runtime_error("Engine [Module] [GameWorld] Create Fail!"); }
        if (!this->modules.VirtualMachine.Create()) { throw std::runtime_error("Engine [Module] [VirtualMachine] Create Fail!"); }
    } while (false);
    
    // verify modules
#define MODULE(Namespace, Type) \
    if (!this->modules.Type) { throw std::runtime_error("Engine [Module] Miss [" #Type "]!"); }
#include<Context/Common/ModuleList.inc>
#undef MODULE

    // initialize modules
    do
    {
        if (!this->modules.Configurator.Initialize()) { throw std::runtime_error("Engine [Configurator] Module Initialize Fail!"); }
        if (!this->modules.EventDispatcher.Initialize()) { throw std::runtime_error("Engine [EventDispatcher] Module Initialize Fail!"); }
        if (!this->modules.InputMonitor.Initialize()) { throw std::runtime_error("Engine [InputMonitor] Module Initialize Fail!"); }
        if (!this->modules.ThreadTracker.Initialize()) { throw std::runtime_error("Engine [ThreadTracker] Module Initialize Fail!"); }
        if (!this->modules.Logger.Initialize()) { throw std::runtime_error("Engine [Logger] Module Initialize Fail!"); }
        if (!this->modules.FileSystem.Initialize(Pitaya::Core::GetExecutableDirectory(), Pitaya::Core::GetWorkspace())) { throw std::runtime_error("Engine [FileSystem] Module Initialize Fail!"); }
        if (!this->modules.TaskScheduler.Initialize()) { throw std::runtime_error("Engine [TaskScheduler] Module Initialize Fail!"); }
        if (!this->modules.AssetHub.Initialize()) { throw std::runtime_error("Engine [AssetHub] Module Initialize Fail!"); }
        if (!this->modules.GameWorld.Initialize()) { throw std::runtime_error("Engine [GameWorld] Module Initialize Fail!"); }
        if (!this->modules.GraphicsDevice.Initialize()) { throw std::runtime_error("Engine [GraphicsDevice] Module Initialize Fail!"); }
        if (!this->modules.Window.Initialize(this->modules.Configurator->GetWindowWidth(), this->modules.Configurator->GetWindowHeight(), this->modules.Configurator->GetWindowName().data())) { throw std::runtime_error("Engine [Window] Module Initialize Fail!"); }
        if (!this->modules.RenderPipeline.Initialize()) { throw std::runtime_error("Engine [RenderPipeline] Module Initialize Fail!"); }
        if (!this->modules.Renderer.Initialize()) { throw std::runtime_error("Engine [Renderer] Module Initialize Fail!"); }
        if (!this->modules.PhysicsSimulator.Initialize()) { throw std::runtime_error("Engine [PhysicsSimulator] Module Initialize Fail!"); }
        if (!this->modules.Chronometer.Initialize()) { throw std::runtime_error("Engine [Chronometer] Module Initialize Fail!"); }
        if (!this->modules.VirtualMachine.Initialize()) { throw std::runtime_error("Engine [VirtualMachine] Module Initialize Fail!"); }
    } while (false);

    // startup modules
    do
    {
        if (!this->modules.ThreadTracker.Startup()) { throw std::runtime_error("Engine [ThreadTracker] Module Startup Fail!"); }
        if (!this->modules.Logger.Startup()) { throw std::runtime_error("Engine [Logger] Module Startup Fail!"); }
        if (!this->modules.EventDispatcher.Startup()) { throw std::runtime_error("Engine [EventDispatcher] Module Startup Fail!"); }
        if (!this->modules.Configurator.Startup()) { throw std::runtime_error("Engine [Configurator] Module Startup Fail!"); }
        if (!this->modules.InputMonitor.Startup()) { throw std::runtime_error("Engine [InputMonitor] Module Startup Fail!"); }
        if (!this->modules.FileSystem.Startup()) { throw std::runtime_error("Engine [FileSystem] Module Startup Fail!"); }
        if (!this->modules.TaskScheduler.Startup()) { throw std::runtime_error("Engine [TaskScheduler] Module Startup Fail!"); }
        if (!this->modules.AssetHub.Startup()) { throw std::runtime_error("Engine [AssetHub] Module Startup Fail!"); }
        if (!this->modules.GameWorld.Startup()) { throw std::runtime_error("Engine [GameWorld] Module Startup Fail!"); }
        if (!this->modules.GraphicsDevice.Startup()) { throw std::runtime_error("Engine [GraphicsDevice] Module Startup Fail!"); }
        if (!this->modules.Window.Startup()) { throw std::runtime_error("Engine [Window] Module Startup Fail!"); }
        if (!this->modules.RenderPipeline.Startup()) { throw std::runtime_error("Engine [RenderPipeline] Module Startup Fail!"); }
        if (!this->modules.Renderer.Startup(this->modules.Window->GetNativeWindow())) { throw std::runtime_error("Engine [Renderer] Module Startup Fail!"); }
        if (!this->modules.PhysicsSimulator.Startup()) { throw std::runtime_error("Engine [PhysicsSimulator] Module Startup Fail!"); }
        if (!this->modules.Chronometer.Startup()) { throw std::runtime_error("Engine [Chronometer] Module Startup Fail!"); }
        if (!this->modules.VirtualMachine.Startup()) { throw std::runtime_error("Engine [VirtualMachine] Module Startup Fail!"); }
    } while (false);

    return true;
}
bool Pitaya::Engine::Engine::IsRunning() const
{
    return !this->modules.Window->IsClose();
}
void Pitaya::Engine::Engine::BeginFrame()
{
	// invoke pre-begin-frame hook
    INVOKE_PREBEGINFRAME_HOOK

	// invoke begin-frame
    this->modules.Chronometer->Tick(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());
    this->modules.Window->PollEvents(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());
    this->modules.InputMonitor->UpdateSnapshots(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());
    this->modules.FileSystem->Synchronize(Pitaya::Core::PassKey<Pitaya::Engine::Engine>()); // publish file changes before updating assets
    this->modules.AssetHub->ProcessFileChanges(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(), this->modules.FileSystem->GetFileChanges());
    this->modules.Renderer->TakeResourceResults(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(), this->modules.AssetHub->AccessResourceResults(Pitaya::Core::PassKey<Pitaya::Engine::Engine>()));
    this->modules.AssetHub->Synchronize(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());

    // handle gameplay request
    const auto request = INVOKE_TAKEGAMEPLAYREQUEST_HOOK;
    if (request != Pitaya::Engine::GameplayRequest::None)
    {
        const bool success = this->modules.VirtualMachine->HandleGameplayRequest(
            Pitaya::Core::PassKey<Pitaya::Engine::Engine>(), request);

        INVOKE_COMPLETEGAMEPLAYREQUEST_HOOK(request, success)
    }

    if (INVOKE_SHOULDRUNGAMEPLAY_HOOK)
    {
        this->modules.VirtualMachine->Synchronize(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());

        this->modules.VirtualMachine->InvokeFrameCallback(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
            Pitaya::Runtime::VirtualMachine::ScriptCallback::BeginFrame);
    }
}
void Pitaya::Engine::Engine::FixedUpdate()
{
    const bool shouldRunGameplay = INVOKE_SHOULDRUNGAMEPLAY_HOOK;
    if (shouldRunGameplay)
        INVOKE_PREFIXEDUPDATE_HOOK

    if (const auto [scene, version] = this->modules.GameWorld->GetActiveSceneAndVersion(); scene)
    {
        const uint64_t sceneKey = static_cast<uint64_t>(version) << 32;
        auto& ecs = scene->GetECS();
        // root transforms are already in physics world space.
        const auto submitBody = [this, shouldRunGameplay, sceneKey](entt::entity entity, const Pitaya::Runtime::Transform& transform,
            const Pitaya::Runtime::RigidBody* rigidBody, const Pitaya::Runtime::BoxCollider* collider)
        {
            Pitaya::Physics::BodyDescription description;
            description.Position = transform.GetLocalPosition();
            description.Rotation = transform.GetLocalRotation();
            description.HasBoxCollider = collider && !collider->GetIsTrigger();
            if (description.HasBoxCollider)
            {
                const glm::vec3 scale = transform.GetLocalScale();
                description.HalfExtents = collider->GetHalfExtents() * glm::abs(scale);
                description.BoxCenter = collider->GetCenter() * scale;
            }

            if (rigidBody)
            {
                description.BodyType = rigidBody->GetType();
                description.Mass = rigidBody->GetMass();
                description.LinearDamping = rigidBody->GetLinearDamping();
                description.AngularDamping = rigidBody->GetAngularDamping();
                description.Restitution = rigidBody->GetRestitution();
                description.Friction = rigidBody->GetFriction();
                description.LockPosition = rigidBody->GetLockPosition();
                description.LockRotation = rigidBody->GetLockRotation();
                description.UseGravity = rigidBody->GetUseGravity();
                description.CollisionLayer = static_cast<uint32_t>(rigidBody->GetCollisionLayer());
                description.CollisionMask = static_cast<uint32_t>(rigidBody->GetCollisionMask());
                description.InitialLinearVelocity = rigidBody->GetInitialLinearVelocity();
                description.InitialAngularVelocity = rigidBody->GetInitialAngularVelocity();
            }
            this->modules.PhysicsSimulator->SubmitBody(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(), sceneKey | entt::to_integral(entity), description, shouldRunGameplay);
        };

        for (auto [entity, transform, rigidBody] : ecs.GetView<Pitaya::Runtime::Transform, Pitaya::Runtime::RigidBody>(
            entt::exclude<Pitaya::Runtime::Disabled, Pitaya::Runtime::Parent>).each())
        {
            submitBody(entity, transform, &rigidBody, ecs.GetComponent<Pitaya::Runtime::BoxCollider>(entity));
        }
        for (auto [entity, transform, collider] : ecs.GetView<Pitaya::Runtime::Transform, Pitaya::Runtime::BoxCollider>(
            entt::exclude<Pitaya::Runtime::Disabled, Pitaya::Runtime::Parent, Pitaya::Runtime::RigidBody>).each())
        {
            if (!collider.GetIsTrigger())
                submitBody(entity, transform, nullptr, &collider);
        }
    }

    const auto scheduledSteps = this->modules.PhysicsSimulator->ScheduleFixedSteps(
        Pitaya::Core::PassKey<Pitaya::Engine::Engine>(), shouldRunGameplay);
    if (shouldRunGameplay)
    {
        for (uint32_t step = 0; step < scheduledSteps; ++step)
        {
            this->modules.VirtualMachine->InvokeFrameCallback(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
                Pitaya::Runtime::VirtualMachine::ScriptCallback::FixedUpdate);
        }
    }
}
void Pitaya::Engine::Engine::Update()
{
    // invoke pre-update hook
    INVOKE_PREUPDATE_HOOK

    if (INVOKE_SHOULDRUNGAMEPLAY_HOOK)
        this->modules.VirtualMachine->InvokeFrameCallback(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
            Pitaya::Runtime::VirtualMachine::ScriptCallback::Update);
}
void Pitaya::Engine::Engine::LateUpdate()
{
	// invoke pre-late-update hook
    INVOKE_PRELATEUPDATE_HOOK

	// apply physics poses before GameWorld rebuilds hierarchy transforms.
    if (const auto [scene, version] = this->modules.GameWorld->GetActiveSceneAndVersion(); scene)
    {
        const uint64_t sceneKey = static_cast<uint64_t>(version) << 32;
        auto& ecs = scene->GetECS();
        const auto poses = this->modules.PhysicsSimulator->ReadBodyTransforms(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());
        auto view = ecs.GetView<Pitaya::Runtime::Transform>(entt::exclude<Pitaya::Runtime::Disabled, Pitaya::Runtime::Parent>);
        for (auto [entity, rigidBody] : ecs.GetView<Pitaya::Runtime::RigidBody>().each())
        {
            rigidBody.SetNativeBodyHandle(view.contains(entity)
                ? this->modules.PhysicsSimulator->GetBodyHandle(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(), sceneKey | entt::to_integral(entity))
                : Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle::Invalid);
        }
        for (const auto& pose : poses)
        {
            if ((pose.Key >> 32) != version)
                continue;

            const auto entity = static_cast<entt::entity>(static_cast<uint32_t>(pose.Key));
            if (!view.contains(entity))
                continue;

            auto* rigidBody = ecs.GetComponent<Pitaya::Runtime::RigidBody>(entity);
            if (!rigidBody || rigidBody->GetType() != Pitaya::Physics::RigidBodyType::Dynamic)
                continue;

            auto& transform = view.get<Pitaya::Runtime::Transform>(entity);
            transform.SetLocalPosition(pose.Position);
            transform.SetLocalRotation(pose.Rotation);
        }
    }

	// invoke late-update
    if (INVOKE_SHOULDRUNGAMEPLAY_HOOK)
        this->modules.VirtualMachine->InvokeFrameCallback(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
            Pitaya::Runtime::VirtualMachine::ScriptCallback::LateUpdate);

    this->modules.GameWorld->UpdateHierarchy(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());
}
void Pitaya::Engine::Engine::Render()
{
    // invoke render
	// create new pipeline for this frame
    this->modules.RenderPipeline->NewPipeline(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());

	// get active scene and submit scene data to render pipeline
    if (const auto [scene, version] = this->modules.GameWorld->GetActiveSceneAndVersion(); scene)
    {
        auto& ecs = scene->GetECS();
        const auto& info = scene->GetInfo();

        // submit sceneEnv
        this->modules.RenderPipeline->OverrideSceneEnv(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
            info.SkyBox.IsReady() ? info.SkyBox.GetNativeAssetData() : nullptr, info.AmbientColor);

        // submit light
        for (auto [entity, light, transform] : ecs.GetView<Pitaya::Runtime::Light, Pitaya::Runtime::Transform>(entt::exclude<Pitaya::Runtime::Disabled>).each())
        {
            this->modules.RenderPipeline->AddSceneLight(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
                { glm::vec4(transform.GetWorldPosition(), static_cast<float>(light.GetType())) ,
                  glm::vec4(transform.GetWorldForward(), light.GetEnableCastShadow() ? 1.0f : 0.0f) ,
                  glm::vec4(light.GetColor(), light.GetIntensity()),
                  glm::vec4(light.GetRadius(), glm::cos(glm::radians(light.GetInnerAngle())), glm::cos(glm::radians(light.GetOuterAngle())), 0.0f) });
        }
        
        // submit meshrenderer
        for (auto [entity, meshrenderer, transform] : ecs.GetGroup<Pitaya::Runtime::MeshRenderer>(entt::get<Pitaya::Runtime::Transform>, entt::exclude<Pitaya::Runtime::Disabled>).each())
        {
            const auto& mesh = meshrenderer.GetMesh(); auto* nativeMesh = mesh.GetNativeAssetData();
            if (mesh.IsReady() && nativeMesh && !nativeMesh->SubMeshs.empty())
            {
                auto* materialOverride = ecs.GetComponent<Pitaya::Runtime::MaterialOverride>(entity);   // try to get material override component
                const auto* overrides = materialOverride ? &materialOverride->GetOverrideMaterials() : nullptr;
                const auto& materials = meshrenderer.GetMaterials();
                for (uint32_t i = 0; i < nativeMesh->SubMeshs.size(); ++i)
                {
                    uint32_t matIndex = nativeMesh->SubMeshs[i].MaterialIndex;
                    auto* nativeMaterial = overrides && matIndex < overrides->size() ? (*overrides)[matIndex].Get() : nullptr;
                    if (!nativeMaterial && matIndex < materials.size())
                        nativeMaterial = materials[matIndex].Get();

                    this->modules.RenderPipeline->AddRenderItem(
                        Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
                        nativeMesh, nativeMaterial, meshrenderer.GetLayerMask(), transform.GetWorldMatrix(),
                        i, meshrenderer.GetEnableShadowCast(), meshrenderer.GetReceiveShadow());
                }
            }
            else
            {
                // mesh is not loaded yet → pass nullptr, submit will fallback to a default cube
                this->modules.RenderPipeline->AddRenderItem(
                    Pitaya::Core::PassKey<Pitaya::Engine::Engine>(), nullptr, nullptr, 
                    meshrenderer.GetLayerMask(), transform.GetWorldMatrix(), 0, true, false);
            }
        }
        
		// Submit scene cameras when the game viewport is visible or no editor is attached.
        if (INVOKE_SHOULDSUBMITSCENECAMERAPASS_HOOK)
        {
            // submit pass
            for (auto [entity, camera, transform] : ecs.GetView<Pitaya::Runtime::Camera, Pitaya::Runtime::Transform>(entt::exclude<Pitaya::Runtime::Disabled>).each())
            {
                if (camera.GetIsRenderToMainDisplayRT())
                {
                    this->modules.RenderPipeline->AddRenderPass(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
                        camera.GetCameraState().BuildSnapshot(transform.GetWorldPosition(), transform.GetWorldForward(), transform.GetWorldUp()),
                        camera.GetPostProcessSetting(), camera.GetCullingMask(), nullptr, // submit nullptr to render to main-display-rt
                        camera.GetCameraState().NearClip, camera.GetCameraState().FarClip);
                }
                else if(camera.GetRenderTargetIsReady())
                {
                    this->modules.RenderPipeline->AddRenderPass(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
                        camera.GetCameraState().BuildSnapshot(transform.GetWorldPosition(), transform.GetWorldForward(), transform.GetWorldUp()),
                        camera.GetPostProcessSetting(), camera.GetCullingMask(), camera.GetNativeRenderTarget(), // submit asset rt
                        camera.GetCameraState().NearClip, camera.GetCameraState().FarClip);
                }
            }
        }
    }

	// execute render pipeline
    this->modules.RenderPipeline->Execute(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(), this->modules.Renderer.GetKernel());
}
void Pitaya::Engine::Engine::EndFrame()
{
	// invoke pre-end-frame hook
    INVOKE_PREENDFRAME_HOOK

	// invoke end-frame
    if (INVOKE_SHOULDRUNGAMEPLAY_HOOK)
        this->modules.VirtualMachine->InvokeFrameCallback(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(),
            Pitaya::Runtime::VirtualMachine::ScriptCallback::EndFrame);

    this->modules.GameWorld->FlushDestroyQueue(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());
    this->modules.Renderer->SubmitResources(Pitaya::Core::PassKey<Pitaya::Engine::Engine>(), this->modules.AssetHub->AccessResourceCommands(Pitaya::Core::PassKey<Pitaya::Engine::Engine>()), this->modules.AssetHub->AccessRetiredMaterials(Pitaya::Core::PassKey<Pitaya::Engine::Engine>()));
    this->modules.TaskScheduler->TuneThreadPool(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());
}
void Pitaya::Engine::Engine::FrameSync()
{
	// invoke pre-frame-sync
    this->modules.Chronometer->FrameSync(Pitaya::Core::PassKey<Pitaya::Engine::Engine>());
}
void Pitaya::Engine::Engine::Release()
{
    // shutdown modules
    do
    {
        this->modules.FileSystem.Shutdown();
        this->modules.AssetHub.Shutdown();
        this->modules.VirtualMachine.Shutdown();
        this->modules.GameWorld.Shutdown();
        this->modules.TaskScheduler.Shutdown();
        this->modules.PhysicsSimulator.Shutdown();
        this->modules.RenderPipeline.Shutdown();
        this->modules.Renderer.Shutdown();
        this->modules.GraphicsDevice.Shutdown();
        this->modules.InputMonitor.Shutdown();
        this->modules.Configurator.Shutdown();
        this->modules.Window.Shutdown();
        this->modules.EventDispatcher.Shutdown();
        this->modules.Chronometer.Shutdown();
        this->modules.ThreadTracker.Shutdown();
        this->modules.Logger.Shutdown();
    } while (false);

    // release modules
    do
    {
        this->modules.Configurator.Release();
        this->modules.Chronometer.Release();
        this->modules.InputMonitor.Release();
        this->modules.VirtualMachine.Release();
        this->modules.GameWorld.Release();
        this->modules.TaskScheduler.Release();
        this->modules.PhysicsSimulator.Release();
        this->modules.RenderPipeline.Release();
        this->modules.Renderer.Release();
        this->modules.GraphicsDevice.Release();
        this->modules.AssetHub.Release();
        this->modules.FileSystem.Release();
        this->modules.Window.Release();
        this->modules.EventDispatcher.Release();
        this->modules.ThreadTracker.Release();
        this->modules.Logger.Release();
    } while (false);

    // destroy modules
    do
    {
        this->modules.VirtualMachine.Destroy();
        this->modules.GameWorld.Destroy();
        this->modules.Chronometer.Destroy();
        this->modules.InputMonitor.Destroy();
        this->modules.PhysicsSimulator.Destroy();
        this->modules.TaskScheduler.Destroy();
        this->modules.RenderPipeline.Destroy();
        this->modules.Renderer.Destroy();
        this->modules.GraphicsDevice.Destroy();
        this->modules.Configurator.Destroy();
        this->modules.AssetHub.Destroy();
        this->modules.FileSystem.Destroy();
        this->modules.Window.Destroy();
        this->modules.EventDispatcher.Destroy();
        this->modules.ThreadTracker.Destroy();
        this->modules.Logger.Destroy();
    } while (false);

    // nullify funcTables
#define MODULE(Namespace, Type) this->funcTables.Type.Nullify();
#include<Context/Common/ModuleList.inc>
#undef MODULE

    // Unbind the Context after the modules and their workers have stopped.
    Pitaya::Engine::Context::Instance().resolve = nullptr;
}

void* ENGINE_CALL Pitaya::Engine::Engine::Resolver::Invoke(Pitaya::Engine::ModuleTag tag, Pitaya::Engine::Context::Target target) noexcept
{
    // get module and target count
    constexpr auto moduleCount = static_cast<std::size_t>(Pitaya::Engine::ModuleTag::Invalid);
    constexpr auto targetCount = static_cast<std::size_t>(Pitaya::Engine::Context::Target::Invalid);

	// create a static table to store module and target pointers
    static const auto entries = []
    {
        std::array<std::array<void*, targetCount>, moduleCount> table = {};
        constexpr auto moduleColumn = static_cast<std::size_t>(Pitaya::Engine::Context::Target::Module);
        constexpr auto funcTableColumn = static_cast<std::size_t>(Pitaya::Engine::Context::Target::FuncTable);
#define MODULE(Namespace, Type) \
        table[static_cast<std::size_t>(Pitaya::Engine::ModuleTag::Type)][moduleColumn] = &Pitaya::Engine::Engine::Instance().modules.Type; \
        table[static_cast<std::size_t>(Pitaya::Engine::ModuleTag::Type)][funcTableColumn] = &Pitaya::Engine::Engine::Instance().funcTables.Type;
#include<Context/Common/ModuleList.inc>
#undef MODULE
        return table;
    }();

	// check current tag and target is invalid and safe return the corresponding module or functable pointer based on the tag and target
    const auto row = static_cast<std::size_t>(tag);
    const auto column = static_cast<std::size_t>(target);
    return (row >= moduleCount || column >= targetCount) ? nullptr : entries[row][column];
}

template<>
Pitaya::Engine::Engine& ENGINE_CALL Pitaya::Core::Singleton<Pitaya::Engine::Engine>::Instance()
{
    static Pitaya::Engine::Engine instance;
    return instance;
}

#pragma once

#include<Context/Context.h>
#include<Context/Common/Module.h>
#include<Context/Common/FuncTable.h>
#include<Asset/Common/FuncTable.h>
#include<Config/Common/FunctionTable.h>
#include<Graphic/Common/FuncTable.h>
#include<Event/Common/FuncTable.h>
#include<Task/Common/FuncTable.h>
#include<Input/Common/FuncTable.h>
#include<Thread/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>
#include<Time/Common/FuncTable.h>
#include<Window/Common/FuncTable.h>
#include<Runtime/Common/FuncTable.h>
#include<Render/Common/FuncTable.h>

namespace Pitaya::Engine
{
    class Engine : public Pitaya::Core::Singleton<Engine>
    {
        friend class Pitaya::Core::Singleton<Engine>;

    private:
        struct Modules
        {
#define MODULE(Namespace, Type) Pitaya::Engine::Module<Namespace::Type> Type;
#include<Context/Common/ModuleList.inc>
#undef MODULE
        };
        struct FuncTables
        {
#define MODULE(Namespace, Type) Pitaya::Engine::FuncTable<Namespace::Type> Type;
#include<Context/Common/ModuleList.inc>
#undef MODULE
        };
        struct Resolver
        {
            static void* ENGINE_CALL Invoke(Pitaya::Engine::ModuleTag tag, Pitaya::Engine::Context::Target target) noexcept;
		};

    private:
        Engine() = default;
        ~Engine() = default;

    public:
        Engine(const Engine&) = delete;
        Engine& operator=(const Engine&) = delete;
        Engine(Engine&&) = delete;
        Engine& operator=(Engine&&) = delete;

    public:
        int Execute(int argc, char** argv);
        void Terminate();

    private:
        bool Initialize();
        bool IsRunning() const;
        void BeginFrame();
        void FixedUpdate();
        void Update();
        void LateUpdate();
        void Render();
        void EndFrame();
        void FrameSync();
        void Release();

    private:
        Modules modules;
        FuncTables funcTables;
    };
}

template<>
ENGINE_API Pitaya::Engine::Engine& ENGINE_CALL Pitaya::Core::Singleton<Pitaya::Engine::Engine>::Instance();

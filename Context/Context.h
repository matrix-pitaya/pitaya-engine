#pragma once

#include<Core/Singleton/Singleton.h>
#include<Context/Common/FuncTable.h>
#include<Context/Common/Module-TypeTraits.h>
#include<Engine/API/def.h>
#include<stdexcept>
#include<string>

namespace Pitaya::Engine
{
    template<typename T>
    class Module;

    class Context : public Pitaya::Core::Singleton<Context>
    {
        friend class Pitaya::Core::Singleton<Context>;
        friend class Pitaya::Engine::Engine;

    private:
        enum class Target : uint8_t
        {
            Module,
            FuncTable,
            Invalid
        };

    private:
        Context() = default;
        ~Context() = default;

    public:
        Context(const Context&) = delete;
        Context& operator=(const Context&) = delete;
        Context(Context&&) = delete;
        Context& operator=(Context&&) = delete;

    public:
        template<ModuleTypeTraits T>
        inline Module<T>& GetModule() const
        {
            return *static_cast<Module<T>*>(GetEntry(ModuleTraits<T>::Tag, Target::Module));
        }

        template<ModuleTypeTraits T>
        inline FuncTable<T>& GetFuncTable() const
        {
            return *static_cast<FuncTable<T>*>(GetEntry(ModuleTraits<T>::Tag, Target::FuncTable));
        }

    private:
        inline void* GetEntry(ModuleTag tag, Target target) const
        {
            if (!resolve)
                throw std::runtime_error("Context resolver is not set.");

            void* entry = resolve(tag, target);
            if (!entry)
                throw std::runtime_error(std::string("Failed to resolve module or function table for tag: ") + GetModuleTagName(tag));

            return entry;
        }

    private:
        void* (ENGINE_CALL *resolve)(ModuleTag, Target) noexcept = nullptr;
    };
}

template<>
ENGINE_API Pitaya::Engine::Context& ENGINE_CALL Pitaya::Core::Singleton<Pitaya::Engine::Context>::Instance();

#pragma once

#include<Core/Identifier/GUID.h>
#include<eastl/fixed_vector.h>
#include<eastl/string.h>
#include<eastl/string_view.h>
#include<cstddef>
#include<utility>

namespace Pitaya::Runtime
{
	struct Script
	{
    private:
        struct Binding
        {
            Pitaya::Core::GUID Id;
            eastl::string TypeName;
        };

    public:
        inline std::size_t GetScriptCount() const noexcept
        {
            return bindings.size();
        }
        inline Pitaya::Core::GUID GetScriptId(std::size_t index) const noexcept
        {
            return index < bindings.size() ? bindings[index].Id : Pitaya::Core::GUID{};
        }
        inline eastl::string_view GetScriptTypeName(std::size_t index = 0) const noexcept
        {
            if (index >= bindings.size())
                return "";

            return bindings[index].TypeName;
        }
        inline bool HasScriptId(const Pitaya::Core::GUID& id) const noexcept
        {
            for (const auto& binding : bindings)
            {
                if (binding.Id == id)
                    return true;
            }
            return false;
        }
        inline bool HasScript(eastl::string_view name) const noexcept
        {
            for (const auto& binding : bindings)
            {
                if (name == binding.TypeName)
                    return true;
            }
            return false;
        }
        inline bool AddScript(eastl::string_view name)
        {
            return !name.empty() && SetScriptTypeName(name, bindings.size());
        }
        inline bool SetScriptTypeName(eastl::string_view name, std::size_t index = 0)
        {
            if (index > bindings.size() || name.find('\0') != eastl::string_view::npos)
                return false;

            if (name.empty())
            {
                RemoveScript(index);
                return true;
            }
            if (GetScriptTypeName(index) == name)
                return true;

            // Each attachment owns its identity, even when several use the same type.
            Binding binding{ Pitaya::Core::GUID::New(), eastl::string(name) };
            if (!binding.Id)
                return false;

            if (index == bindings.size())
            {
                bindings.push_back(std::move(binding));
            }
            else
            {
                bindings[index] = std::move(binding);
            }
            return true;
        }
        inline void RemoveScript(std::size_t index) noexcept
        {
            if (index < bindings.size())
                bindings.erase(bindings.begin() + index);
        }

    private:
        // Keep the common single-script case inline.
        eastl::fixed_vector<Binding, 1> bindings;
    };
}

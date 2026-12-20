#pragma once

#include<eastl/string.h>
#include<eastl/vector.h>
#include<filesystem>

namespace Pitaya::Editor
{
	class ScriptRegistry
	{
	public:
		struct ScriptInfo
		{
			eastl::string Name;
			eastl::string Namespace;
			eastl::string FullName;
		};

	public:
		bool Load(const std::filesystem::path& path);
		inline void Swap(ScriptRegistry* other) noexcept
		{
			scripts.swap(other->scripts);
		}
		inline const eastl::vector<ScriptInfo>& GetScripts() const noexcept
		{
			return scripts;
		}

	private:
		eastl::vector<ScriptInfo> scripts;
	};
}

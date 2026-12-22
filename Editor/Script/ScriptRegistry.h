#pragma once

#include<eastl/string.h>
#include<eastl/vector.h>
#include<filesystem>

namespace Pitaya::Editor
{
	class ScriptRegistry
	{
	private:
		struct Source
		{
			std::filesystem::path Path;
			bool MatchesName = false;
		};

	public:
		struct ScriptInfo
		{
			eastl::string Name;
			eastl::string Namespace;
			eastl::string FullName;
			eastl::vector<Source> Sources;
		};

	public:
		bool Load(const std::filesystem::path& path);
		const ScriptInfo* FindBySource(const std::filesystem::path& path) const;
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

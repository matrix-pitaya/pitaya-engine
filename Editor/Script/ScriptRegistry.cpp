#include<Editor/Script/ScriptRegistry.h>
#include<IO/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>

#include<algorithm>
#include<fstream>
#include<string>

bool Pitaya::Editor::ScriptRegistry::Load(const std::filesystem::path& path)
{
	std::ifstream file;
	if (Pitaya::IO::OpenRead(path, file) != Pitaya::IO::FileResult::Success)
		return false;

	eastl::vector<ScriptInfo> types;
	std::string line;
	while (std::getline(file, line))
	{
		if (line.ends_with('\r'))
			line.pop_back();

		// The type name may be followed by tab-separated UTF-8 source paths.
		auto offset = line.find('\t');
		const auto length = offset == std::string::npos ? line.size() : offset;
		if (!length || line.find('\0') != std::string::npos)
		{
			Pitaya::Log::Warning("Cannot store script name in the Script component: {}", line);
			continue;
		}

		auto& type = types.emplace_back();
		type.FullName.assign(line.data(), length);
		const auto separator = type.FullName.rfind('.');
		if (separator == eastl::string::npos)
		{
			type.Name = type.FullName;
		}
		else
		{
			type.Namespace.assign(line.data(), separator);
			type.Name.assign(line.data() + separator + 1, length - separator - 1);
		}

		while (offset != std::string::npos)
		{
			const auto begin = offset + 1;
			offset = line.find('\t', begin);
			const auto end = offset == std::string::npos ? line.size() : offset;
			if (begin == end)
				continue;

			auto& source = type.Sources.emplace_back();
			source.Path = std::u8string(line.data() + begin, line.data() + end);
			source.MatchesName = source.Path.stem() == std::u8string(type.Name.begin(), type.Name.end());
		}
	}
	if (!file.eof())
		return false;

	std::sort(types.begin(), types.end(), [](const ScriptInfo& left, const ScriptInfo& right)
		{
			return left.Name == right.Name ? left.FullName < right.FullName : left.Name < right.Name;
		});
	scripts.swap(types);
	return true;
}
const Pitaya::Editor::ScriptRegistry::ScriptInfo* Pitaya::Editor::ScriptRegistry::FindBySource(const std::filesystem::path& path) const
{
	const ScriptInfo* candidate = nullptr;
	const ScriptInfo* named = nullptr;
	size_t count = 0;
	for (const auto& script : scripts)
	{
		for (const auto& source : script.Sources)
		{
			if (source.Path != path)
				continue;

			candidate = &script;
			++count;
			if (source.MatchesName)
			{
				if (named)
					return nullptr;

				named = &script;
			}
			break;
		}
	}

	// A file declaring several behaviours must have a unique class matching its name.
	return count == 1 ? candidate : named;
}

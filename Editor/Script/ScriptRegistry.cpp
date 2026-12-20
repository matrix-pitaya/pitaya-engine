#include<Editor/Script/ScriptRegistry.h>
#include<Log/Common/FuncTable.h>
#include<Runtime/Component/Script.h>

#include<algorithm>
#include<fstream>
#include<string>

bool Pitaya::Editor::ScriptRegistry::Load(const std::filesystem::path& path)
{
	std::ifstream file(path);
	if (!file)
		return false;

	eastl::vector<ScriptInfo> types;
	std::string line;
	while (std::getline(file, line))
	{
		if (line.empty() || line.size() >= Pitaya::Runtime::Script::MAX_STR_SIZE || line.find('\0') != std::string::npos)
		{
			Pitaya::Log::Warning("Cannot store script name in the Script component: {}", line);
			continue;
		}

		auto& type = types.emplace_back();
		type.FullName.assign(line.data(), line.size());
		const auto separator = line.rfind('.');
		if (separator == std::string::npos)
		{
			type.Name = type.FullName;
		}
		else
		{
			type.Namespace.assign(line.data(), separator);
			type.Name.assign(line.data() + separator + 1, line.size() - separator - 1);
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

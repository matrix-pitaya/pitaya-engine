#pragma once

#include<Core/Utils/Time.h>
#include<Core/Utils/Type.h>
#include<cstdint>
#include<filesystem>
#include<fstream>
#include<system_error>

namespace Pitaya::Core
{
	inline bool GenerateFile(const std::filesystem::path& directory, const char* filename, const char* title, const char* info)
	{
		std::error_code error;
		if (!directory.empty())
			std::filesystem::create_directories(directory, error);
		if (error) { return false; }
		const std::filesystem::path path = directory / filename;
		std::ofstream ofs(path, std::ios::out | std::ios::trunc);
		if (!ofs.is_open()) { return false; }
		ofs << "========================================\n";
		ofs << title << "\n";
		char temp[32] = {};
		Pitaya::Core::Date(temp);
		ofs << "Generated: " << temp << "\n";
		ofs << "========================================\n\n";
		ofs << info;
		ofs.flush();
		ofs.close();
		return ofs.good();
	}
	template<StringType String>
	inline bool ReadFileToString(const std::filesystem::path& filepath, String& out)
	{
		std::ifstream file(filepath.c_str(), std::ios::binary | std::ios::ate);
		if (!file) { return false; }

		std::streamsize size = file.tellg();
		if (size < 0 || static_cast<uintmax_t>(size) > out.max_size() || !file.seekg(0)) { return false; }

		out.resize(static_cast<size_t>(size));
		file.read(out.data(), size);

		return file.good();
	}
}

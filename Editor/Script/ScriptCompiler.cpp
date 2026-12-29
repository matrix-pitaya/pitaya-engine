#include<Editor/Script/ScriptCompiler.h>
#include<Editor/Script/ScriptRegistry.h>
#include<Core/Utils/File.h>
#include<Log/Common/FuncTable.h>
#include<Task/Common/FuncTable.h>

#include<algorithm>
#include<exception>
#include<format>
#include<fstream>
#include<string>
#include<string_view>
#include<utility>

#if defined(PITAYA_PLATFORM_WINDOWS)
#include<windows.h>
#endif

namespace
{
	std::filesystem::file_time_type GetWriteTime(const std::filesystem::path& path)
	{
		std::error_code error;
		const auto time = std::filesystem::last_write_time(path, error);
		return error ? std::filesystem::file_time_type{} : time;
	}
}

bool Pitaya::Editor::ScriptCompiler::CollectSources(eastl::vector<Source>& files)
{
	const auto directory = workspace / "Asset" / "Script";
	std::error_code error;
	if (std::filesystem::exists(directory, error))
	{
		std::filesystem::recursive_directory_iterator it(directory, error);
		for (; !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error))
		{
#if defined(PITAYA_PLATFORM_WINDOWS)
			const bool script = _wcsicmp(it->path().extension().c_str(), L".cs") == 0;
#else
			const bool script = it->path().extension() == ".cs";
#endif
			if (script && it->is_regular_file(error))
				files.push_back({ it->path(), it->last_write_time(error) });
			if (error)
				return false;
		}
	}
	if (error)
		return false;

	std::sort(files.begin(), files.end(), [](const Source& left, const Source& right) { return left.Path < right.Path; });
	return true;
}
void Pitaya::Editor::ScriptCompiler::Update(ScriptRegistry* registry)
{
	const auto current = state.load(std::memory_order_acquire);
	if (current == State::Checking || current == State::Working)
		return;

	if (current == State::Ready)
	{
		// Leave the old vector for the worker to reclaim on its next load.
		registry->Swap(&pending);
		state.store(State::Idle, std::memory_order_release);
		return;
	}

	Request request;
	if (current == State::Waiting)
	{
		if (std::chrono::steady_clock::now() < nextCheck)
			return;
	}
	else
	{
		if (!compileRequested && !projectRequested && !workspace.empty() && (!autoCompile || std::chrono::steady_clock::now() < nextCheck))
			return;

		request.Compile = std::exchange(compileRequested, false);
		request.Regenerate = std::exchange(projectRequested, false);
		request.AutoCompile = autoCompile;
	}

	const bool checking = current == State::Idle && !request.Compile && !request.Regenerate && !workspace.empty();
	// Trace explicit requests and startup, without flooding the console on every poll.
	const bool trace = current == State::Idle && !checking;
	state.store(checking ? State::Checking : State::Working, std::memory_order_release);
	Pitaya::Task::PostJob([this, request]
		{
			State result = State::Idle;
			try
			{
				result = Execute(request);
			}
			catch (const std::exception& error)
			{
				nextCheck = std::chrono::steady_clock::now() + std::chrono::seconds(5);
				Pitaya::Log::Error("Script refresh failed: {}", error.what());
			}
			if (result != State::Waiting)
				compiling.store(false, std::memory_order_relaxed);
			state.store(result, std::memory_order_release);
			state.notify_one();
		}, "ScriptCompiler", trace);
}
Pitaya::Editor::ScriptCompiler::State Pitaya::Editor::ScriptCompiler::Execute(Request request)
{
	if (process)
		return Poll();

	if (retries != 0)
		return Publish();

	if (workspace.empty())
	{
		workspace = Pitaya::Core::GetWorkspace();
		GenerateProjectFiles(request.Regenerate);
		assemblyTime = GetWriteTime(workspace / "lib" / "GameLogic.dll");
		if (!request.Compile && assemblyTime != std::filesystem::file_time_type{})
		{
			// A prebuilt assembly can still populate the Inspector without local sources.
			if (!CollectSources(sources))
				sources.clear();
			return Start(false);
		}
	}
	else if (request.Regenerate)
	{
		GenerateProjectFiles(true);
		if (!request.Compile)
			return State::Idle;
	}
	if (!request.Compile && !request.AutoCompile)
		return State::Idle;

	const auto now = std::chrono::steady_clock::now();
	nextCheck = now + std::chrono::milliseconds(750);
	const auto currentAssembly = GetWriteTime(workspace / "lib" / "GameLogic.dll");
	const auto currentCore = GetWriteTime(Pitaya::Core::GetExecutableDirectory() / "Pitaya.ScriptCore.dll");
	const bool externalBuild = currentAssembly != assemblyTime;
	assemblyTime = currentAssembly;

	eastl::vector<Source> files;
	if (!CollectSources(files))
	{
		Pitaya::Log::Error("Could not read the C# sources in Asset/Script.");
		nextCheck = now + std::chrono::seconds(5);
		return State::Idle;
	}

	const bool hasAssembly = assemblyTime != std::filesystem::file_time_type{};
	const bool changed = scanned && (files != sources || currentCore != coreTime);
	const bool outdated = !hasAssembly || currentCore > assemblyTime ||
		std::any_of(files.begin(), files.end(), [&](const Source& source) { return source.Modified > assemblyTime; });
	// A workspace may ship only a prebuilt DLL. Never replace it with an empty assembly.
	const bool haveInputs = !files.empty() || !sources.empty();
	const bool build = haveInputs && (request.Compile || changed || (!scanned && outdated) || (externalBuild && !hasAssembly));
	scanned = true;
	coreTime = currentCore;
	sources.swap(files);

	if (build)
		return Start(true);
	if (hasAssembly && (request.Compile || externalBuild))
		return Start(false);
	if (!hasAssembly && (request.Compile || externalBuild))
	{
		pending = ScriptRegistry{};
		if (request.Compile)
			Pitaya::Log::Info("No C# scripts found in Asset/Script.");
		return State::Ready;
	}
	return State::Idle;
}
Pitaya::Editor::ScriptCompiler::State Pitaya::Editor::ScriptCompiler::Start(bool compile)
{
#if defined(PITAYA_PLATFORM_WINDOWS)
	const auto engine = Pitaya::Core::GetExecutableDirectory();
	const auto mono = engine / "mono" / "bin" / "mono.exe";
	const auto tool = engine / "Pitaya.ScriptTool.exe";
	const auto library = workspace / "lib";
	std::error_code error;
	if (!std::filesystem::is_regular_file(tool, error) || !std::filesystem::is_regular_file(mono, error))
	{
		Pitaya::Log::Error("Script tools unavailable. Install Mono beside Pitaya.exe and build Editor.");
		return State::Idle;
	}
	if (output.empty())
	{
		const auto folder = library / std::format(".scripts-{}-{}", GetCurrentProcessId(), GetTickCount64());
		if (!std::filesystem::create_directories(folder, error))
		{
			Pitaya::Log::Error("Cannot create the script build directory: {}", error.message());
			return State::Idle;
		}
		output = folder;
	}

	// Both build and scan associate compiled types with their source files.
	{
		std::ofstream list(output / "sources.txt", std::ios::binary);
		for (const auto& source : sources)
		{
			const auto path = source.Path.u8string();
			list.write(reinterpret_cast<const char*>(path.data()), static_cast<std::streamsize>(path.size())).put('\n');
		}
		list.close();
		if (!list)
		{
			Pitaya::Log::Error("Cannot write the script compiler input list.");
			return State::Idle;
		}
	}

	// Pass paths directly to Mono. The helper writes only to the private staging directory.
	auto command = std::format(L"\"{}\" \"{}\" {} \"{}\" \"{}\"", mono.native(), tool.native(),
		compile ? L"build" : L"scan", (library / "GameLogic.dll").native(), output.native());
	STARTUPINFOW startup = {};
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION worker = {};
	if (!CreateProcessW(mono.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
		engine.c_str(), &startup, &worker))
	{
		Pitaya::Log::Error("Failed to start the script compiler (Windows error {}).", GetLastError());
		return State::Idle;
	}
	CloseHandle(worker.hThread);
	process = worker.hProcess;
	compiling.store(compile, std::memory_order_relaxed);
	nextCheck = std::chrono::steady_clock::now() + std::chrono::milliseconds(33);
	return State::Waiting;
#else
	Pitaya::Log::Error("Script {} is unavailable on this platform.", compile ? "compilation" : "discovery");
	return State::Idle;
#endif
}
Pitaya::Editor::ScriptCompiler::State Pitaya::Editor::ScriptCompiler::Poll()
{
#if defined(PITAYA_PLATFORM_WINDOWS)
	// Return the pool thread while Mono runs. The editor submits the next poll.
	if (WaitForSingleObject(process, 0) == WAIT_TIMEOUT)
	{
		nextCheck = std::chrono::steady_clock::now() + std::chrono::milliseconds(33);
		return State::Waiting;
	}

	DWORD exitCode = 1;
	const bool success = GetExitCodeProcess(process, &exitCode) && exitCode == 0;
	CloseHandle(process);
	process = nullptr;

	std::ifstream diagnostics(output / "diagnostics.txt");
	std::string message;
	while (std::getline(diagnostics, message))
	{
		if (message.starts_with("W "))
		{
			Pitaya::Log::Warning(std::string_view(message).substr(2));
		}
		else
		{
			Pitaya::Log::Error(message);
		}
	}

	if (!success)
	{
		Pitaya::Log::Error("Script {} failed. Keeping the last successful build.", IsCompiling() ? "compilation" : "scan");
		return State::Idle;
	}

	if (!pending.Load(output / "types.txt"))
	{
		Pitaya::Log::Error("Cannot read the compiled script list.");
		return State::Idle;
	}
	return Publish();
#else
	return State::Idle;
#endif
}
Pitaya::Editor::ScriptCompiler::State Pitaya::Editor::ScriptCompiler::Publish()
{
	const auto attempt = std::exchange(retries, 0u);
	const auto assembly = workspace / "lib" / "GameLogic.dll";
	const auto currentAssembly = GetWriteTime(assembly);
	if (currentAssembly != assemblyTime)
	{
		// A concurrent external build wins, even when automatic refresh is off.
		if (currentAssembly == std::filesystem::file_time_type{})
			return State::Idle;

		assemblyTime = currentAssembly;
		return Start(false);
	}

	if (IsCompiling())
	{
		std::error_code error;
		std::filesystem::rename(output / "GameLogic.dll", assembly, error);
#if defined(PITAYA_PLATFORM_WINDOWS)
		if ((error.value() == ERROR_SHARING_VIOLATION || error.value() == ERROR_ACCESS_DENIED) && attempt < 6)
		{
			retries = attempt + 1;
			nextCheck = std::chrono::steady_clock::now() + std::chrono::milliseconds(150);
			return State::Waiting;
		}
#endif
		if (error)
		{
			Pitaya::Log::Error("Cannot publish GameLogic.dll: {}", error.message());
			return State::Idle;
		}
		assemblyTime = GetWriteTime(assembly);
		Pitaya::Log::Info("Compiled GameLogic.dll ({} scripts).", pending.GetScripts().size());
	}
	return State::Ready;
}
void Pitaya::Editor::ScriptCompiler::Release()
{
	auto current = state.load(std::memory_order_acquire);
	while (current == State::Checking || current == State::Working)
	{
		state.wait(current, std::memory_order_acquire);
		current = state.load(std::memory_order_acquire);
	}

#if defined(PITAYA_PLATFORM_WINDOWS)
	if (process)
	{
		if (WaitForSingleObject(process, 3000) == WAIT_TIMEOUT)
		{
			TerminateProcess(process, 1);
			WaitForSingleObject(process, 1000);
		}
		CloseHandle(process);
		process = nullptr;
	}
#endif

	if (!output.empty())
	{
		std::error_code error;
		for (const auto* file : { "GameLogic.dll", "types.txt", "diagnostics.txt", "sources.txt" })
		{
			std::filesystem::remove(output / file, error);
		}
		std::filesystem::remove(output, error);
		output.clear();
	}

	compileRequested = false;
	projectRequested = false;
	compiling.store(false, std::memory_order_relaxed);
	retries = 0;
	scanned = false;
	workspace.clear();
	sources.clear();
	pending = ScriptRegistry{};
	state.store(State::Idle, std::memory_order_release);
}

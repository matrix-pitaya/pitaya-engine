#pragma once

#include<Editor/Script/ScriptRegistry.h>
#include<eastl/vector.h>
#include<atomic>
#include<chrono>
#include<cstdint>
#include<filesystem>

namespace Pitaya::Editor
{
	class ScriptCompiler
	{
	private:
		enum class State : uint8_t
		{
			Idle,
			Checking,
			Working,
			Waiting,
			Ready
		};
		struct Request
		{
			bool Compile = false;
			bool Regenerate = false;
			bool AutoCompile = false;
		};
		struct Source
		{
			std::filesystem::path Path;
			std::filesystem::file_time_type Modified;
			bool operator==(const Source&) const = default;
		};

	public:
		ScriptCompiler() = default;
		~ScriptCompiler() = default;
		ScriptCompiler(const ScriptCompiler&) = delete;
		ScriptCompiler& operator=(const ScriptCompiler&) = delete;

	public:
		void Update(ScriptRegistry* registry);
		void Release();
		inline bool IsBusy() const noexcept
		{
			return compileRequested || projectRequested || state.load(std::memory_order_acquire) != State::Idle;
		}
		inline bool IsRefreshing() const noexcept
		{
			const auto current = state.load(std::memory_order_acquire);
			return compileRequested || projectRequested || (current != State::Idle && current != State::Checking);
		}
		inline bool IsCompiling() const noexcept
		{
			return compiling.load(std::memory_order_relaxed);
		}
		inline void RequestCompile() noexcept
		{
			compileRequested = true;
		}
		inline void NotifySourcesChanged() noexcept
		{
			sourcesDirty = true;
		}
		inline void RequestProjectFiles() noexcept
		{
			projectRequested = true;
		}
		inline bool GetAutoCompile() const noexcept
		{
			return autoCompile;
		}
		inline void SetAutoCompile(bool enabled) noexcept
		{
			autoCompile = enabled;
		}

	private:
		bool GenerateProjectFiles(bool regenerate) const;
		bool CollectSources(eastl::vector<Source>& files);
		State Execute(Request request);
		State Start(bool compile);
		State Poll();
		State Publish();

	private:
		// Only the editor thread changes the pending requests and preferences.
		bool autoCompile = true;
		bool sourcesDirty = false;
		bool compileRequested = false;
		bool projectRequested = false;
		std::atomic<State> state = State::Idle;
		std::atomic<bool> compiling = false;

		// One scheduler job owns this data until it publishes its state.
		ScriptRegistry pending;
		std::filesystem::path workspace;
		std::filesystem::path output;
		std::filesystem::file_time_type assemblyTime = {};
		std::filesystem::file_time_type coreTime = {};
		std::chrono::steady_clock::time_point nextCheck = {};
		eastl::vector<Source> sources;
		void* process = nullptr;
		unsigned retries = 0;
		bool scanned = false;
	};
}

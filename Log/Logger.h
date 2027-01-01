#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/Thread/Thread.h>
#include<Log/Common/LogLevel.h>
#include<Context/Common/Module.h>

#include<eastl/vector.h>
#include<eastl/string_view.h>

#include<array>
#include<atomic>
#include<fstream>
#include<sstream>
#include<chrono>
#include<iomanip>
#include<mutex>
#include<condition_variable>
#include<filesystem>
#include<ctime>
#include<cstddef>

namespace Pitaya::Log
{
	class Logger
	{
	public:
		struct Factory
		{
			friend class Pitaya::Engine::Module<Logger>;
		private:
			static Logger* Create()
			{
				return PITAYA_NEW(Logger);
			}
			static void Destroy(Logger* logger)
			{
				PITAYA_DELETE(logger);
			}
			static bool Initialize(Logger* logger)
			{
				return logger->Initialize();
			}
			static void Release(Logger* logger)
			{
				logger->Release();
			}
			static bool Startup(Logger* logger)
			{
				return logger->Startup();
			}
			static void Shutdown(Logger* logger)
			{
				logger->Shutdown();
			}
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<Logger>;
		private:
			static void OnCreateCompleted(Logger*) noexcept
			{

			}
			static void OnCreateFailed(Logger*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnDestroyFailed() noexcept
			{

			}
			static void OnInitializeCompleted(Logger*) noexcept
			{

			}
			static void OnInitializeFailed(Logger*) noexcept
			{

			}
			static void OnReleaseCompleted(Logger*) noexcept
			{

			}
			static void OnReleaseFailed(Logger*) noexcept
			{

			}
			static void OnStartupCompleted(Logger*) noexcept
			{

			}
			static void OnStartupFailed(Logger* logger) noexcept
			{
				logger->Shutdown();
			}
			static void OnShutdownCompleted(Logger*) noexcept
			{

			}
			static void OnShutdownFailed(Logger*) noexcept
			{

			}
		};

	private:
		Logger() = default;
		~Logger() = default;

	public:
		Logger(const Logger&) = delete;
		Logger& operator=(const Logger&) = delete;
		Logger(Logger&&) = delete;
		Logger& operator=(Logger&&) = delete;

	private:
		bool Initialize();
		void Release();
		bool Startup();
		void Shutdown();

	public:
		void Write(Pitaya::Log::LogLevel level, eastl::string_view message);

	private:
		void LogThread();

	private:
		inline static void LogThreadEntry(void* log, void*)
		{
			static_cast<Pitaya::Log::Logger*>(log)->LogThread();
		}

	private:
		void ParseBuffer(const eastl::vector<std::byte>& buffer);
		void Flush();

	private:
		inline static constexpr const char* fileName = "log.txt";
		inline static constexpr const uint32_t WakeupLogCountThreshold = 32;
		inline static constexpr const std::chrono::milliseconds WaitTimeoutThreshold = std::chrono::milliseconds(10);

	private:
		std::ofstream ofs;
		std::mutex mutex;
		std::condition_variable cond;
		std::atomic<bool> isRunning{ false };
		eastl::vector<std::byte> front;
		eastl::vector<std::byte> back;
		Pitaya::Core::Thread::Identifier logThread;
		uint32_t frontMessageCount = 0;
	};
}

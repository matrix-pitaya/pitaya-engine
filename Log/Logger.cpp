#include<Log/Logger.h>
#include<Thread/Common/FuncTable.h>
#include<Hook/def.h>
#include<Core/Utils/String.h>
#include<Core/Utils/Time.h>
#include<Core/Utils/ApplicationPaths.h>
#include<Core/Utils/File.h>

#include<cstring>
#include<string_view>

bool Pitaya::Log::Logger::Initialize()
{
	if (!Pitaya::Core::GenerateFile(Pitaya::Core::GetWorkspace(), fileName, "Pitaya Engine Log", "")) { throw std::runtime_error("Generate Log File Fail"); }
	const std::filesystem::path path = std::filesystem::path(Pitaya::Core::GetWorkspace()) / fileName;
	ofs.open(path, std::ios::out | std::ios::app);
	if (!ofs.is_open()) { throw std::runtime_error("Open Log File Fail! Path: " + path.string()); }
	front.reserve(1024 * 64);
	back.reserve(1024 * 64);
	return true;
}
void Pitaya::Log::Logger::Release()
{
	Flush();
	ofs.close();
}
bool Pitaya::Log::Logger::Startup()
{
	isRunning.store(true, std::memory_order_release);
	logThread = Pitaya::Thread::RegisterThread(Pitaya::Thread::ThreadType::Log, "Log", &Pitaya::Log::Logger::LogThreadEntry, this, nullptr);
	if (logThread == Pitaya::Core::Thread::Identifier::Invalid) { throw std::runtime_error("Log Thread Register Fail!"); }
	return true;
}
void Pitaya::Log::Logger::Shutdown()
{
	{
		std::lock_guard lock(mutex);
		isRunning.store(false, std::memory_order_release);
	}
	cond.notify_one();
	if (logThread != Pitaya::Core::Thread::Identifier::Invalid)
	{
		Pitaya::Thread::JoinThread(logThread);
		logThread = Pitaya::Core::Thread::Identifier::Invalid;
	}
}
void Pitaya::Log::Logger::LogThread()
{
	while (true)
	{
		std::unique_lock<std::mutex> lock(mutex);
		if (!cond.wait_for(lock, WaitTimeoutThreshold,
			[this] { return !front.empty() || !isRunning.load(std::memory_order_acquire); })) { continue; }
		front.swap(back);
		frontMessageCount = 0;
		lock.unlock();

		// Write the back buffer outside the lock so producers can keep logging.
		if (!back.empty())
		{
			ParseBuffer(back);
			back.clear();
			ofs.flush();
		}

		// The main thread flushes any remaining messages after shutdown.
		if (!isRunning.load(std::memory_order_acquire)) { break; }
	}
}
void Pitaya::Log::Logger::Write(Pitaya::Log::LogLevel level, eastl::string_view message)
{
	if (message.empty()) { return; }

	const time_t currentTime = std::time(nullptr);
	const auto threadName = Pitaya::Thread::GetCurrentThreadName();
	const uint32_t nameLength = static_cast<uint32_t>(threadName.size());
	const uint32_t messageLength = static_cast<uint32_t>(message.size());

	{
		std::lock_guard<std::mutex> lock(mutex);

		const size_t neededBytes = sizeof(currentTime) + sizeof(level) + sizeof(nameLength) +
			sizeof(messageLength) + nameLength + messageLength;

		const size_t currentSize = front.size();
		front.resize(currentSize + neededBytes);
		std::byte* writePtr = front.data() + currentSize;

		auto writeInfo = [&](const void* data, size_t size)
			{	
				std::memcpy(writePtr, data, size);
				writePtr += size;
			};

		// A thread can exit before the log thread consumes its messages.
		writeInfo(&currentTime, sizeof(currentTime));
		writeInfo(&level, sizeof(level));
		writeInfo(&nameLength, sizeof(nameLength));
		writeInfo(&messageLength, sizeof(messageLength));
		writeInfo(threadName.data(), nameLength);
		writeInfo(message.data(), messageLength);

		if (++frontMessageCount >= WakeupLogCountThreshold)
		{
			cond.notify_one();
		}
	}

	INVOKE_POSTLOG_HOOK(level, message)
}
void Pitaya::Log::Logger::ParseBuffer(const eastl::vector<std::byte>& buffer)
{
	size_t offset = 0;
	const size_t totalSize = buffer.size();
	while (offset < totalSize)
	{
		time_t logTime;
		std::memcpy(&logTime, buffer.data() + offset, sizeof(time_t));
		offset += sizeof(time_t);

		Pitaya::Log::LogLevel level;
		std::memcpy(&level, buffer.data() + offset, sizeof(Pitaya::Log::LogLevel));
		offset += sizeof(Pitaya::Log::LogLevel);

		uint32_t nameLength;
		std::memcpy(&nameLength, buffer.data() + offset, sizeof(nameLength));
		offset += sizeof(nameLength);

		uint32_t messageLength;
		std::memcpy(&messageLength, buffer.data() + offset, sizeof(messageLength));
		offset += sizeof(messageLength);

		const std::string_view threadName(reinterpret_cast<const char*>(buffer.data() + offset), nameLength);
		offset += nameLength;
		const std::string_view message(reinterpret_cast<const char*>(buffer.data() + offset), messageLength);
		offset += messageLength;

		char date[32] = {};
		Pitaya::Core::Date(date, logTime);
		ofs << "[" << date << "][" << ToString<std::string_view>(level) << "][" << threadName << "]" << message << "\n";
	}
}
void Pitaya::Log::Logger::Flush()
{
	{
		std::lock_guard<std::mutex> lock(mutex);
		ParseBuffer(back);
		ParseBuffer(front);
		back.clear();
		front.clear();
		frontMessageCount = 0;
	}
	ofs.flush();
}

#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/Container/SlotMap.h>
#include<Core/PassKey/PassKey.h>
#include<Core/Storage/Storage.h>
#include<Core/Thread/Thread.h>

#include<Context/Common/Module.h>
#include<Thread/Common/FuncTable.h>

#include<Physics/Common/PhysicsCommandType.h>
#include<Physics/Command/CreateBodyCommand.h>
#include<Physics/Command/DestroyBodyCommand.h>
#include<Physics/Command/SetTransformCommand.h>
#include<Physics/Specific/BodyDescription.h>
#include<Physics/Specific/PhysicsBody.h>
#include<Physics/Specific/PhysicsBodyCreateResult.h>
#include<Physics/Specific/PhysicsSnapshot.h>

#include<eastl/unordered_map.h>
#include<eastl/vector.h>

#include<algorithm>
#include<chrono>
#include<cmath>
#include<condition_variable>
#include<cstddef>
#include<cstdint>
#include<cstring>
#include<mutex>
#include<stdexcept>
#include<type_traits>
#include<array>
#include<span>

namespace Pitaya::Physics
{
    class PhysicsSimulator
    {
    public:
        struct Factory
        {
            friend class Pitaya::Engine::Module<PhysicsSimulator>;
        private:
            static PhysicsSimulator* Create()
            {
                return PITAYA_NEW(PhysicsSimulator);
            }
            static void Destroy(PhysicsSimulator* physicsSimulator)
            {
                PITAYA_DELETE(physicsSimulator);
            }
            static bool Initialize(PhysicsSimulator* physicsSimulator)
            {
                return physicsSimulator->Initialize();
            }
            static void Release(PhysicsSimulator* physicsSimulator)
            {
                physicsSimulator->Release();
            }
            static bool Startup(PhysicsSimulator* physicsSimulator)
            {
                return physicsSimulator->Startup();
            }
            static void Shutdown(PhysicsSimulator* physicsSimulator)
            {
                physicsSimulator->Shutdown();
            }
        };
        struct Callback
        {
            friend class Pitaya::Engine::Module<PhysicsSimulator>;
        private:
            static void OnCreateCompleted(PhysicsSimulator*) noexcept
            {

            }
            static void OnCreateFailed(PhysicsSimulator*) noexcept
            {

            }
            static void OnDestroyCompleted() noexcept
            {

            }
            static void OnDestroyFailed() noexcept
            {

            }
            static void OnInitializeCompleted(PhysicsSimulator*) noexcept
            {

            }
            static void OnInitializeFailed(PhysicsSimulator*) noexcept
            {

            }
            static void OnReleaseCompleted(PhysicsSimulator*) noexcept
            {

            }
            static void OnReleaseFailed(PhysicsSimulator*) noexcept
            {

            }
            static void OnStartupCompleted(PhysicsSimulator*) noexcept
            {

            }
            static void OnStartupFailed(PhysicsSimulator* physicsSimulator) noexcept
            {
                physicsSimulator->Shutdown();
            }
            static void OnShutdownCompleted(PhysicsSimulator*) noexcept
            {

            }
            static void OnShutdownFailed(PhysicsSimulator*) noexcept
            {

            }
        };

    public:
        struct BodyPose
        {
            uint64_t Key; // identifies the body for the caller's transform writeback.
            glm::vec3 Position;
            glm::quat Rotation;
        };

    private:
        class SnapshotBuffer
        {
        public:
            struct View
            {
                std::span<const BodyTransform> Prev;
                std::span<const BodyTransform> Curr;
                double StepCompletionTime = 0.0;
                uint32_t StepSequence = 0;
            };

        public:
            inline void Reserve(size_t bodyCount)
            {
                for (auto& frame : frames)
                    frame.reserve(bodyCount);
            }
            inline eastl::vector<BodyTransform>& GetWriteBuffer() noexcept
            {
                return frames[writeIndex];
            }

        public:
            // Publish and ReadLatest both hold the handoff mutex.
            inline void Publish() noexcept
            {
                previousIndex = currentIndex;
                currentIndex = writeIndex;
                stepCompletionTime = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
                ++stepSequence;

                // Two published frames, two pinned reader frames, and one available write slot.
                writeIndex = 0;
                while (writeIndex == previousIndex || writeIndex == currentIndex || writeIndex == readerPreviousIndex || writeIndex == readerCurrentIndex)
                    ++writeIndex;
            }
            inline View ReadLatest() noexcept
            {
                // The main thread keeps these frames until its next read.
                readerPreviousIndex = previousIndex;
                readerCurrentIndex = currentIndex;
                return { frames[readerPreviousIndex], frames[readerCurrentIndex], stepCompletionTime, stepSequence };
            }
            inline void Clear()
            {
                frames = {};
                previousIndex = readerPreviousIndex = 0;
                currentIndex = readerCurrentIndex = 1;
                writeIndex = 2;
                stepCompletionTime = 0.0;
                stepSequence = 0;
            }

        private:
            std::array<eastl::vector<BodyTransform>, 5> frames;
            size_t previousIndex = 0;
            size_t currentIndex = 1;
            size_t readerPreviousIndex = 0;
            size_t readerCurrentIndex = 1;
            size_t writeIndex = 2;
            double stepCompletionTime = 0.0;
            uint32_t stepSequence = 0;
        };
        class PhysicsPacket
        {
        private:
            struct CommandHeader
            {
                PhysicsCommandType Type;
                uint32_t Size;
            };

        public:
            struct QueuedBodyCreate
            {
                inline static constexpr PhysicsCommandType Type = PhysicsCommandType::CreateBody;

                CreateBodyCommand Command;
                bool Registered;
            };

        private:
            struct Batch
            {
                eastl::vector<std::byte> CommandBuffer;
                eastl::vector<PhysicsBodyCreateResult> Creates;
                eastl::vector<PhysicsBodyCreateResult> RegisteredCreates;
            };

        public:
            inline void Reserve()
            {
                stagedCommands.reserve(InitialCommandBufferCapacity);
                pendingCommands.reserve(InitialCommandBufferCapacity);
                batch.CommandBuffer.reserve(InitialCommandBufferCapacity);
            }

        public:
            inline void PushCommand(const CreateBodyCommand& command, bool registered)
            {
                WriteCommand(QueuedBodyCreate{ command, registered });
            }
            inline void PushCommand(const DestroyBodyCommand& command)
            {
                WriteCommand(command);
            }
            inline void PushCommand(const SetTransformCommand& command)
            {
                WriteCommand(command);
            }

        public:
            // The simulator locks the handoff between the staging and worker buffers.
            inline void FlushCommands()
            {
                if (stagedCommands.empty())
                    return;

                if (pendingCommands.empty())
                {
                    pendingCommands.swap(stagedCommands);
                }
                else
                {
                    pendingCommands.insert(pendingCommands.end(), stagedCommands.begin(), stagedCommands.end());
                    stagedCommands.clear();
                }
            }
            inline bool HasPendingCommands() const noexcept
            {
                return !pendingCommands.empty();
            }
            inline void TakeCommands()
            {
                batch.CommandBuffer.swap(pendingCommands);
            }

        public:
            inline void ParseCommands(PhysicsSimulator* simulator)
            {
                std::span<const std::byte> commands(batch.CommandBuffer);
                while (commands.size() >= sizeof(CommandHeader))
                {
                    CommandHeader header;
                    std::memcpy(&header, commands.data(), sizeof(header));
                    commands = commands.subspan(sizeof(header));
                    if (header.Size > commands.size())
                        break;

                    const auto payload = commands.first(header.Size);
                    switch (header.Type)
                    {
                        case Pitaya::Physics::PhysicsCommandType::CreateBody:
                            simulator->CreateBody(ReadCommand<QueuedBodyCreate>(payload));
                            break;

                        case Pitaya::Physics::PhysicsCommandType::DestroyBody:
                            simulator->DestroyBody(ReadCommand<DestroyBodyCommand>(payload).Handle);
                            break;

                        case Pitaya::Physics::PhysicsCommandType::SetTransform:
                            simulator->SetBodyTransform(ReadCommand<SetTransformCommand>(payload));
                            break;

                        default:
                            break;
                    }
                    commands = commands.subspan(header.Size);
                }
                batch.CommandBuffer.clear();
            }

        public:
            inline void PushCreateResult(const PhysicsBodyCreateResult& result, bool registered)
            {
                auto& results = registered ? batch.RegisteredCreates : batch.Creates;
                results.push_back(result);
            }
            inline void PublishResults()
            {
                PublishCreates(completedCreates, batch.Creates);
                PublishCreates(completedBodyCreates, batch.RegisteredCreates);
            }
            inline void ReadCreateResults(eastl::vector<PhysicsBodyCreateResult>& creates, bool registered)
            {
                creates.swap(registered ? completedBodyCreates : completedCreates);
            }
            inline void Clear()
            {
                stagedCommands.clear();
                pendingCommands.clear();
                batch.CommandBuffer.clear();
                batch.Creates.clear();
                batch.RegisteredCreates.clear();
                completedCreates.clear();
                completedBodyCreates.clear();
            }

        private:
            template <typename T>
            inline void WriteCommand(const T& command)
            {
                static_assert(std::is_trivially_copyable_v<T>);

                const CommandHeader header{ T::Type, static_cast<uint32_t>(sizeof(T)) };
                const size_t offset = stagedCommands.size();
                stagedCommands.resize(offset + sizeof(header) + sizeof(T));

                // Packed records can be appended to a pending batch at any byte offset.
                auto* record = stagedCommands.data() + offset;
                std::memcpy(record, &header, sizeof(header));
                std::memcpy(record + sizeof(header), &command, sizeof(T));
            }
            template <typename T>
            inline static T ReadCommand(std::span<const std::byte> payload)
            {
                static_assert(std::is_trivially_copyable_v<T>);
                if (payload.size() != sizeof(T)) { throw std::runtime_error("Invalid physics command size."); }

                T command;
                std::memcpy(&command, payload.data(), sizeof(T));
                return command;
            }
            inline static void PublishCreates(eastl::vector<PhysicsBodyCreateResult>& completed, eastl::vector<PhysicsBodyCreateResult>& creates)
            {
                if (creates.empty())
                    return;

                if (completed.empty())
                {
                    completed.swap(creates);
                }
                else
                {
                    completed.insert(completed.end(), creates.begin(), creates.end());
                    creates.clear();
                }
            }

        private:
            inline static constexpr size_t InitialCommandBufferCapacity = 64 * 1024;

        private:
            Batch batch;
            eastl::vector<std::byte> stagedCommands;
            eastl::vector<std::byte> pendingCommands;
            eastl::vector<PhysicsBodyCreateResult> completedCreates;
            eastl::vector<PhysicsBodyCreateResult> completedBodyCreates;
        };
        class BodyRegistry
        {
        private:
            struct RegisteredBody
            {
                uint64_t RequestId;
                BodyDescription Description;
                Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle Handle;
                bool Submitted;
            };

        public:
            // Submit each active body once per frame with the same key.
            inline void SubmitBody(PhysicsPacket& packet, uint64_t key, const BodyDescription& description, bool simulate)
            {
                auto body = registeredBodies.find(key);
                if (!simulate)
                {
                    if (body != registeredBodies.end())
                        body->second.Submitted = true;

                    return;
                }

                const auto& halfExtents = description.HalfExtents;
                const auto& boxCenter = description.BoxCenter;
                if (description.HasBoxCollider &&
                    (!(halfExtents.x > 0.0f && halfExtents.y > 0.0f && halfExtents.z > 0.0f) ||
                     !std::isfinite(halfExtents.x) || !std::isfinite(halfExtents.y) || !std::isfinite(halfExtents.z) ||
                     !std::isfinite(boxCenter.x) || !std::isfinite(boxCenter.y) || !std::isfinite(boxCenter.z)))
                    return;

                if (body != registeredBodies.end())
                {
                    auto& current = body->second;
                    if (HasSameBodyProperties(current.Description, description))
                    {
                        current.Submitted = true;
                        if (current.Handle && description.BodyType != Pitaya::Physics::RigidBodyType::Dynamic &&
                            (current.Description.Position != description.Position || current.Description.Rotation != description.Rotation))
                        {
                            packet.PushCommand(SetTransformCommand{ current.Handle, description.Position, description.Rotation });
                            current.Description.Position = description.Position;
                            current.Description.Rotation = description.Rotation;
                        }
                        return;
                    }
                    RetireBody(packet, current);
                    registeredBodies.erase(body);
                }

                const auto requestId = nextBodyRequest++;
                registeredBodies.emplace(key, RegisteredBody{ requestId, description, {}, true });
                pendingBodyKeys.emplace(requestId, key);
                packet.PushCommand(CreateBodyCommand{ requestId, description }, true);
            }
            inline void FinishFrame(PhysicsPacket& packet)
            {
                for (auto body = registeredBodies.begin(); body != registeredBodies.end();)
                {
                    if (body->second.Submitted)
                    {
                        body->second.Submitted = false;
                        ++body;
                    }
                    else
                    {
                        RetireBody(packet, body->second);
                        body = registeredBodies.erase(body);
                    }
                }
            }

        public:
            inline Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle GetBodyHandle(uint64_t key) const
            {
                const auto body = registeredBodies.find(key);
                return body == registeredBodies.end() ? Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle::Invalid : body->second.Handle;
            }
            inline std::span<const BodyPose> ReadBodyTransforms(PhysicsSimulator* simulator, bool simulate)
            {
                bodyPoses.clear();
                SnapshotBuffer::View snapshot;
                if (!simulator->TryReadBodyResults(snapshot, bodyCreates))
                    return bodyPoses;

                for (const auto& result : bodyCreates)
                {
                    const auto pending = pendingBodyKeys.find(result.RequestId);
                    if (pending == pendingBodyKeys.end())
                    {
                        if (result.Handle)
                            simulator->physicsPacket.PushCommand(DestroyBodyCommand{ result.Handle });

                        continue;
                    }
                    const auto key = pending->second;
                    pendingBodyKeys.erase(pending);
                    if (!result.Handle)
                        continue;

                    auto& body = registeredBodies.at(key);
                    body.Handle = result.Handle;
                    if (body.Description.BodyType == Pitaya::Physics::RigidBodyType::Dynamic)
                    {
                        dynamicBodyKeys.emplace(result.Handle.AsUint64(), key);
                    }
                }

                if (lastStepSequence == snapshot.StepSequence)
                    return bodyPoses;

                lastStepSequence = snapshot.StepSequence;
                if (!simulate)
                    return bodyPoses;

                for (const auto& pose : snapshot.Curr)
                {
                    const auto body = dynamicBodyKeys.find(pose.Handle.AsUint64());
                    if (body != dynamicBodyKeys.end())
                        bodyPoses.push_back({ body->second, pose.Position, pose.Rotation });
                }

                return bodyPoses;
            }

        public:
            inline void Reserve(size_t bodyCount)
            {
                registeredBodies.reserve(bodyCount);
                pendingBodyKeys.reserve(bodyCount);
                dynamicBodyKeys.reserve(bodyCount);
                bodyPoses.reserve(bodyCount);
            }
            inline void Clear()
            {
                registeredBodies.clear();
                pendingBodyKeys.clear();
                dynamicBodyKeys.clear();
                lastStepSequence = 0;
                bodyCreates.clear();
                bodyPoses.clear();
                nextBodyRequest = 1;
            }

        private:
            inline static bool HasSameBodyProperties(const BodyDescription& current, const BodyDescription& desired) noexcept
            {
                return current.BodyType == desired.BodyType && current.HasBoxCollider == desired.HasBoxCollider &&
                    (!current.HasBoxCollider || (current.HalfExtents == desired.HalfExtents &&
                        current.BoxCenter == desired.BoxCenter &&
                        current.CollisionLayer == desired.CollisionLayer && current.CollisionMask == desired.CollisionMask)) &&
                    current.Mass == desired.Mass && current.LinearDamping == desired.LinearDamping &&
                    current.AngularDamping == desired.AngularDamping && current.Restitution == desired.Restitution &&
                    current.Friction == desired.Friction && current.LockPosition == desired.LockPosition &&
                    current.LockRotation == desired.LockRotation && current.UseGravity == desired.UseGravity &&
                    current.InitialLinearVelocity == desired.InitialLinearVelocity && current.InitialAngularVelocity == desired.InitialAngularVelocity;
            }
            inline void RetireBody(PhysicsPacket& packet, const RegisteredBody& body)
            {
                pendingBodyKeys.erase(body.RequestId);
                if (body.Handle)
                {
                    packet.PushCommand(DestroyBodyCommand{ body.Handle });
                    dynamicBodyKeys.erase(body.Handle.AsUint64());
                }
            }

        private:
            eastl::unordered_map<uint64_t, RegisteredBody> registeredBodies;
            eastl::unordered_map<uint64_t, uint64_t> pendingBodyKeys;
            eastl::unordered_map<uint64_t, uint64_t> dynamicBodyKeys;
            eastl::vector<PhysicsBodyCreateResult> bodyCreates;
            eastl::vector<BodyPose> bodyPoses;
            uint64_t nextBodyRequest = 1;
            uint32_t lastStepSequence = 0;
        };

    private:
        PhysicsSimulator() = default;
        ~PhysicsSimulator() = default;

    public:
        PhysicsSimulator(const PhysicsSimulator&) = delete;
        PhysicsSimulator& operator=(const PhysicsSimulator&) = delete;
        PhysicsSimulator(PhysicsSimulator&&) = delete;
        PhysicsSimulator& operator=(PhysicsSimulator&&) = delete;

    private:
        inline bool Initialize()
        {
            // reserve physics buffers and body registry
            physicsPacket.Reserve();
            bodyRegistry.Reserve(InitialBodyCapacity);
            snapshotBuffer.Reserve(InitialBodyCapacity);
            return true;
        }
        inline void Release()
        {
			// clear the physics buffer state
            std::scoped_lock readLock(snapshotReadMutex);
            physicsPacket.Clear();
            snapshotBuffer.Clear();
            bodyRegistry.Clear();
            stepInProgress = false;
            wasSimulating = false;
            accumulator = 0.0f;
        }
        inline bool Startup()
        {
			// set up the physics thread flag
            isRunning = true;

			// Register PhysicsThreadEntry to start the physics thread.
            physicsThread = Pitaya::Thread::RegisterThread(Pitaya::Thread::ThreadType::Physics, "Physics",
                &Pitaya::Physics::PhysicsSimulator::PhysicsThreadEntry, this, nullptr);

			// if the registration failed, throw an exception
            if (physicsThread == Pitaya::Core::Thread::Identifier::Invalid)
                throw std::runtime_error("Physics Thread Register Fail!");

            return true;
        }
        inline void Shutdown()
        {
			// signal the physics thread to exit and wait for it to finish
            {
                std::scoped_lock lock(mutex);
                isRunning = false;
                pendingSteps = 0;
            }
            condition.notify_all();

			// Join the physics thread before clearing its buffers.
            if (physicsThread != Pitaya::Core::Thread::Identifier::Invalid)
            {
                Pitaya::Thread::JoinThread(physicsThread);
                physicsThread = Pitaya::Core::Thread::Identifier::Invalid;
            }
        }

    public:
        inline uint32_t ScheduleFixedSteps(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, bool simulate)
        {
            // update the physics simulation
            bodyRegistry.FinishFrame(physicsPacket);

			// update the fixed timestep accumulator and determine how many steps to execute
            const auto now = std::chrono::steady_clock::now();
			accumulator = (simulate && wasSimulating) ?
                std::min(accumulator + std::chrono::duration<float>(now - lastFixedUpdateTime).count(), FixedTimestep * MaxFixedUpdateExecuteTimes) : 0.0f;
            lastFixedUpdateTime = now;
            wasSimulating = simulate;

			// notify the physics thread to execute any pending steps.
            uint32_t scheduledSteps = 0;
            {
                std::scoped_lock lock(mutex);

                if (!simulate)
                    pendingSteps = 0;

                const uint32_t previousPendingSteps = pendingSteps;
                while (accumulator >= FixedTimestep && pendingSteps < MaxFixedUpdateExecuteTimes - (stepInProgress ? 1 : 0))
                {
                    ++pendingSteps;
                    accumulator -= FixedTimestep;
                }

                // drop elapsed steps that would exceed the backlog, but preserve the fraction.
                if (accumulator >= FixedTimestep)
                    accumulator = std::fmod(accumulator, FixedTimestep);

                physicsPacket.FlushCommands();
                if (!physicsPacket.HasPendingCommands() && pendingSteps == 0)
                    return 0;

                scheduledSteps = pendingSteps - previousPendingSteps;
            }
            condition.notify_one();
            return scheduledSteps;
        }

    private:
        void InitializePhysicsContext();
        void ReleasePhysicsContext() noexcept;

    private:
        inline void PhysicsThread()
        {
            // initialize the physics context
            InitializePhysicsContext();

            while (true)
            {
                // step flag
                bool step = false;

				// wait for the main thread to signal that there are pending commands or steps to execute
                {
                    std::unique_lock lock(mutex);
                    condition.wait(lock, [this] { return !isRunning || physicsPacket.HasPendingCommands() || pendingSteps != 0; });
                    if (!isRunning) { break; }

                    physicsPacket.TakeCommands();
                    if (pendingSteps != 0)
                    {
                        --pendingSteps;
                        stepInProgress = true;
                        step = true;
                    }
                }

				// parse the pending commands and execute a physics step if requested
                physicsPacket.ParseCommands(this);
                if (step)
                {
                    StepSimulation(FixedTimestep);
                    CaptureSnapshot(snapshotBuffer.GetWriteBuffer());
                }

				// publish the snapshot and results to the main thread
                {
                    std::scoped_lock lock(mutex);
                    if (step)
                    {
                        snapshotBuffer.Publish();
                        stepInProgress = false;
                    }
                    physicsPacket.PublishResults();
                }
            }

			// clean up the physics context
            ReleasePhysicsContext();
        }

    private:
        void StepSimulation(float fixedDelta);
        void CaptureSnapshot(eastl::vector<BodyTransform>& out) const;

    private:
        Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle CreateBody(const CreateBodyCommand& command);
        void DestroyBody(Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle handle);
        void SetBodyTransform(const SetTransformCommand& command);
        inline void CreateBody(const PhysicsPacket::QueuedBodyCreate& create)
        {
            physicsPacket.PushCreateResult({ create.Command.RequestId, this->CreateBody(create.Command) }, create.Registered);
        }

    public:
        inline void Submit(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, const CreateBodyCommand& command)
        {
            physicsPacket.PushCommand(command, false);
        }
        inline void Submit(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, const DestroyBodyCommand& command)
        {
            physicsPacket.PushCommand(command);
        }
        inline void Submit(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, const SetTransformCommand& command)
        {
            physicsPacket.PushCommand(command);
        }
        inline void SubmitBody(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, uint64_t key, const BodyDescription& description, bool simulate)
        {
            bodyRegistry.SubmitBody(physicsPacket, key, description, simulate);
        }

    public:
        inline void ReadResults(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, PhysicsSnapshot& snapshot, eastl::vector<PhysicsBodyCreateResult>& creates)
        {
            creates.clear();
            std::scoped_lock readLock(snapshotReadMutex);
            SnapshotBuffer::View latest;
            {
                std::scoped_lock lock(mutex);
                latest = snapshotBuffer.ReadLatest();
                physicsPacket.ReadCreateResults(creates, false);
            }

            if (snapshot.StepSequence == latest.StepSequence && snapshot.StepCompletionTime == latest.StepCompletionTime)
                return;

            snapshot.Prev.assign(latest.Prev.data(), latest.Prev.data() + latest.Prev.size());
            snapshot.Curr.assign(latest.Curr.data(), latest.Curr.data() + latest.Curr.size());
            snapshot.StepCompletionTime = latest.StepCompletionTime;
            snapshot.StepSequence = latest.StepSequence;
        }
        inline Pitaya::Core::SlotMap<Pitaya::Physics::PhysicsBody>::Handle GetBodyHandle(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, uint64_t key) const
        {
            return bodyRegistry.GetBodyHandle(key);
        }
        inline std::span<const BodyPose> ReadBodyTransforms(Pitaya::Core::PassKey<Pitaya::Engine::Engine>)
        {
            std::unique_lock readLock(snapshotReadMutex, std::try_to_lock);
            if (!readLock.owns_lock())
                return {};

            return bodyRegistry.ReadBodyTransforms(this, wasSimulating);
        }

    private:
        inline bool TryReadBodyResults(SnapshotBuffer::View& snapshot, eastl::vector<PhysicsBodyCreateResult>& creates)
        {
            creates.clear();
            std::unique_lock lock(mutex, std::try_to_lock);
            if (!lock.owns_lock())
                return false;

            snapshot = snapshotBuffer.ReadLatest();
            physicsPacket.ReadCreateResults(creates, true);
            return true;
        }

    private:
        inline static void PhysicsThreadEntry(void* physicsSimulator, void*)
        {
            static_cast<Pitaya::Physics::PhysicsSimulator*>(physicsSimulator)->PhysicsThread();
        }

    public:
        inline static constexpr float FixedTimestep = 1.0f / 60.0f;

    private:
        inline static constexpr uint32_t MaxFixedUpdateExecuteTimes = 5;
        inline static constexpr size_t InitialBodyCapacity = 256;

    private:
        std::mutex mutex;
        std::mutex snapshotReadMutex; // Serializes snapshot borrows outside the handoff lock.
        std::condition_variable condition;
        Pitaya::Core::Thread::Identifier physicsThread;

        Pitaya::Core::Storage<sizeof(void*)> backendStorage;
        Pitaya::Physics::PhysicsSimulator::SnapshotBuffer snapshotBuffer;
        Pitaya::Physics::PhysicsSimulator::PhysicsPacket physicsPacket;
        Pitaya::Physics::PhysicsSimulator::BodyRegistry bodyRegistry;

        std::chrono::steady_clock::time_point lastFixedUpdateTime;
        float accumulator = 0.0f;
        bool wasSimulating = false;

        uint32_t pendingSteps = 0;
        bool stepInProgress = false;
        bool isRunning = false;
    };
}

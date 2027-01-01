#pragma once

namespace Pitaya::Core
{
    template <typename T>
    class Singleton
    {
    protected:
        Singleton() = default;
        ~Singleton() = default;

    public:
        Singleton(const Singleton&) = delete;
        Singleton& operator=(const Singleton&) = delete;
        Singleton(Singleton&&) = delete;
        Singleton& operator=(Singleton&&) = delete;
    
    public:
        static T& Instance();   // Define one explicit specialization per type so all DLLs share the same instance.
    };
}

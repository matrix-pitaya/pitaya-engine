#pragma once

#include<cstdint>
#include<filesystem>
#include<string>
#include<eastl/string.h>
#include<eastl/vector.h>
#include<glm.hpp>
#include<gtc/quaternion.hpp>

namespace Pitaya::Serialize
{
    class DeserializeContext
    {
    public:
        DeserializeContext() = default;
        virtual ~DeserializeContext() = default;

    public:
        virtual void LoadFromFile(const std::filesystem::path& file) = 0;
        virtual void LoadFromString(const std::string& data) = 0;
        virtual void LoadFromString(const eastl::string& data) = 0;
        virtual void LoadFromString(const char* data) = 0;

    public:
        virtual const DeserializeContext& GetSubContext(const std::string& key) const = 0;
        virtual const DeserializeContext& GetSubContext(const eastl::string& key) const = 0;
        virtual const DeserializeContext& GetSubContext(const char* key) const = 0;

    public:
        virtual bool HasSubContext(const std::string& key) const = 0;
        virtual bool HasSubContext(const eastl::string& key) const = 0;
        virtual bool HasSubContext(const char* key) const = 0;
        virtual bool IsNull() const = 0;
        // Strict mode requires an object with unique string keys in declaration order.
        virtual eastl::vector<eastl::string> GetAllSubKeys(bool strict = false) const = 0;

    public:
        virtual bool Read(const std::string& key, std::string& out) const = 0;
        virtual bool Read(const std::string& key, eastl::string& out) const = 0;
        virtual bool Read(const std::string& key, float& out) const = 0;
        virtual bool Read(const std::string& key, glm::vec2& out) const = 0;
        virtual bool Read(const std::string& key, glm::vec3& out) const = 0;
        virtual bool Read(const std::string& key, glm::vec4& out) const = 0;
        virtual bool Read(const std::string& key, int& out) const = 0;
        virtual bool Read(const std::string& key, glm::ivec2& out) const = 0;
        virtual bool Read(const std::string& key, glm::ivec3& out) const = 0;
        virtual bool Read(const std::string& key, glm::ivec4& out) const = 0;
        virtual bool Read(const std::string& key, bool& out) const = 0;
        virtual bool Read(const std::string& key, uint32_t& out) const = 0;

    public:
        virtual bool Read(const eastl::string& key, std::string& out) const = 0;
        virtual bool Read(const eastl::string& key, eastl::string& out) const = 0;
        virtual bool Read(const eastl::string& key, float& out) const = 0;
        virtual bool Read(const eastl::string& key, glm::vec2& out) const = 0;
        virtual bool Read(const eastl::string& key, glm::vec3& out) const = 0;
        virtual bool Read(const eastl::string& key, glm::vec4& out) const = 0;
        virtual bool Read(const eastl::string& key, int& out) const = 0;
        virtual bool Read(const eastl::string& key, glm::ivec2& out) const = 0;
        virtual bool Read(const eastl::string& key, glm::ivec3& out) const = 0;
        virtual bool Read(const eastl::string& key, glm::ivec4& out) const = 0;
        virtual bool Read(const eastl::string& key, bool& out) const = 0;
        virtual bool Read(const eastl::string& key, uint32_t& out) const = 0;

    public:
        virtual bool Read(const char* key, std::string& out) const = 0;
        virtual bool Read(const char* key, eastl::string& out) const = 0;
        virtual bool Read(const char* key, float& out) const = 0;
        virtual bool Read(const char* key, glm::vec2& out) const = 0;
        virtual bool Read(const char* key, glm::vec3& out) const = 0;
        virtual bool Read(const char* key, glm::vec4& out) const = 0;
        virtual bool Read(const char* key, int& out) const = 0;
        virtual bool Read(const char* key, glm::ivec2& out) const = 0;
        virtual bool Read(const char* key, glm::ivec3& out) const = 0;
        virtual bool Read(const char* key, glm::ivec4& out) const = 0;
        virtual bool Read(const char* key, bool& out) const = 0;
        virtual bool Read(const char* key, uint32_t& out) const = 0;
    };
}

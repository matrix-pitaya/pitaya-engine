#pragma once

#include<Serialize/Frontend/SerializeContext.h>
#include<Serialize/Frontend/DeserializeContext.h>

#include<yaml-cpp/yaml.h>

#include<memory>
#include<string>
#include<unordered_map>

namespace Pitaya::Serialize
{
    class YAMLSerializeContext : public SerializeContext
    {
    public:
        YAMLSerializeContext() = default;
        ~YAMLSerializeContext() override = default;
        YAMLSerializeContext(YAML::Node& parent, const std::string& key)
            : root(parent[key]), isSubContext(true) { }

    public:
        void OpenFile(const std::filesystem::path& file) override;
        void Save() override;

    public:
        SerializeContext& GetSubContext(const std::string& key) override;
        SerializeContext& GetSubContext(const eastl::string& key) override;
        SerializeContext& GetSubContext(const char* key) override;

    public:
        void Write(const std::string& key, const std::string& value) override;
        void Write(const std::string& key, const eastl::string& value) override;
        void Write(const std::string& key, const char* value) override;
        void Write(const std::string& key, float value) override;
        void Write(const std::string& key, glm::vec2 value) override;
        void Write(const std::string& key, glm::vec3 value) override;
        void Write(const std::string& key, glm::vec4 value) override;
        void Write(const std::string& key, int value) override;
        void Write(const std::string& key, glm::ivec2 value) override;
        void Write(const std::string& key, glm::ivec3 value) override;
        void Write(const std::string& key, glm::ivec4 value) override;
        void Write(const std::string& key, bool value) override;
        void Write(const std::string& key, uint32_t value) override;

    public:
        void Write(const eastl::string& key, const std::string& value) override;
        void Write(const eastl::string& key, const eastl::string& value) override;
        void Write(const eastl::string& key, const char* value) override;
        void Write(const eastl::string& key, float value) override;
        void Write(const eastl::string& key, glm::vec2 value) override;
        void Write(const eastl::string& key, glm::vec3 value) override;
        void Write(const eastl::string& key, glm::vec4 value) override;
        void Write(const eastl::string& key, int value) override;
        void Write(const eastl::string& key, glm::ivec2 value) override;
        void Write(const eastl::string& key, glm::ivec3 value) override;
        void Write(const eastl::string& key, glm::ivec4 value) override;
        void Write(const eastl::string& key, bool value) override;
        void Write(const eastl::string& key, uint32_t value) override;

    public:
        void Write(const char* key, const std::string& value) override;
        void Write(const char* key, const eastl::string& value) override;
        void Write(const char* key, const char* value) override;
        void Write(const char* key, float value) override;
        void Write(const char* key, glm::vec2 value) override;
        void Write(const char* key, glm::vec3 value) override;
        void Write(const char* key, glm::vec4 value) override;
        void Write(const char* key, int value) override;
        void Write(const char* key, glm::ivec2 value) override;
        void Write(const char* key, glm::ivec3 value) override;
        void Write(const char* key, glm::ivec4 value) override;
        void Write(const char* key, bool value) override;
        void Write(const char* key, uint32_t value) override;

    public:
        void ToString(std::string& out) const override;
        void ToString(eastl::string& out) const override;

    private:
        YAML::Node root;
        std::filesystem::path file;
        std::unordered_map<std::string, std::unique_ptr<YAMLSerializeContext>> subContexts;
        bool isSubContext = false;
    };

    class YAMLDeserializeContext : public DeserializeContext
    {
    public:
        YAMLDeserializeContext() = default;
        ~YAMLDeserializeContext() override = default;
        YAMLDeserializeContext(YAML::Node parent, const std::string& key)
            : isSubContext(true)
        {
            root = parent[key];
        }

    public:
        void LoadFromFile(const std::filesystem::path& file) override;
        void LoadFromString(const std::string& data) override;
        void LoadFromString(const eastl::string& data) override;
        void LoadFromString(const char* data) override;

    public:
        const DeserializeContext& GetSubContext(const std::string& key) const override;
        const DeserializeContext& GetSubContext(const eastl::string& key) const override;
        const DeserializeContext& GetSubContext(const char* key) const override;

    public:
        bool HasSubContext(const std::string& key) const override;
        bool HasSubContext(const eastl::string& key) const override;
        bool HasSubContext(const char* key) const override;
        bool IsNull() const override;
        eastl::vector<eastl::string> GetAllSubKeys(bool strict = false) const override;

    public:
        bool Read(const std::string& key, std::string& out) const override;
        bool Read(const std::string& key, eastl::string& out) const override;
        bool Read(const std::string& key, float& out) const override;
        bool Read(const std::string& key, glm::vec2& out) const override;
        bool Read(const std::string& key, glm::vec3& out) const override;
        bool Read(const std::string& key, glm::vec4& out) const override;
        bool Read(const std::string& key, int& out) const override;
        bool Read(const std::string& key, glm::ivec2& out) const override;
        bool Read(const std::string& key, glm::ivec3& out) const override;
        bool Read(const std::string& key, glm::ivec4& out) const override;
        bool Read(const std::string& key, bool& out) const override;
        bool Read(const std::string& key, uint32_t& out) const override;

    public:
        bool Read(const eastl::string& key, std::string& out) const override;
        bool Read(const eastl::string& key, eastl::string& out) const override;
        bool Read(const eastl::string& key, float& out) const override;
        bool Read(const eastl::string& key, glm::vec2& out) const override;
        bool Read(const eastl::string& key, glm::vec3& out) const override;
        bool Read(const eastl::string& key, glm::vec4& out) const override;
        bool Read(const eastl::string& key, int& out) const override;
        bool Read(const eastl::string& key, glm::ivec2& out) const override;
        bool Read(const eastl::string& key, glm::ivec3& out) const override;
        bool Read(const eastl::string& key, glm::ivec4& out) const override;
        bool Read(const eastl::string& key, bool& out) const override;
        bool Read(const eastl::string& key, uint32_t& out) const override;

    public:
        bool Read(const char* key, std::string& out) const override;
        bool Read(const char* key, eastl::string& out) const override;
        bool Read(const char* key, float& out) const override;
        bool Read(const char* key, glm::vec2& out) const override;
        bool Read(const char* key, glm::vec3& out) const override;
        bool Read(const char* key, glm::vec4& out) const override;
        bool Read(const char* key, int& out) const override;
        bool Read(const char* key, glm::ivec2& out) const override;
        bool Read(const char* key, glm::ivec3& out) const override;
        bool Read(const char* key, glm::ivec4& out) const override;
        bool Read(const char* key, bool& out) const override;
        bool Read(const char* key, uint32_t& out) const override;

    private:
        YAML::Node root;
        mutable std::unordered_map<std::string, std::unique_ptr<YAMLDeserializeContext>> subContexts;
        bool isSubContext = false;
    };
}

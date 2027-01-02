#include<Serialize/Backend/YAML/YAMLSerializeContext.h>
#include<Core/Utils/EASTL-STD-Transformer.h>
#include<Core/Utils/Path.h>

#include<IO/Common/FuncTable.h>
#include<eastl/string_view.h>
#include<eastl/unordered_set.h>
#include<string>
#include<filesystem>

void Pitaya::Serialize::YAMLSerializeContext::OpenFile(const std::filesystem::path& file)
{
    if (isSubContext)
        throw std::runtime_error("YAMLSerializeContext: Sub context cannot call OpenFile");

    this->file = file;
    root = YAML::Node();
    subContexts.clear();
}
void Pitaya::Serialize::YAMLSerializeContext::Save()
{
    if (isSubContext)
        throw std::runtime_error("YAMLSerializeContext: Sub context cannot call Save");

    if (file.empty()) 
        throw std::runtime_error("YamlSerializeContext: No file path set");

    const auto text = YAML::Dump(root);
    const auto target = Pitaya::IO::GetNativePath(file, Pitaya::IO::FileAccess::Write);
    if (target.empty() || (target.has_parent_path() && Pitaya::IO::CreateDirectories(target.parent_path()) != Pitaya::IO::FileResult::Success) ||
        Pitaya::IO::WriteText(target, text) != Pitaya::IO::FileResult::Success)
        throw std::runtime_error("YAMLSerializeContext: Failed to save " + Pitaya::Core::ToUTF8(file));
}
Pitaya::Serialize::SerializeContext& Pitaya::Serialize::YAMLSerializeContext::GetSubContext(const std::string& key)
{
    if (const auto it = subContexts.find(key); it != subContexts.end())
        return *it->second;

    return *subContexts.emplace(key, std::make_unique<YAMLSerializeContext>(root, key)).first->second;
}
Pitaya::Serialize::SerializeContext& Pitaya::Serialize::YAMLSerializeContext::GetSubContext(const eastl::string& key)
{
    return GetSubContext(Pitaya::Core::EASTL2STD<std::string>(key));
}
Pitaya::Serialize::SerializeContext& Pitaya::Serialize::YAMLSerializeContext::GetSubContext(const char* key)
{
    return GetSubContext(std::string(key));
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, const std::string& value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, const eastl::string& value)
{
    root[key] = Pitaya::Core::EASTL2STD<std::string>(value);
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, const char* value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, float value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, glm::vec2 value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, glm::vec3 value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, glm::vec4 value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, int value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, glm::ivec2 value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, glm::ivec3 value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, glm::ivec4 value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, bool value)
{
    root[key] = value;
}
void Pitaya::Serialize::YAMLSerializeContext::Write(const std::string& key, uint32_t value)
{
    root[key] = value;
}

#define YAML_WRITE_KEY_OVERLOADS(Type)                                                          \
void Pitaya::Serialize::YAMLSerializeContext::Write(const eastl::string& key, Type value)       \
{                                                                                               \
    Write(Pitaya::Core::EASTL2STD<std::string>(key), value);                                    \
}                                                                                               \
void Pitaya::Serialize::YAMLSerializeContext::Write(const char* key, Type value)                \
{                                                                                               \
    Write(std::string(key), value);                                                             \
}

YAML_WRITE_KEY_OVERLOADS(const std::string&)
YAML_WRITE_KEY_OVERLOADS(const eastl::string&)
YAML_WRITE_KEY_OVERLOADS(const char*)
YAML_WRITE_KEY_OVERLOADS(float)
YAML_WRITE_KEY_OVERLOADS(glm::vec2)
YAML_WRITE_KEY_OVERLOADS(glm::vec3)
YAML_WRITE_KEY_OVERLOADS(glm::vec4)
YAML_WRITE_KEY_OVERLOADS(int)
YAML_WRITE_KEY_OVERLOADS(glm::ivec2)
YAML_WRITE_KEY_OVERLOADS(glm::ivec3)
YAML_WRITE_KEY_OVERLOADS(glm::ivec4)
YAML_WRITE_KEY_OVERLOADS(bool)
YAML_WRITE_KEY_OVERLOADS(uint32_t)

#undef YAML_WRITE_KEY_OVERLOADS

void Pitaya::Serialize::YAMLSerializeContext::ToString(std::string& out) const
{
    out = YAML::Dump(root);
}
void Pitaya::Serialize::YAMLSerializeContext::ToString(eastl::string& out) const
{
    const auto data = YAML::Dump(root);
    out.assign(data.data(), data.size());
}

void Pitaya::Serialize::YAMLDeserializeContext::LoadFromFile(const std::filesystem::path& file)
{
    if (isSubContext)
        throw std::runtime_error("YAMLDeserializeContext: Sub context cannot call LoadFromFile");

    std::ifstream stream;
    if (Pitaya::IO::OpenRead(file, stream) != Pitaya::IO::FileResult::Success)
        throw std::runtime_error("YAMLDeserializeContext: Failed to open " + Pitaya::Core::ToUTF8(file));

    try
    {
        root = YAML::Load(stream);
        if (stream.bad())
            throw std::runtime_error("YAMLDeserializeContext: Read failed " + Pitaya::Core::ToUTF8(file));
        subContexts.clear();
    }
    catch (const YAML::Exception& e) 
    {
        throw std::runtime_error("YamlDeserializeContext: Parse failed - " + std::string(e.what()));
    }
}
void Pitaya::Serialize::YAMLDeserializeContext::LoadFromString(const std::string& data)
{
    if (isSubContext)
        throw std::runtime_error("YAMLDeserializeContext: Sub context cannot call LoadFromString");

    try 
    {
        root = YAML::Load(data);
        subContexts.clear();
    }
    catch (const YAML::Exception& e) 
    {
        throw std::runtime_error("YamlDeserializeContext: Parse string failed - " + std::string(e.what()));
    }
}
void Pitaya::Serialize::YAMLDeserializeContext::LoadFromString(const eastl::string& data)
{
    LoadFromString(Pitaya::Core::EASTL2STD<std::string>(data));
}
void Pitaya::Serialize::YAMLDeserializeContext::LoadFromString(const char* data)
{
    LoadFromString(std::string(data));
}
const Pitaya::Serialize::DeserializeContext& Pitaya::Serialize::YAMLDeserializeContext::GetSubContext(const std::string& key) const
{
    if (const auto it = subContexts.find(key); it != subContexts.end())
        return *it->second;

    return *subContexts.emplace(key, std::make_unique<YAMLDeserializeContext>(root, key)).first->second;
}
const Pitaya::Serialize::DeserializeContext& Pitaya::Serialize::YAMLDeserializeContext::GetSubContext(const eastl::string& key) const
{
    return GetSubContext(Pitaya::Core::EASTL2STD<std::string>(key));
}
const Pitaya::Serialize::DeserializeContext& Pitaya::Serialize::YAMLDeserializeContext::GetSubContext(const char* key) const
{
    return GetSubContext(std::string(key));
}
bool Pitaya::Serialize::YAMLDeserializeContext::HasSubContext(const std::string& key) const
{
    const auto node = root[key];
    return node && !node.IsNull();
}
bool Pitaya::Serialize::YAMLDeserializeContext::HasSubContext(const eastl::string& key) const
{
    return HasSubContext(Pitaya::Core::EASTL2STD<std::string>(key));
}
bool Pitaya::Serialize::YAMLDeserializeContext::HasSubContext(const char* key) const
{
    return HasSubContext(std::string(key));
}
bool Pitaya::Serialize::YAMLDeserializeContext::IsNull() const
{
    return root.IsNull();
}
eastl::vector<eastl::string> Pitaya::Serialize::YAMLDeserializeContext::GetAllSubKeys(bool strict) const
{
    eastl::vector<eastl::string> keys;
    if (!root.IsMap())
    {
        if (strict)
            throw std::runtime_error("Expected an object.");

        return keys;
    }

    eastl::unordered_set<eastl::string_view> seen;
    keys.reserve(root.size());
    for (const auto& pair : root)
    {
        if (!pair.first.IsScalar())
        {
            if (strict)
                throw std::runtime_error("Expected a scalar object key.");

            continue;
        }

        const auto& key = pair.first.Scalar();
        if (strict && !seen.emplace(key.data(), key.size()).second)
            throw std::runtime_error("Duplicate object key " + key);

        keys.emplace_back(key.data(), key.size());
    }
    return keys;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, std::string& out) const
{
    const auto node = root[key];
    if (!node || !node.IsScalar()) { return false; }

    out = node.Scalar();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, eastl::string& out) const
{
    const auto node = root[key];
    if (!node || !node.IsScalar()) { return false; }

    const auto& value = node.Scalar();
    out.assign(value.data(), value.size());
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, float& out) const
{
    const auto node = root[key];
    if (!node || !node.IsScalar()) { return false; }

    out = node.as<float>();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, glm::vec2& out) const
{
    const auto node = root[key];
    if (!node || !node.IsSequence()) { return false; }

    out = node.as<glm::vec2>();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, glm::vec3& out) const
{
    const auto node = root[key];
    if (!node || !node.IsSequence()) { return false; }

    out = node.as<glm::vec3>();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, glm::vec4& out) const
{
    const auto node = root[key];
    if (!node || !node.IsSequence()) { return false; }

    out = node.as<glm::vec4>();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, int& out) const
{
    const auto node = root[key];
    if (!node || !node.IsScalar()) { return false; }

    out = node.as<int>();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, glm::ivec2& out) const
{
    const auto node = root[key];
    if (!node || !node.IsSequence()) { return false; }

    out = node.as<glm::ivec2>();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, glm::ivec3& out) const
{
    const auto node = root[key];
    if (!node || !node.IsSequence()) { return false; }

    out = node.as<glm::ivec3>();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, glm::ivec4& out) const
{
    const auto node = root[key];
    if (!node || !node.IsSequence()) { return false; }

    out = node.as<glm::ivec4>();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, bool& out) const
{
    const auto node = root[key];
    if (!node || !node.IsScalar()) { return false; }

    out = node.as<bool>();
    return true;
}
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const std::string& key, uint32_t& out) const
{
    const auto node = root[key];
    if (!node || !node.IsScalar()) { return false; }

    out = node.as<uint32_t>();
    return true;
}

#define YAML_READ_KEY_OVERLOADS(Type)                                                           \
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const eastl::string& key, Type& out) const \
{                                                                                               \
    return Read(Pitaya::Core::EASTL2STD<std::string>(key), out);                                \
}                                                                                               \
bool Pitaya::Serialize::YAMLDeserializeContext::Read(const char* key, Type& out) const          \
{                                                                                               \
    return Read(std::string(key), out);                                                         \
}

YAML_READ_KEY_OVERLOADS(std::string)
YAML_READ_KEY_OVERLOADS(eastl::string)
YAML_READ_KEY_OVERLOADS(float)
YAML_READ_KEY_OVERLOADS(glm::vec2)
YAML_READ_KEY_OVERLOADS(glm::vec3)
YAML_READ_KEY_OVERLOADS(glm::vec4)
YAML_READ_KEY_OVERLOADS(int)
YAML_READ_KEY_OVERLOADS(glm::ivec2)
YAML_READ_KEY_OVERLOADS(glm::ivec3)
YAML_READ_KEY_OVERLOADS(glm::ivec4)
YAML_READ_KEY_OVERLOADS(bool)
YAML_READ_KEY_OVERLOADS(uint32_t)

#undef YAML_READ_KEY_OVERLOADS

namespace YAML 
{
    template<>
    struct convert<glm::vec2> 
    {
        static Node encode(const glm::vec2& rhs) 
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            return node;
        }

        static bool decode(const Node& node, glm::vec2& rhs) 
        {
            if (!node.IsSequence() || node.size() != 2) { return false; }
            rhs.x = node[0].as<float>();
            rhs.y = node[1].as<float>();
            return true;
        }
    };
    template<>
    struct convert<glm::vec3> 
    {
        static Node encode(const glm::vec3& rhs) 
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            node.push_back(rhs.z);
            return node;
        }

        static bool decode(const Node& node, glm::vec3& rhs) 
        {
            if (!node.IsSequence() || node.size() != 3) { return false; }
            rhs.x = node[0].as<float>();
            rhs.y = node[1].as<float>();
            rhs.z = node[2].as<float>();
            return true;
        }
    };
    template<>
    struct convert<glm::vec4> 
    {
        static Node encode(const glm::vec4& rhs) 
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            node.push_back(rhs.z);
            node.push_back(rhs.w);
            return node;
        }

        static bool decode(const Node& node, glm::vec4& rhs) 
        {
            if (!node.IsSequence() || node.size() != 4) { return false; }
            rhs.x = node[0].as<float>();
            rhs.y = node[1].as<float>();
            rhs.z = node[2].as<float>();
            rhs.w = node[3].as<float>();
            return true;
        }
    };
    template<>
    struct convert<glm::quat> 
    {
        static Node encode(const glm::quat& rhs) 
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            node.push_back(rhs.z);
            node.push_back(rhs.w);
            return node;
        }

        static bool decode(const Node& node, glm::quat& rhs) 
        {
            if (!node.IsSequence() || node.size() != 4) { return false; }
            rhs.x = node[0].as<float>();
            rhs.y = node[1].as<float>();
            rhs.z = node[2].as<float>();
            rhs.w = node[3].as<float>();
            return true;
        }
    };

    template<>
    struct convert<glm::ivec2>
    {
        static Node encode(const glm::ivec2& rhs)
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            return node;
        }

        static bool decode(const Node& node, glm::ivec2& rhs)
        {
            if (!node.IsSequence() || node.size() != 2) { return false; }
            rhs.x = node[0].as<int>();
            rhs.y = node[1].as<int>();
            return true;
        }
    };
    template<>
    struct convert<glm::ivec3>
    {
        static Node encode(const glm::ivec3& rhs)
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            node.push_back(rhs.z);
            return node;
        }

        static bool decode(const Node& node, glm::ivec3& rhs)
        {
            if (!node.IsSequence() || node.size() != 3) { return false; }
            rhs.x = node[0].as<int>();
            rhs.y = node[1].as<int>();
            rhs.z = node[2].as<int>();
            return true;
        }
    };
    template<>
    struct convert<glm::ivec4>
    {
        static Node encode(const glm::ivec4& rhs)
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            node.push_back(rhs.z);
            node.push_back(rhs.w);
            return node;
        }

        static bool decode(const Node& node, glm::ivec4& rhs)
        {
            if (!node.IsSequence() || node.size() != 4) { return false; }
            rhs.x = node[0].as<int>();
            rhs.y = node[1].as<int>();
            rhs.z = node[2].as<int>();
            rhs.w = node[3].as<int>();
            return true;
        }
    };
}

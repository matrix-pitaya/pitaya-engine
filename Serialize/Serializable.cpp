#include<Serialize/Serializable.h>
#include<Serialize/Backend/YAML/YAMLSerializeContext.h>
#include<Core/Utils/EASTL-STD-Transformer.h>
#include<Log/Common/FuncTable.h>
#include<memory>

namespace
{
    inline std::unique_ptr<Pitaya::Serialize::SerializeContext> CreateSerializeContext(Pitaya::Serialize::API api)
    {
        switch (api)
        {
            case Pitaya::Serialize::API::YAML:
                return std::make_unique<Pitaya::Serialize::YAMLSerializeContext>();

            case Pitaya::Serialize::API::Unknown:
                Pitaya::Log::Error("unknown serialize api, create yaml serialize context");
                return std::make_unique<Pitaya::Serialize::YAMLSerializeContext>();

            default:
                Pitaya::Log::Error("unknown serialize api, create yaml serialize context");
                return std::make_unique<Pitaya::Serialize::YAMLSerializeContext>();
        }
    }
    inline std::unique_ptr<Pitaya::Serialize::DeserializeContext> CreateDeserializeContext(Pitaya::Serialize::API api)
    {
        switch (api)
        {
            case Pitaya::Serialize::API::YAML:
                return std::make_unique<Pitaya::Serialize::YAMLDeserializeContext>();

            case Pitaya::Serialize::API::Unknown:
                Pitaya::Log::Error("unknown serialize api, create yaml deserialize context");
                return std::make_unique<Pitaya::Serialize::YAMLDeserializeContext>();

            default:
                Pitaya::Log::Error("unknown serialize api, create yaml deserialize context");
                return std::make_unique<Pitaya::Serialize::YAMLDeserializeContext>();
        }
    }
}

bool Pitaya::Serialize::Serializable::SerializeToFile(const std::filesystem::path& file, Pitaya::Serialize::API api) const
{
    std::unique_ptr<SerializeContext> context = CreateSerializeContext(api);
    if (!context)
    {
        Pitaya::Log::Error("serialize context create fail, path:{}", file.string());
        return false;
    }

    try 
    { 
        context->OpenFile(file);
        Serialize(*context);
        context->Save();
        return true;
    }
    catch (const std::exception& e)
    {
        Pitaya::Log::Error("serialize fail, path:{}, error:{}", file.string(), e.what());
        return false;
    }
}
bool Pitaya::Serialize::Serializable::DeserializeFromFile(const std::filesystem::path& file, Pitaya::Serialize::API api)
{
    std::unique_ptr<DeserializeContext> context = CreateDeserializeContext(api);
    if (!context)
    {
        Pitaya::Log::Error("deseria context create fail, path:{}", file.string());
        return false;
    }

    try
    {
        context->LoadFromFile(file);
        Deserialize(*context);
        return true;
    }
    catch (const std::exception& e)
    {
        Pitaya::Log::Error("deserialize fail, path:{}, error:{}", file.string(), e.what());
        return false;
    }
}
bool Pitaya::Serialize::Serializable::SerializeToString(std::string& data, Pitaya::Serialize::API api) const
{
    std::unique_ptr<SerializeContext> context = CreateSerializeContext(api);
    if (!context)
    {
        Pitaya::Log::Error("serialize context create fail");
        return false;
    }

    Serialize(*context);
    context->ToString(data);
    return true;
}
bool Pitaya::Serialize::Serializable::SerializeToString(eastl::string& data, Pitaya::Serialize::API api) const
{
    std::unique_ptr<SerializeContext> context = CreateSerializeContext(api);
    if (!context)
    {
        Pitaya::Log::Error("serialize context create fail");
        return false;
    }

    Serialize(*context);
    context->ToString(data);
    return true;
}
bool Pitaya::Serialize::Serializable::DeserializeFromString(const std::string& data, Pitaya::Serialize::API api)
{
    std::unique_ptr<DeserializeContext> context = CreateDeserializeContext(api);
    if (!context)
    {
        Pitaya::Log::Error("deseria context create fail, data:{}", data);
        return false;
    }

    try
    {
        context->LoadFromString(data);
        Deserialize(*context);
        return true;
    }
    catch (const std::exception& e)
    {
        Pitaya::Log::Error("deserialize fail, load string error, data: {}"  ", error{}", data, e.what());
        return false;
    }
}
bool Pitaya::Serialize::Serializable::DeserializeFromString(const eastl::string& data, Pitaya::Serialize::API api)
{
    std::unique_ptr<DeserializeContext> context = CreateDeserializeContext(api);
    if (!context)
    {
        Pitaya::Log::Error("deseria context create fail, data:{}", data);
        return false;
    }

    try
    {
        context->LoadFromString(data);
        Deserialize(*context);
        return true;
    }
    catch (const std::exception& e)
    {
        Pitaya::Log::Error("deserialize fail, load string error, data: {}"  ", error{}", data, e.what());
        return false;
    }
}
bool Pitaya::Serialize::Serializable::DeserializeFromString(const char* data, Pitaya::Serialize::API api)
{
    std::unique_ptr<DeserializeContext> context = CreateDeserializeContext(api);
    if (!context)
    {
        Pitaya::Log::Error("deseria context create fail, data:{}", data);
        return false;
    }

    try
    {
        context->LoadFromString(data);
        Deserialize(*context);
        return true;
    }
    catch (const std::exception& e)
    {
        Pitaya::Log::Error("deserialize fail, load string error, data:{}, error:{}", data, e.what());
        return false;
    }
}

#pragma once

#include<concepts>
#include<type_traits>
#include<functional>
#include<eastl/functional.h>
#include<eastl/string.h>
#include<eastl/string_view.h>
#include<string>
#include<string_view>

namespace Pitaya::Core
{
    template<typename String>
    concept StringType = std::same_as<String, eastl::string> || std::same_as<String, std::string>;

    template<typename StringView>
    concept StringViewType = std::same_as<StringView, eastl::string_view> || std::same_as<StringView, std::string_view>;

    template<typename T>
    concept StringSource = StringType<T> || StringViewType<T> || std::convertible_to<const T&, const char*>;

    template<typename String>
    concept STDStringOrView = std::same_as<String, std::string> || std::same_as<String, std::string_view>;

    template<typename String>
    concept EASTLStringOrView = std::same_as<String, eastl::string> || std::same_as<String, eastl::string_view>;

    template<typename Key>
    using DefaultHash = std::conditional_t<std::is_invocable_v<std::hash<Key>, const Key&>, std::hash<Key>, eastl::hash<Key>>;
}

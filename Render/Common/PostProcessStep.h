#pragma once

#include<Graphic/Common/Identifier.h>
#include<Render/Common/PostProcessType.h>
#include<Render/Common/PostProcessParams.h>

#include<algorithm>
#include<array>
#include<cstdint>
#include<cstddef>
#include<cstring>

namespace Pitaya::Render
{
    struct PostProcessStep
    {
        inline static constexpr const size_t UniformBufferBytes =
            std::max({ sizeof(BloomParams), sizeof(ToneMappingParams), sizeof(GammaCorrectionParams) });

        std::array<std::byte, UniformBufferBytes> ShaderParams = {};
        PostProcessType Type = PostProcessType::Invalid;
        uint32_t Size = 0;

        template<PostProcessParamsType T>
        inline void SetParams(const T& data)
        {
            static_assert(sizeof(T) <= UniformBufferBytes, "Requested number of bytes exceeds the maximum");

            std::memcpy(ShaderParams.data(), &data, sizeof(T));
            Size = sizeof(T);
            Type = T::Type;
        }
    };
}

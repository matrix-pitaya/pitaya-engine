#pragma once

#include<Core/Layout/def.h>
#include<Render/Common/PostProcessType.h>
#include<type_traits>

namespace Pitaya::Render
{
    // Store shader booleans as 32-bit integers for std140 alignment. Use 1 for true and 0 for false.
    struct STD140_LAYOUT BloomParams
    {
        inline static constexpr const PostProcessType Type = PostProcessType::Bloom;

        float Threshold = 1.0f;       
        float Intensity = 0.5f;        
    };

    struct STD140_LAYOUT ToneMappingParams
    {
        inline static constexpr const PostProcessType Type = PostProcessType::ToneMapping;

        float Exposure = 1.0f;
    };

    struct STD140_LAYOUT GammaCorrectionParams
    {
        inline static constexpr const PostProcessType Type = PostProcessType::GammaCorrection;

        float Gamma = 2.2f;    
    };
}

template <typename T>
concept PostProcessParamsType =
std::is_same_v<T, Pitaya::Render::BloomParams> ||
std::is_same_v<T, Pitaya::Render::ToneMappingParams> ||
std::is_same_v<T, Pitaya::Render::GammaCorrectionParams>;

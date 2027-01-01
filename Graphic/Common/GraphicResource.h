#pragma once

#include<type_traits>

namespace Pitaya::Graphic
{
    struct Texture2D;
    class Texture2DArray;
    class TextureCubemap;

    class Shader;

    class VertexArray;
    class VertexBuffer;
    class IndexBuffer;

    class UniformBuffer;
    class ShaderStorageBuffer;

    class FrameBuffer;
}

template <typename T>
concept GraphicResource =
    std::is_same_v<T, Pitaya::Graphic::Texture2D> ||
    std::is_same_v<T, Pitaya::Graphic::TextureCubemap> ||
    std::is_same_v<T, Pitaya::Graphic::Shader> ||
    std::is_same_v<T, Pitaya::Graphic::VertexArray> ||
    std::is_same_v<T, Pitaya::Graphic::VertexBuffer> ||
    std::is_same_v<T, Pitaya::Graphic::Texture2DArray> ||
    std::is_same_v<T, Pitaya::Graphic::IndexBuffer> ||
    std::is_same_v<T, Pitaya::Graphic::UniformBuffer> ||
    std::is_same_v<T, Pitaya::Graphic::ShaderStorageBuffer> ||
    std::is_same_v<T, Pitaya::Graphic::FrameBuffer>;

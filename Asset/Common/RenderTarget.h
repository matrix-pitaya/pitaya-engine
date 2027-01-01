#pragma once

#include<Core/Color/Color.h>
#include<Core/Identifier/GUID.h>
#include<Core/Container/SlotMap.h>
#include<Graphic/Common/PixelFormat.h>
#include<Graphic/Frontend/Buffer/FrameBuffer.h>
#include<Serialize/Serializable.h>
#include<eastl/string.h>
#include<array>

namespace Pitaya::Asset
{
	struct RenderTarget : public Pitaya::Serialize::Serializable
	{
        Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle SceneFrameBufferHandle;
		Pitaya::Graphic::FrameBufferSpecification SceneFrameBufferSpecification = { 1600, 900, 4, Pitaya::Graphic::PixelFormat::RGBA16F, Pitaya::Graphic::PixelFormat::Depth24_Stencil8 };

		std::array<Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle, 2> PingPongFrameBufferHandles = {};
		Pitaya::Graphic::FrameBufferSpecification PingPongFrameBufferSpecification = { 1600, 900, 1, Pitaya::Graphic::PixelFormat::RGBA16F, Pitaya::Graphic::PixelFormat::Invalid };

		Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle FinalFrameBufferHandle;
		Pitaya::Graphic::FrameBufferSpecification FinalFrameBufferSpecification = { 1600, 900, 1, Pitaya::Graphic::PixelFormat::RGBA8,    Pitaya::Graphic::PixelFormat::Invalid };

		Pitaya::Core::Color ClearColor = Pitaya::Core::Color::SkyBlue;
		bool ClearDepth = true;
		bool ClearStencil = true;

    public:
		inline bool HasFrameBuffers() const noexcept
		{
			return SceneFrameBufferHandle && PingPongFrameBufferHandles[0] &&
				PingPongFrameBufferHandles[1] && FinalFrameBufferHandle;
		}

    private:
        void Serialize(Pitaya::Serialize::SerializeContext& context) const override
        {
            auto SerializeFrameBufferSpecification = [](Pitaya::Serialize::SerializeContext& context, const eastl::string& name, const Pitaya::Graphic::FrameBufferSpecification& spec)
                {
                    auto& subContext = context.GetSubContext(name);
                    subContext.Write("Width", spec.Width);
                    subContext.Write("Height", spec.Height);
                    subContext.Write("Samples", spec.Samples);
                    subContext.Write("ColorFormat", Pitaya::Graphic::GetPixelFormatName(spec.ColorFormat));
                    subContext.Write("DepthFormat", Pitaya::Graphic::GetPixelFormatName(spec.DepthFormat));
                };
            SerializeFrameBufferSpecification(context, "SceneSpec", SceneFrameBufferSpecification);
            SerializeFrameBufferSpecification(context, "PingPongSpec", PingPongFrameBufferSpecification);
            SerializeFrameBufferSpecification(context, "FinalSpec", FinalFrameBufferSpecification);

            auto& clear = context.GetSubContext("Clear");
            clear.Write("Color", ClearColor);
            clear.Write("Depth", ClearDepth);
            clear.Write("Stencil", ClearStencil);
        }
        void Deserialize(const Pitaya::Serialize::DeserializeContext& context) override
        {
            auto DeserializeFrameBufferSpecification = [](const Pitaya::Serialize::DeserializeContext& context, const eastl::string& name, Pitaya::Graphic::FrameBufferSpecification& spec)
                {
                    if (context.HasSubContext(name))
                    {
                        const auto& subContext = context.GetSubContext(name);
                        int out_int; bool out_bool; eastl::string out_fmt;
                        if (subContext.Read("Width", out_int)) { spec.Width = out_int; }
                        if (subContext.Read("Height", out_int)) { spec.Height = out_int; }
                        if (subContext.Read("Samples", out_int)) { spec.Samples = out_int; }
                        if (subContext.Read("ColorFormat", out_fmt)) { spec.ColorFormat = Pitaya::Graphic::ToEnum<Pitaya::Graphic::PixelFormat>(out_fmt); }
                        if (subContext.Read("DepthFormat", out_fmt)) { spec.DepthFormat = Pitaya::Graphic::ToEnum<Pitaya::Graphic::PixelFormat>(out_fmt); }
                    }
                };
            DeserializeFrameBufferSpecification(context, "SceneSpec", SceneFrameBufferSpecification);
            DeserializeFrameBufferSpecification(context, "PingPongSpec", PingPongFrameBufferSpecification);
            DeserializeFrameBufferSpecification(context, "FinalSpec", FinalFrameBufferSpecification);

            if (context.HasSubContext("Clear"))
            {
                const auto& clear = context.GetSubContext("Clear");
                glm::vec4 out_vec4; bool out_bool;
                if (clear.Read("Color", out_vec4)) { ClearColor = out_vec4; }
                if (clear.Read("Depth", out_bool)) { ClearDepth = out_bool; }
                if (clear.Read("Stencil", out_bool)) { ClearStencil = out_bool; }
            }
        }
    };
}

#pragma once


#include<Core/Container/SlotMap.h>
#include<Context/Context.h>
#include<Graphic/Layout/BufferLayout.h>
#include<Graphic/Common/GraphicResource.h>
#include<Graphic/Common/FrameBufferSpecification.h>
#include<Graphic/Frontend/Texture/Texture2D.h>
#include<stdexcept>
#include<cstddef>

namespace Pitaya::Engine
{
	template<>
	struct FuncTable<Pitaya::Graphic::GraphicsDevice>
	{
		friend class Pitaya::Engine::Engine;
	private:
		FuncTable() = default;
		~FuncTable() = default;

	public:
		FuncTable(const FuncTable&) = delete;
		FuncTable& operator=(const FuncTable&) = delete;
		FuncTable(FuncTable&&) = delete;
		FuncTable& operator=(FuncTable&&) = delete;

	public:
		inline bool Verify() const
		{
			if (!OnDestroyAllGPUResource) { throw std::runtime_error("FuncTable miss [Graphic::DestroyAllGPUResource] Function!"); }
			if (!OnLinkVertexArray) { throw std::runtime_error("FuncTable miss [Graphic::LinkVertexArray] Function!"); }

			if (!OnCreateVertexArray) { throw std::runtime_error("FuncTable miss [Graphic::CreateVertexArray] Function!"); }
			if (!OnCreateVertexBuffer) { throw std::runtime_error("FuncTable miss [Graphic::CreateVertexBuffer] Function!"); }
			if (!OnCreateIndexBuffer) { throw std::runtime_error("FuncTable miss [Graphic::CreateIndexBuffer] Function!"); }
			if (!OnCreateShaderVF) { throw std::runtime_error("FuncTable miss [Graphic::CreateShaderVF] Function!"); }
			if (!OnCreateShaderVFG) { throw std::runtime_error("FuncTable miss [Graphic::CreateShaderVFG] Function!"); }
			if (!OnCreateTexture2D) { throw std::runtime_error("FuncTable miss [Graphic::CreateTexture2D] Function!"); }
			if (!OnCreateTexture2DArray) { throw std::runtime_error("FuncTable miss [Graphic::CreateTexture2DArray] Function!"); }
			if (!OnCreateTextureCubemap) { throw std::runtime_error("FuncTable miss [Graphic::CreateTextureCubemap] Function!"); }
			if (!OnCreateEmptyTextureCubemap) { throw std::runtime_error("FuncTable miss [Graphic::CreateEmptyTextureCubemap] Function!"); }
			if (!OnCreateUniformBuffer) { throw std::runtime_error("FuncTable miss [Graphic::CreateUniformBuffer] Function!"); }
			if (!OnCreateFrameBuffer) { throw std::runtime_error("FuncTable miss [Graphic::CreateFrameBuffer] Function!"); }
			if (!OnCreateEmptyFrameBuffer) { throw std::runtime_error("FuncTable miss [Graphic::CreateEmptyFrameBuffer] Function!"); }
			if (!OnCreateShaderStorageBuffer) { throw std::runtime_error("FuncTable miss [Graphic::CreateShaderStorageBuffer] Function!"); }

			if (!OnDestroyVertexArray) { throw std::runtime_error("FuncTable miss [Graphic::DestroyVertexArray] Function!"); }
			if (!OnDestroyVertexBuffer) { throw std::runtime_error("FuncTable miss [Graphic::DestroyVertexBuffer] Function!"); }
			if (!OnDestroyIndexBuffer) { throw std::runtime_error("FuncTable miss [Graphic::DestroyIndexBuffer] Function!"); }
			if (!OnDestroyShader) { throw std::runtime_error("FuncTable miss [Graphic::DestroyShader] Function!"); }
			if (!OnDestroyTexture2D) { throw std::runtime_error("FuncTable miss [Graphic::DestroyTexture2D] Function!"); }
			if (!OnDestroyTextureCubemap) { throw std::runtime_error("FuncTable miss [Graphic::DestroyTextureCubemap] Function!"); }
			if (!OnDestroyTexture2DArray) { throw std::runtime_error("FuncTable miss [Graphic::DestroyTexture2DArray] Function!"); }
			if (!OnDestroyUniformBuffer) { throw std::runtime_error("FuncTable miss [Graphic::DestroyUniformBuffer] Function!"); }
			if (!OnDestroyFrameBuffer) { throw std::runtime_error("FuncTable miss [Graphic::DestroyFrameBuffer] Function!"); }
			if (!OnDestroyShaderStorageBuffer) { throw std::runtime_error("FuncTable miss [Graphic::DestroyShaderStorageBuffer] Function!"); }

			if (!OnGetVertexArray) { throw std::runtime_error("FuncTable miss [Graphic::GetVertexArray] Function!"); }
			if (!OnGetVertexBuffer) { throw std::runtime_error("FuncTable miss [Graphic::GetVertexBuffer] Function!"); }
			if (!OnGetIndexBuffer) { throw std::runtime_error("FuncTable miss [Graphic::GetIndexBuffer] Function!"); }
			if (!OnGetShader) { throw std::runtime_error("FuncTable miss [Graphic::GetShader] Function!"); }
			if (!OnGetTexture2D) { throw std::runtime_error("FuncTable miss [Graphic::GetTexture2D] Function!"); }
			if (!OnGetTextureCubemap) { throw std::runtime_error("FuncTable miss [Graphic::GetTextureCubemap] Function!"); }
			if (!OnGetTexture2DArray) { throw std::runtime_error("FuncTable miss [Graphic::GetTexture2DArray] Function!"); }
			if (!OnGetUniformBuffer) { throw std::runtime_error("FuncTable miss [Graphic::GetUniformBuffer] Function!"); }
			if (!OnGetFrameBuffer) { throw std::runtime_error("FuncTable miss [Graphic::GetFrameBuffer] Function!"); }
			if (!OnGetShaderStorageBuffer) { throw std::runtime_error("FuncTable miss [Graphic::GetShaderStorageBuffer] Function!"); }

			return true;
		}
		inline void Nullify() noexcept
		{
			OnDestroyAllGPUResource = nullptr;
			OnLinkVertexArray = nullptr;

			OnCreateVertexArray = nullptr;
			OnCreateVertexBuffer = nullptr;
			OnCreateIndexBuffer = nullptr;
			OnCreateShaderVF = nullptr;
			OnCreateShaderVFG = nullptr;
			OnCreateTexture2D = nullptr;
			OnCreateTextureCubemap = nullptr;
			OnCreateEmptyTextureCubemap = nullptr;
			OnCreateTexture2DArray = nullptr;
			OnCreateUniformBuffer = nullptr;
			OnCreateFrameBuffer = nullptr;
			OnCreateEmptyFrameBuffer = nullptr;
			OnCreateShaderStorageBuffer = nullptr;

			OnDestroyVertexArray = nullptr;
			OnDestroyVertexBuffer= nullptr;
			OnDestroyIndexBuffer = nullptr;
			OnDestroyShader = nullptr;
			OnDestroyTexture2D = nullptr;
			OnDestroyTextureCubemap = nullptr;
			OnDestroyTexture2DArray = nullptr;
			OnDestroyUniformBuffer = nullptr;
			OnDestroyFrameBuffer = nullptr;
			OnDestroyShaderStorageBuffer = nullptr;

			OnGetVertexArray= nullptr;
			OnGetVertexBuffer = nullptr;
			OnGetIndexBuffer= nullptr;
			OnGetShader = nullptr;
			OnGetTexture2D = nullptr;
			OnGetTextureCubemap = nullptr;
			OnGetTexture2DArray = nullptr;
			OnGetUniformBuffer = nullptr;
			OnGetFrameBuffer = nullptr;
			OnGetShaderStorageBuffer = nullptr;
		}

	public:
		inline void InvokeOnDestroyAllGPUResource()
		{
			OnDestroyAllGPUResource();
		}
		inline bool InvokeOnLinkVertexArray(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle vaoHandle,
			Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle vboHandle, Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle eboHandle) const
		{
			return OnLinkVertexArray(vaoHandle, vboHandle, eboHandle);
		}

		inline auto InvokeOnCreateVertexArray() const
		{
			return OnCreateVertexArray();
		}
		inline auto InvokeOnCreateVertexBuffer(const float* vertices, uint32_t size, Pitaya::Graphic::BufferLayout layout) const
		{
			return OnCreateVertexBuffer(vertices, size, layout);
		}
		inline auto InvokeOnCreateIndexBuffer(const uint32_t* indices, uint32_t count) const
		{
			return OnCreateIndexBuffer(indices, count);
		}

		inline auto InvokeOnCreateShaderVF(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize) const
		{
			return OnCreateShaderVF(vertexSource, vertexSize, fragmentSource, fragmentSize);
		}
		inline auto InvokeOnCreateShaderVFG(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize, const char* geometrySource, size_t geometrySize) const
		{
			return OnCreateShaderVFG(vertexSource, vertexSize, fragmentSource, fragmentSize, geometrySource, geometrySize);
		}
		inline auto InvokeOnCreateTexture2D(const void* data, int width, int height, Pitaya::Graphic::PixelFormat format, bool isGenerateMipmap, bool isNearest, Pitaya::Graphic::Texture2D::AddressMode addressMode) const
		{
			return OnCreateTexture2D(data, width, height, format, isGenerateMipmap, isNearest, addressMode);
		}
		inline auto InvokeOnCreateTextureCubemap(const void** datas, const int* widths, const int* heights, Pitaya::Graphic::PixelFormat format, bool isGenerateMipmap, bool isNearest) const
		{
			return OnCreateTextureCubemap(datas, widths, heights, format, isGenerateMipmap, isNearest);
		}
		inline auto InvokeOnCreateEmptyTextureCubemap(int size, int mipLevels, Pitaya::Graphic::PixelFormat format) const
		{
			return OnCreateEmptyTextureCubemap(size, mipLevels, format);
		}
		inline auto InvokeOnCreateTexture2DArray(int width, int height, int layers, Pitaya::Graphic::PixelFormat format) const
		{
			return OnCreateTexture2DArray(width, height, layers, format);
		}
		inline auto InvokeOnCreateUniformBuffer(uint32_t size, uint32_t bindingPoint) const
		{
			return OnCreateUniformBuffer(size, bindingPoint);
		}
		inline auto InvokeOnCreateFrameBuffer(const Pitaya::Graphic::FrameBufferSpecification& spec) const
		{
			return OnCreateFrameBuffer(spec);
		}
		inline auto InvokeOnCreateEmptyFrameBuffer() const
		{
			return OnCreateEmptyFrameBuffer();
		}
		inline auto InvokeOnCreateShaderStorageBuffer(uint32_t size, uint32_t bindingPoint) const
		{
			return OnCreateShaderStorageBuffer(size, bindingPoint);
		}

		inline bool InvokeOnDestroyVertexArray(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle handle) const
		{
			return OnDestroyVertexArray(handle);
		}
		inline bool InvokeOnDestroyVertexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle handle) const
		{
			return OnDestroyVertexBuffer(handle);
		}
		inline bool InvokeOnDestroyIndexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle handle) const
		{
			return OnDestroyIndexBuffer(handle);
		}
		inline bool InvokeOnDestroyShader(Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle handle) const
		{
			return OnDestroyShader(handle);
		}
		inline bool InvokeOnDestroyTexture2D(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle handle) const
		{
			return OnDestroyTexture2D(handle);
		}
		inline bool InvokeOnDestroyTextureCubemap(Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle handle) const
		{
			return OnDestroyTextureCubemap(handle);
		}
		inline bool InvokeOnDestroyTexture2DArray(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle handle) const
		{
			return OnDestroyTexture2DArray(handle);
		}
		inline bool InvokeOnDestroyUniformBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle handle) const
		{
			return OnDestroyUniformBuffer(handle);
		}
		inline bool InvokeOnDestroyFrameBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle handle) const
		{
			return OnDestroyFrameBuffer(handle);
		}
		inline bool InvokeOnDestroyShaderStorageBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle handle) const
		{
			return OnDestroyShaderStorageBuffer(handle);
		}

		inline bool InvokeOnGetVertexArray(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle handle, Pitaya::Graphic::VertexArray& outItem) const
		{
			return OnGetVertexArray(handle, outItem);
		}
		inline bool InvokeOnGetVertexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle handle, Pitaya::Graphic::VertexBuffer& outItem) const
		{
			return OnGetVertexBuffer(handle, outItem);
		}
		inline bool InvokeOnGetIndexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle handle, Pitaya::Graphic::IndexBuffer& outItem) const
		{
			return OnGetIndexBuffer(handle, outItem);
		}
		inline bool InvokeOnGetShader(Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle handle, Pitaya::Graphic::Shader& outItem) const
		{
			return OnGetShader(handle, outItem);
		}
		inline bool InvokeOnGetTexture2D(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle handle, Pitaya::Graphic::Texture2D& outItem) const
		{
			return OnGetTexture2D(handle, outItem);
		}
		inline bool InvokeOnGetTextureCubemap(Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle handle, Pitaya::Graphic::TextureCubemap& outItem) const
		{
			return OnGetTextureCubemap(handle, outItem);
		}
		inline bool InvokeOnGetTexture2DArray(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle handle, Pitaya::Graphic::Texture2DArray& outItem) const
		{
			return OnGetTexture2DArray(handle, outItem);
		}
		inline bool InvokeOnGetUniformBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle handle, Pitaya::Graphic::UniformBuffer& outItem) const
		{
			return OnGetUniformBuffer(handle, outItem);
		}
		inline bool InvokeOnGetFrameBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle handle, Pitaya::Graphic::FrameBuffer& outItem) const
		{
			return OnGetFrameBuffer(handle, outItem);
		}
		inline bool InvokeOnGetShaderStorageBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle handle, Pitaya::Graphic::ShaderStorageBuffer& outItem) const
		{
			return OnGetShaderStorageBuffer(handle, outItem);
		}

	private:
		void (ENGINE_CALL *OnDestroyAllGPUResource)() = nullptr;
		bool (ENGINE_CALL* OnLinkVertexArray)(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle,
			Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle, Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle) = nullptr;

		Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle (ENGINE_CALL *OnCreateVertexArray)() = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle (ENGINE_CALL *OnCreateVertexBuffer)(const float*, uint32_t, Pitaya::Graphic::BufferLayout) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle (ENGINE_CALL *OnCreateIndexBuffer)(const uint32_t*, uint32_t) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle (ENGINE_CALL *OnCreateShaderVF)(const char*, size_t, const char*, size_t) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle  (ENGINE_CALL *OnCreateShaderVFG)(const char*, size_t, const char*, size_t, const char*, size_t) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle (ENGINE_CALL *OnCreateTexture2D)(const void*, int, int, Pitaya::Graphic::PixelFormat, bool, bool, Pitaya::Graphic::Texture2D::AddressMode) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle (ENGINE_CALL *OnCreateTextureCubemap)(const void**, const int*, const int*, Pitaya::Graphic::PixelFormat, bool, bool) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle (ENGINE_CALL *OnCreateEmptyTextureCubemap)(int, int, Pitaya::Graphic::PixelFormat) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle (ENGINE_CALL *OnCreateTexture2DArray)(int, int, int, Pitaya::Graphic::PixelFormat) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle (ENGINE_CALL *OnCreateUniformBuffer)(uint32_t, uint32_t) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle (ENGINE_CALL *OnCreateFrameBuffer)(const Pitaya::Graphic::FrameBufferSpecification&) = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle(ENGINE_CALL* OnCreateEmptyFrameBuffer)() = nullptr;
		Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle (ENGINE_CALL *OnCreateShaderStorageBuffer)(uint32_t, uint32_t) = nullptr;

		bool (ENGINE_CALL *OnDestroyVertexArray)(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle) = nullptr;
		bool (ENGINE_CALL *OnDestroyVertexBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle) = nullptr;
		bool (ENGINE_CALL *OnDestroyIndexBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle) = nullptr;
		bool (ENGINE_CALL *OnDestroyShader)(Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle) = nullptr;
		bool (ENGINE_CALL *OnDestroyTexture2D)(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle) = nullptr;
		bool (ENGINE_CALL *OnDestroyTextureCubemap)(Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle) = nullptr;
		bool (ENGINE_CALL *OnDestroyTexture2DArray)(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle) = nullptr;
		bool (ENGINE_CALL *OnDestroyUniformBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle) = nullptr;
		bool (ENGINE_CALL *OnDestroyFrameBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle) = nullptr;
		bool (ENGINE_CALL *OnDestroyShaderStorageBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle) = nullptr;

		bool (ENGINE_CALL *OnGetVertexArray)(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle, Pitaya::Graphic::VertexArray&) = nullptr;
		bool (ENGINE_CALL *OnGetVertexBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle, Pitaya::Graphic::VertexBuffer&) = nullptr;
		bool (ENGINE_CALL *OnGetIndexBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle, Pitaya::Graphic::IndexBuffer&) = nullptr;
		bool (ENGINE_CALL *OnGetShader)(Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle, Pitaya::Graphic::Shader&) = nullptr;
		bool (ENGINE_CALL *OnGetTexture2D)(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle, Pitaya::Graphic::Texture2D&) = nullptr;
		bool (ENGINE_CALL *OnGetTextureCubemap)(Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle, Pitaya::Graphic::TextureCubemap&) = nullptr;
		bool (ENGINE_CALL *OnGetTexture2DArray)(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle, Pitaya::Graphic::Texture2DArray&) = nullptr;
		bool (ENGINE_CALL *OnGetUniformBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle, Pitaya::Graphic::UniformBuffer&) = nullptr;
		bool (ENGINE_CALL *OnGetFrameBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle, Pitaya::Graphic::FrameBuffer&) = nullptr;
		bool (ENGINE_CALL *OnGetShaderStorageBuffer)(Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle, Pitaya::Graphic::ShaderStorageBuffer&) = nullptr;
	};
}

namespace Pitaya::Graphic
{
	inline void DestroyAllGPUResource()
	{
		Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyAllGPUResource();
	}
	inline bool LinkVertexArray(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle vaoHandle,
		Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle vboHandle, Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle eboHandle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnLinkVertexArray(vaoHandle, vboHandle, eboHandle);
	}

	inline auto CreateVertexArray()
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateVertexArray();
	}
	inline auto CreateVertexBuffer(const float* vertices, uint32_t size, Pitaya::Graphic::BufferLayout layout)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateVertexBuffer(vertices, size, layout);
	}
	inline auto CreateIndexBuffer(const uint32_t* indices, uint32_t count)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateIndexBuffer(indices, count);
	}
	inline auto CreateShader(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateShaderVF(vertexSource, vertexSize, fragmentSource, fragmentSize);
	}
	inline auto CreateShader(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize, const char* geometrySource, size_t geometrySize)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateShaderVFG(vertexSource, vertexSize, fragmentSource, fragmentSize, geometrySource, geometrySize);
	}
	inline auto CreateTexture2D(const void* data, int width, int height, Pitaya::Graphic::PixelFormat format, bool isGenerateMipmap, bool isNearest, Pitaya::Graphic::Texture2D::AddressMode addressMode = Pitaya::Graphic::Texture2D::AddressMode::Repeat)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateTexture2D(data, width, height, format, isGenerateMipmap, isNearest, addressMode);
	}
	inline auto CreateTextureCubemap(const void** datas, const int* widths, const int* heights, Pitaya::Graphic::PixelFormat format, bool isGenerateMipmap, bool isNearest)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateTextureCubemap(datas, widths, heights, format, isGenerateMipmap, isNearest);
	}
	inline auto CreateEmptyTextureCubemap(int size, int mipLevels, Pitaya::Graphic::PixelFormat format)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateEmptyTextureCubemap(size, mipLevels, format);
	}
	inline auto CreateTexture2DArray(int width, int height, int layers, Pitaya::Graphic::PixelFormat format)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateTexture2DArray(width, height, layers, format);
	}
	inline auto CreateUniformBuffer(uint32_t size, uint32_t bindingPoint)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateUniformBuffer(size, bindingPoint);
	}
	inline auto CreateFrameBuffer(const Pitaya::Graphic::FrameBufferSpecification& spec)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateFrameBuffer(spec);
	}
	inline auto CreateEmptyFrameBuffer()
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateEmptyFrameBuffer();
	}
	inline auto CreateShaderStorageBuffer(uint32_t size, uint32_t bindingPoint)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnCreateShaderStorageBuffer(size, bindingPoint);
	}

	inline bool DestroyVertexArray(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyVertexArray(handle);
	}
	inline bool DestroyVertexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyVertexBuffer(handle);
	}
	inline bool DestroyIndexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyIndexBuffer(handle);
	}
	inline bool DestroyShader(Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyShader(handle);
	}
	inline bool DestroyTexture2D(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyTexture2D(handle);
	}
	inline bool DestroyTextureCubemap(Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyTextureCubemap(handle);
	}
	inline bool DestroyTexture2DArray(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyTexture2DArray(handle);
	}
	inline bool DestroyUniformBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyUniformBuffer(handle);
	}
	inline bool DestroyFrameBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyFrameBuffer(handle);
	}
	inline bool DestroyShaderStorageBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle handle)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnDestroyShaderStorageBuffer(handle);
	}

	inline bool GetVertexArray(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexArray>::Handle handle, Pitaya::Graphic::VertexArray& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetVertexArray(handle, outItem);
	}
	inline bool GetVertexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::VertexBuffer>::Handle handle, Pitaya::Graphic::VertexBuffer& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetVertexBuffer(handle, outItem);
	}
	inline bool GetIndexBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::IndexBuffer>::Handle handle, Pitaya::Graphic::IndexBuffer& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetIndexBuffer(handle, outItem);
	}
	inline bool GetShader(Pitaya::Core::SlotMap<Pitaya::Graphic::Shader>::Handle handle, Pitaya::Graphic::Shader& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetShader(handle, outItem);
	}
	inline bool GetTexture2D(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle handle, Pitaya::Graphic::Texture2D& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetTexture2D(handle, outItem);
	}
	inline bool GetTextureCubemap(Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle handle, Pitaya::Graphic::TextureCubemap& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetTextureCubemap(handle, outItem);
	}
	inline bool GetTexture2DArray(Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle handle, Pitaya::Graphic::Texture2DArray& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetTexture2DArray(handle, outItem);
	}
	inline bool GetUniformBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::UniformBuffer>::Handle handle, Pitaya::Graphic::UniformBuffer& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetUniformBuffer(handle, outItem);
	}
	inline bool GetFrameBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::FrameBuffer>::Handle handle, Pitaya::Graphic::FrameBuffer& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetFrameBuffer(handle, outItem);
	}
	inline bool GetShaderStorageBuffer(Pitaya::Core::SlotMap<Pitaya::Graphic::ShaderStorageBuffer>::Handle handle, Pitaya::Graphic::ShaderStorageBuffer& outItem)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Graphic::GraphicsDevice>().InvokeOnGetShaderStorageBuffer(handle, outItem);
	}
}

#pragma once

#include<Core/Utils/StateFlags.h>
#include<Graphic/Common/ShaderType.h>
#include<Graphic/Common/ShaderVariableType.h>
#include<Graphic/Common/Identifier.h>
#include<cstddef>

namespace Pitaya::Graphic
{
	class GraphicsDevice;
	struct Shader
	{
		struct Factory
		{
			friend class GraphicsDevice;
		private:
			static Shader Create(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize);
			static Shader Create(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize, const char* geometrySource, size_t geometrySize);
			static void Destroy(Shader);
		};
	
		inline static const ShaderType VF = static_cast<ShaderType>(Pitaya::Core::CombineMask<ShaderType>(
			ShaderType::Vertex, ShaderType::Fragment));
		inline static const ShaderType VFG = static_cast<ShaderType>(Pitaya::Core::CombineMask<ShaderType>(
			ShaderType::Vertex, ShaderType::Geometry, ShaderType::Fragment));

		Pitaya::Graphic::Identifier<Shader> Id = 0;
	};
}

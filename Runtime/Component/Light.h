#pragma once

#include<cstdint>
#include<glm.hpp>

namespace Pitaya::Runtime
{
	struct Light
	{
	public:
		enum class Type : uint8_t
		{
			Directional = 0,
			Point = 1,
			Spot = 2
		};

	public:
		// public attribute
		inline void SetType(Type type) noexcept
		{ 
			this->type = type;
		}
		inline void SetColor(glm::vec3 color)
		{
			this->color = color;
		}
		inline void SetIntensity(float intensity) noexcept
		{ 
			this->intensity = intensity;
		}
		inline void SetEnableCastShadow(bool enable) noexcept
		{
			this->enableCastShadow = enable;
		}

		// point/spot light attributes
		inline void SetRadius(float r) noexcept
		{
			this->radius = r;
		}

		// spot light exclusive attributes
		inline void SetInnerAngle(float innerAngle) noexcept	// input unit is degree
		{
			this->innerAngle = innerAngle;
		}
		inline void SetOuterAngle(float outerAngle) noexcept	// input unit is degree
		{
			this->outerAngle = outerAngle;
		}

	public:
		// public attribute
		inline Type GetType() const noexcept
		{ 
			return type;
		}
		inline glm::vec3 GetColor() const noexcept
		{ 
			return color; 
		}
		inline float GetIntensity() const noexcept
		{
			return intensity; 
		}
		inline bool GetEnableCastShadow() const noexcept
		{
			return enableCastShadow;
		}

		// point/spot light attributes
		inline float GetRadius() const noexcept
		{
			return radius;
		}
		
		// spot light exclusive attributes
		inline float GetInnerAngle() const noexcept
		{ 
			return innerAngle;
		}
		inline float GetOuterAngle() const noexcept
		{
			return outerAngle;
		}

	private:
		Type type = Type::Directional;
		glm::vec3 color = glm::vec3(1.0f);
		float intensity = 1.0f;
		float radius = 10.0f;          // maximum attenuation range
		float innerAngle = 12.5f;      // spot light inner angle (degree)
		float outerAngle = 17.5f;      // spot light outer angle (degree)
		bool enableCastShadow = true;
	};
}

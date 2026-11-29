#pragma once
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

namespace Graphics
{
/* NJS_OBJECT eval flags that change the local transform (external, SA Tools Enums.cs ObjectFlags). */
constexpr uint32_t NinjaNoPosition = 0x01;
constexpr uint32_t NinjaNoRotate = 0x02;
constexpr uint32_t NinjaNoScale = 0x04;
constexpr uint32_t NinjaRotateZYX = 0x20;

/*
A Ninja local transform from its parts: position, rotation in BAMS (65536 = full turn; fractional while interpolating),
scale, and the object's eval flags (NoPosition / NoRotate / NoScale skip that part).
Hypothesis, unverified: rotation order. Default applies X, then Y, then Z to the vertex (matrix Z*Y*X);
the RotateZYX flag applies Z, then Y, then X (matrix X*Y*Z).
Used for the rest transform (importSAModel) and for animated poses (SAInstance::update).
*/
inline glm::mat4 composeNinjaTransform(const glm::vec3& rPosition_, const glm::vec3& rRotation_, const glm::vec3& rScale_, uint32_t flags_)
{
	glm::mat4 transform(1.0f);
	if(!(flags_ & NinjaNoPosition))
	{
		transform = glm::translate(transform, rPosition_);
	}
	if(!(flags_ & NinjaNoRotate))
	{
		constexpr float bamsToRadians = glm::two_pi<float>() / 65536.0f;
		glm::vec3 angle = rRotation_ * bamsToRadians;
		if(flags_ & NinjaRotateZYX)
		{
			transform = glm::rotate(transform, angle.x, glm::vec3(1.0f, 0.0f, 0.0f));
			transform = glm::rotate(transform, angle.y, glm::vec3(0.0f, 1.0f, 0.0f));
			transform = glm::rotate(transform, angle.z, glm::vec3(0.0f, 0.0f, 1.0f));
		}
		else
		{
			transform = glm::rotate(transform, angle.z, glm::vec3(0.0f, 0.0f, 1.0f));
			transform = glm::rotate(transform, angle.y, glm::vec3(0.0f, 1.0f, 0.0f));
			transform = glm::rotate(transform, angle.x, glm::vec3(1.0f, 0.0f, 0.0f));
		}
	}
	if(!(flags_ & NinjaNoScale))
	{
		transform = glm::scale(transform, rScale_);
	}
	return transform;
}
}

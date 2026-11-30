#pragma once
#include "PoolId.h"
#include "PoolMap.h"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

namespace Graphics
{
/*
A picture drawn flat over the screen (a HUD's icon). anchor is a point of the window as shares of its width and height, from the bottom left; offset and size are in window heights, so a square size stays square
in a window of any shape. The picture is centred on anchor + offset; its size is not negative. It shows the part of its texture (Graphics::textures, already uploaded) between uvLowerLeft and uvUpperRight, the
texture coordinates of those two corners, multiplied by tint (linear colour and alpha). An element of a higher order is drawn over one of a lower order.
*/
struct ScreenElement
{
	PoolId textureId = UninitializedPoolId;
	glm::vec2 anchor{0.0f};
	glm::vec2 offset{0.0f};
	glm::vec2 size{0.0f};
	/* These show a whole image upright: its first row is at v = 0. */
	glm::vec2 uvLowerLeft{0.0f, 1.0f};
	glm::vec2 uvUpperRight{1.0f, 0.0f};
	glm::vec4 tint{1.0f};
	int order = 0;
};

/*
The screen's elements, each under the name of its slot. An element stays until its slot is set again or removed, so what runs once a tick need not set it every frame. Renderer draws them over the cameras that
render to the screen (Renderer::runAll).
*/
struct ScreenLayer
{
	PoolMap<ScreenElement> elements{"ScreenElements"};
	/* Empty vertex array the bufferless quads are drawn with (a core profile needs one bound). */
	GLuint quadVAO = 0;

	void init();
	/* Puts the element into the slot, in place of what is there. */
	void set(const std::string& rSlot_, const ScreenElement& rElement_);
	/* Empties the slot; one that is empty already is left alone. */
	void remove(const std::string& rSlot_);
	/* Draws the elements into the framebuffer that is bound, which is taken to be the window's. */
	void draw();
	void destroy();
};
}

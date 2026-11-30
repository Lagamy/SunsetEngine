#include "ScreenLayer.h"
#include "GPU_Globals.h"
#include "GPU_API.h"
#include "Globals.h"
#include "Shader.h"
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <vector>

namespace Graphics
{
/* The uniform locations the Screen shader fixes. */
static constexpr GLint RectLocation = 0;
static constexpr GLint UvRectLocation = 1;
static constexpr GLint TintLocation = 2;

void ScreenLayer::init()
{
	glCreateVertexArrays(1, &this->quadVAO);
}

void ScreenLayer::set(const std::string& rSlot_, const ScreenElement& rElement_)
{
	auto found = this->elements.nameToId.find(rSlot_);
	if(found != this->elements.nameToId.end()) this->elements[found->second] = rElement_;
	else this->elements.add(rSlot_.c_str(), rElement_);
}

void ScreenLayer::remove(const std::string& rSlot_)
{
	auto found = this->elements.nameToId.find(rSlot_);
	if(found == this->elements.nameToId.end()) return;
	PoolId id = found->second;
	this->elements.remove(id);
}

/*
One quad an element, a strip of four corners made in the vertex shader from gl_VertexID, counter-clockwise, so culling can stay on. Without the depth test depth is neither compared nor written, so the elements
paint over the view and over each other in their order. Blending and the sRGB framebuffer are the renderer's (Renderer::init). The depth test is put back after.
*/
void ScreenLayer::draw()
{
	std::vector<const ScreenElement*> sorted;
	for(uint32_t i = 0; i < this->elements.objects.size(); i++)
	{
		if(this->elements.alive[i]) sorted.push_back(&this->elements.objects[i]);
	}
	/* A minimised window has no size. */
	if(sorted.empty() || Globals::App::windowWidth == 0 || Globals::App::windowHeight == 0) return;
	std::stable_sort(sorted.begin(), sorted.end(), [](const ScreenElement* pA_, const ScreenElement* pB_) { return pA_->order < pB_->order; });

	/* A length in window heights in clip space, which is 2 wide and 2 high whatever the window's shape. */
	glm::vec2 height(2.0f * Globals::App::windowHeight / Globals::App::windowWidth, 2.0f);
	glUseProgram(getShaderByName("Screen").id);
	glDisable(GL_DEPTH_TEST);
	glBindVertexArray(this->quadVAO);
	for(const ScreenElement* pElement : sorted)
	{
		glm::vec2 size = pElement->size * height;
		glm::vec2 corner = pElement->anchor * 2.0f - 1.0f + pElement->offset * height - size * 0.5f;
		glUniform4f(RectLocation, corner.x, corner.y, size.x, size.y);
		glUniform4f(UvRectLocation, pElement->uvLowerLeft.x, pElement->uvLowerLeft.y, pElement->uvUpperRight.x, pElement->uvUpperRight.y);
		glUniform4fv(TintLocation, 1, glm::value_ptr(pElement->tint));
		glBindTextureUnit(0, textures[pElement->textureId].textureId);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	}
	glBindVertexArray(0);
	glEnable(GL_DEPTH_TEST);
}

void ScreenLayer::destroy()
{
	glDeleteVertexArrays(1, &this->quadVAO);
	this->elements.clear();
}
}

#include "Renderer.h"
#include "GPU_Globals.h"
#include "GPU_API.h"
#include "Globals.h"
#include "API.h"
#include "Shader.h"
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <array>

namespace Graphics 
{
void Renderer::init() 
{ 
// IMPORTANT: GLAD must be initialized AFTER OpenGL context creation
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        throw std::runtime_error("Failed to initialize GLAD");
    }
	// Enable sRGB framebuffer
    glEnable(GL_FRAMEBUFFER_SRGB);
	// Enable depth test 
	glEnable(GL_DEPTH_TEST);
	// Enable back-face culling
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);
	/*
	Standard alpha blending (source alpha over the framebuffer), computed in linear space since the framebuffer is sRGB.
	A translucent surface blends correctly only over what was drawn before it: those put into transparentDraws are drawn
	after the levels and entities, the farthest first (drawTransparent); anything else is drawn in its turn, unsorted.
	*/
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glViewport(0, 0, Globals::App::windowWidth, Globals::App::windowHeight);

	shaders.add("Default", "Default");
	shaders.add("Sky", "Sky");
	glCreateVertexArrays(1, &this->skyVAO);
	shaders.add("Screen", "Screen");
	this->screenLayer.init();


	/*
	Debug floor: a grey 40 x 40 quad in the XZ plane at y = 0, centered on the origin, as a reference
	for model offsets. Wound counter-clockwise seen from above, so it is visible from +Y and culled from below.
	*/
	BasicMesh& rFloor = basicMeshes[basicMeshes.add("Floor")];
	const float half = 20.0f;
	const glm::vec3 up(0.0f, 1.0f, 0.0f);
	const glm::vec4 grey(0.3f, 0.3f, 0.3f, 1.0f);
	rFloor.verticies = {
		Vertex{{-half, 0.0f, -half}, up, {0.0f, 0.0f}, grey},
		Vertex{{-half, 0.0f,  half}, up, {0.0f, 1.0f}, grey},
		Vertex{{ half, 0.0f,  half}, up, {1.0f, 1.0f}, grey},
		Vertex{{ half, 0.0f, -half}, up, {1.0f, 0.0f}, grey}
	};
	rFloor.indicies = {0, 1, 2, 0, 2, 3};
	rFloor.create();

	initGameEffects();
}

void Renderer::run(Camera& rCamera_, bool clearColor_) 
{ 
	glClear(clearColor_ ? (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT) : GL_DEPTH_BUFFER_BIT);
#ifdef EDITOR
	isolatedMesh = nullptr;
	if(editor.active) isolatedMesh = editor.geometry.isolatedMesh() != nullptr ? editor.geometry.isolatedMesh() : editor.collisionPanel.isolatedMesh();
#endif

	// bind cameras UBO to binding = 0 (matches shader); must happen before drawing
	glBindBufferBase(GL_UNIFORM_BUFFER, 0, rCamera_.UBOId);
	cameraFacing = glm::transpose(glm::mat3(rCamera_.view));

	drawSky();

	/* The debug floor is not drawn while a level is shown. */
	// Shader& rDefaultShader = getShaderByName("Default");
	// glUseProgram(rDefaultShader.id);
	// glm::mat4 identity(1.0f);
	// glUniformMatrix4fv(rDefaultShader.modelLocation, 1, GL_FALSE, glm::value_ptr(identity));
	// getBasicMeshByName("Floor").draw();

	for(uint32_t i = 0; i < Globals::Game::levels.objects.size(); i++)
	{
		if(Globals::Game::levels.alive[i] && levelShown(Globals::Game::levels.objects[i].selfId)) Globals::Game::levels.objects[i].draw(rCamera_);
	}

	/* Entities out of the view or farther than the far plane (the render distance) are not drawn. */
	std::array<glm::vec4, 6> planes = rCamera_.frustumPlanes();
	float maxDistance = rCamera_.farPlane;
	Globals::Game::spatialIndex.rebuildIfDirty();

	/* The editor's selected entities are drawn last, whatever the view and the distance, so they are skipped by the culled draws below. */
	std::vector<PoolId> alwaysDrawn;
#ifdef EDITOR
	if(editor.active) alwaysDrawn = editor.entityList.selection();
#endif
	auto isAlwaysDrawn = [&](uint32_t index_)
	{
		for(PoolId id : alwaysDrawn)
		{
			if(id.id == index_) return true;
		}
		return false;
	};
	if(Globals::Game::spatialIndex.built)
	{
		/* The static entities come from the spatial index, already inside the view; the dynamic ones are walked and culled by draw. */
		static std::vector<uint32_t> visible;
		visible.clear();
		Globals::Game::spatialIndex.queryVisible(planes, rCamera_.position, maxDistance, visible);
		for(uint32_t index : visible)
		{
			if(isAlwaysDrawn(index)) continue;
			Globals::Game::entities.objects[index].draw(planes, rCamera_.position, maxDistance);
		}
		Globals::Game::spatialIndex.pruneDynamic();
		for(PoolId entityId : Globals::Game::spatialIndex.dynamicEntities)
		{
			if(entityExists(entityId) && !isAlwaysDrawn(entityId.id)) Globals::Game::entities.objects[entityId.id].draw(planes, rCamera_.position, maxDistance);
		}
	}
	else
	{
		for(uint32_t i = 0; i < Globals::Game::entities.objects.size(); i++)
		{
			if(Globals::Game::entities.alive[i] && !isAlwaysDrawn(i)) Globals::Game::entities.objects[i].draw(planes, rCamera_.position, maxDistance);
		}
	}

	for(PoolId id : alwaysDrawn)
	{
		if(entityExists(id)) Globals::Game::entities.objects[id.id].draw(planes, rCamera_.position, maxDistance, true);
	}

	this->drawTransparent(rCamera_);
	drawGameEffects();
}
  
void Renderer::drawEntity(Camera& rCamera_, Entity& rEntity_)
{
	glBindBufferBase(GL_UNIFORM_BUFFER, 0, rCamera_.UBOId);
	cameraFacing = glm::transpose(glm::mat3(rCamera_.view));
	std::array<glm::vec4, 6> planes = rCamera_.frustumPlanes();
	rEntity_.draw(planes, rCamera_.position, rCamera_.farPlane);
	this->drawTransparent(rCamera_);
}

/* Pieces at the same distance keep the order they were added in. The order is by one point a piece, so large or intersecting pieces can still blend in the wrong order. */
void Renderer::drawTransparent(const Camera& rCamera_)
{
	auto distanceSquared = [&](const TransparentDraw& rDraw_)
	{
		glm::vec3 offset = rDraw_.center - rCamera_.position;
		return glm::dot(offset, offset);
	};
	std::stable_sort(transparentDraws.begin(), transparentDraws.end(),
		[&](const TransparentDraw& rA_, const TransparentDraw& rB_) { return distanceSquared(rA_) > distanceSquared(rB_); });
	for(TransparentDraw& rDraw : transparentDraws) rDraw.draw();
	transparentDraws.clear();
}

void Renderer::runAll(Camera* pEditorCamera_)
{
	Pool<Camera>& rCameras = Globals::Game::cameras;
	for(uint32_t i = 0; i < rCameras.objects.size(); i++)
	{
		if(!rCameras.alive[i] || !rCameras.objects[i].enabled) continue;
		RenderTarget* pTarget = rCameras.objects[i].renderTarget();
		if(pTarget == nullptr) continue;
		pTarget->bind();
		this->run(rCameras.objects[i]);
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, Globals::App::windowWidth, Globals::App::windowHeight);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	/* With the editor camera the screen shows only it (and the collision view); the gameplay cameras that render to the screen are skipped. */
	if(pEditorCamera_ != nullptr)
	{
		this->run(*pEditorCamera_, false);
#ifdef EDITOR
		editor.collisionView.draw(*pEditorCamera_);
#endif
		return;
	}
	for(uint32_t i = 0; i < rCameras.objects.size(); i++)
	{
		if(!rCameras.alive[i] || !rCameras.objects[i].enabled || rCameras.objects[i].renderTarget() != nullptr) continue;
		this->run(rCameras.objects[i], false);
	}
	this->screenLayer.draw();
}

/*
One triangle of three vertices made in the vertex shader from gl_VertexID (the "giant triangle": it covers the screen
and the part outside is clipped, with no diagonal seam as a quad has). The camera comes from the UBO at binding 0,
already bound by run. The rest of the state is put back after.
*/
void Renderer::drawSky()
{
	/* The sky is drawn only while an enabled sky exists, i.e. a level (or a script) has an entity with the sky module. */
	bool anySky = false;
	for(uint32_t i = 0; i < Globals::Game::skies.objects.size(); i++)
	{
		if(Globals::Game::skies.alive[i] && Globals::Game::skies.objects[i].enabled) { anySky = true; break; }
	}
	if(!anySky) return;
	Shader& rSkyShader = getShaderByName("Sky");
	glUseProgram(rSkyShader.id);
	glDisable(GL_CULL_FACE);
	glDisable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);
	glBindVertexArray(this->skyVAO);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glBindVertexArray(0);
	glDepthMask(GL_TRUE);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
}

void Renderer::destroy()
{
	destroyGameGraphics();
	glDeleteVertexArrays(1, &this->skyVAO);
	this->screenLayer.destroy();
	basicMeshes.clear(); 
	textures.clear();
	shaders.clear(); 
}

}
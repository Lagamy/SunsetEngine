#pragma once
#include "PoolId.h"

/*
A sky: the module of an entity (Entity::skyId; addSky in API.h makes both) that makes Renderer::drawSky draw the sky behind everything, in every view.
There is no data yet: the picture is the test pattern of Shaders/Sky (dots on dark blue) and the entity's position does not matter (the sky has no parallax).
With several enabled skies the picture is still drawn once.
*/
struct Sky {
	/* The entity that carries this sky as its module (Entity::skyId). */
	PoolId entityId = UninitializedPoolId;
	bool enabled = true;
};

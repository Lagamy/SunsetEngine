#pragma once
#include "PoolId.h"
#include <functional>
#include <glm/glm.hpp>

namespace Physics
{
/*
How far above the entity's position the segment starts (a guess, in world units): an entity resting exactly on a surface can
sit a rounding error below it, and a segment starting there would miss the surface and let it fall through.
*/
constexpr float ProbeStartHeight = 1.0f;

/*
Limits of the sphere/capsule movement (guesses): the most steps a move is cut into (a step is at most the smallest shape radius long), and how many
times per step the shapes are pushed out of the triangles they overlap.
*/
constexpr int MaxMoveSteps = 16;
constexpr int MaxPushIterations = 4;

/* The smallest y of a triangle's normal for it to count as a walkable floor (a guess: 0.7 is about 45 degrees from flat). */
constexpr float MinFloorNormalY = 0.7f;

/*
What gameSnapToGround is given: a body's move after its steps and the stepped snap, of an entity moved by its sphere/capsule shapes. position is where the move ended; the function moves it (and sets the body's grounded, groundNormal and groundSurface) if it
snaps. move is the whole move the tick intended; shapeCenter (from position), shapeRadius and moverBehavior are those of the first shape. wasGrounded and previousNormal: whether the body was on a floor before the move and that floor's normal (up if not).
stoppedBeforeFloor tries a move from position along a unit direction by a length, in steps with the push-out, and says whether a surface that is no walkable floor stops it before a floor does; it leaves nothing changed.
*/
struct GroundSnap
{
	PoolId bodyId;
	glm::vec3 position;
	glm::vec3 move;
	glm::vec3 shapeCenter;
	float shapeRadius;
	PoolId moverBehavior;
	bool wasGrounded;
	glm::vec3 previousNormal;
	std::function<bool(const glm::vec3& rDirection_, float length_)> stoppedBeforeFloor;
};

/*
A ray (a start, a unit direction, a length) against the level triangles the mover's behaviour is stopped by, two sided: the nearest hit. rDistance_ is how far along the ray it is, rNormal_ the triangle's normal turned to face the ray's start,
rArea_ its collision behaviour. False on a miss.
*/
bool castRay(const glm::vec3& rStart_, const glm::vec3& rDirection_, float length_, PoolId moverBehavior_, float& rDistance_, glm::vec3& rNormal_, PoolId& rArea_);

/* Defined by the game: its own ground snap, called for every body with PhysicsBody::snapByGame at the end of its move. */
void gameSnapToGround(GroundSnap& rSnap_);

/*
Decides where every entity with a physics (Entity::physicsId) ends up this frame, after PhysicsSystem::update: it checks
the move from position to stagingPosition against the triangles of Globals::Physics::quadTree, writes its decision into
stagingPosition and then sets the entity's position to it (Entity::setPosition), so the renderer draws the new position.
Entities without a physics are not touched.

An entity whose collision (Entity::collisionId) has shapes of form 0 (a sphere) or 6 (a capsule) is moved by them: the shapes are
pushed out of the solid triangles they overlap after each step of the move, the body's velocity slides along the surfaces, and the behaviour of
every triangle a shape overlaps can be touched (BABehavior.h: the triangle's behaviour decides, from its raw value through the collision's remap; a triangle is solid for a shape whose behaviour collides with it). Triangles are two sided, since the winding is unknown.
Other forms (boxes, cylinders) are only drawn.
Any other entity keeps a placeholder: a vertical-ish segment from just above its position to its staging position. The nearest triangle that
segment crosses (either side) stops the entity if a Body collides with it, and the behaviour of every crossed triangle can be touched: staging
becomes the hit point and the body's vertical velocity is zeroed.
*/
struct CollisionSystem
{
	void update();

	/*
	Builds Globals::Physics::quadTree again from the collision of every live level (Level::collisionId). Called by Level whenever
	its collision is set or removed, so the tree always matches the collisions that exist.
	*/
	void rebuildQuadTree();

	/*
	The gap under an entity: a ray straight down from the lowest center of its first sphere or capsule shape (form 0 or 6), against the level triangles that shape's behaviour collides with; rGap_ is the distance of the
	nearest hit minus the shape's radius (on a flat floor, how far the shape's bottom is above it), up to maxGap_. False if nothing is hit within that, or the entity has no such shape. Asked by the gameplay (sf.groundGap);
	the move of this tick has not happened yet when a behaviour asks.
	*/
	bool groundGap(PoolId entityId_, float maxGap_, float& rGap_) const;
};
}

#pragma once
#include <glm/glm.hpp>
#include "PoolId.h"

namespace Physics
{
/*
The physics state of one entity, stored in Globals::Physics::bodies and found by the entity's physicsId.
weight scales the global gravity (Globals::Physics::gravity) for this entity; velocity is in units per second and
is changed by the physics system (gravity) and the collision system (landing).
What the last move touched, for the gameplay that steers the body (the scripts): reset at the start of every move of the body by the collision system, then set when a solid surface of the level pushed
it out. grounded: a walkable floor (MinFloorNormalY) did, groundNormal is that surface's own normal (not the straight up it is pushed along) and groundSurface the collision behaviour of its triangle
(UninitializedPoolId = none). touchingWall: a steeper surface did, wallNormal is the push direction. The deepest overlap of the last push iteration of the move counts.
*/
struct PhysicsBody
{
	float weight = 1.0f;
	glm::vec3 velocity = glm::vec3(0.0f);
	bool grounded = false;
	glm::vec3 groundNormal = glm::vec3(0.0f, 1.0f, 0.0f);
	PoolId groundSurface;
	bool touchingWall = false;
	glm::vec3 wallNormal = glm::vec3(0.0f);
	/*
	Ground snap, set by the gameplay (0 = off): a move that ends in the air with the body not rising is tried once more straight down by this distance, and kept if that touches a walkable floor
	(the body follows the ground over crests and down slopes instead of leaving it).
	*/
	float snapDistance = 0.0f;
	/*
	false = the stepped probe above. true: the game's own probe snaps this body instead (Physics::gameSnapToGround, CollisionSystem.h), which is also given the bodies for which snapDistance is 0; its settings are the game's fields below.
	*/
	bool snapByGame = false;
	/*
	Both snaps: without it a rising body is not snapped, so a jump leaves the floor. true: the snap also acts on a body whose velocity points up (a ramp's lip). Set by the gameplay, each tick if only some ticks should have it.
	*/
	bool snapWhileRising = false;
	/*
	How a tick's move uses the velocity, per character (set by the gameplay). false: by the velocity at the end of the tick (after the behaviours and the gravity). true: by the mean of tickStartVelocity and that one.
	tickStartVelocity is the velocity at the start of the tick, before the behaviours (GameplaySystem::tick keeps it); a teleport (Entity::setPosition) sets it to zero, so the first move after one starts from rest.
	*/
	bool moveByMeanVelocity = false;
	/*
	How the move's push-out finds what a shape touches, per character (set by the gameplay). false: the closest point of the triangle to the shape (faces, edges and corners). true: a triangle touches the shape only by its face, when the shape's center is
	within its radius of the triangle's plane and its projection on the plane is inside the triangle; edges and corners never touch. The push and the ground normal are then the face's own normal. Uses the capsule's center only, so it suits a sphere.
	*/
	bool contactByFace = false;
	/* With moveByMeanVelocity, the part of the move into a floor the body stands on is made straight down (PhysicsSystem::update). */
	glm::vec3 tickStartVelocity = glm::vec3(0.0f);
	/*
	The velocity the last move's walkable-floor pushes cancelled (a resting or sliding body has its fall zeroed every tick). tickStartVelocity includes it (GameplaySystem::tick), so the mean of a body that moves by the mean velocity starts from the velocity it
	had before the floor stopped it, not from the cancelled one; without it a body on a slope starts every other tick from rest and moves too little.
	*/
	glm::vec3 floorCancelledVelocity = glm::vec3(0.0f);

#include "GamePhysicsBodyMembers.inl"
};
}

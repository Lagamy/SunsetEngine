#include "GameplaySystem.h"
#include "Globals.h"
#include "API.h"
#include "GPU_Globals.h"
#include "Scripting.h"
#include "LevelLoader.h"
#include "Editor.h"
#include <algorithm>
#include <chrono>
#include <vector>

static bool behaviorTypeExists(PoolId behaviorId_)
{
	return behaviorId_.id < Globals::Game::entityBehaviorTypes.alive.size() && Globals::Game::entityBehaviorTypes.alive[behaviorId_.id] && Globals::Game::entityBehaviorTypes.generation[behaviorId_.id] == behaviorId_.generation;
}

void GameplaySystem::update(float frameDeltaTime_)
{
	this->accumulator += frameDeltaTime_;
	float step = this->tickTime();
	int ticks = 0;
	auto start = std::chrono::steady_clock::now();
	while(this->accumulator >= step && ticks < this->maxTicksPerFrame)
	{
		this->tick();
		this->accumulator -= step;
		ticks++;
	}
	if(this->accumulator >= step) this->accumulator = 0.0f;
	this->ticksLastFrame = ticks;
	this->tickMillisecondsLastFrame = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
}

/*
Calls the onDestroy of every script behaviour on the entity, once each even if stacked. The list is copied first, since an onDestroy may change the behaviours; it cannot remove entities at once
(Scripting::callDestroy).
*/
static void callEntityDestroys(PoolId entityId_)
{
	if(!entityExists(entityId_)) return;
	PoolId setId = getEntity(entityId_).behaviorSetId;
	if(setId == UninitializedPoolId) return;
	std::vector<PoolId> ids = Globals::Game::entityBehaviors[setId].behaviorIds;
	for(size_t i = 0; i < ids.size(); i++)
	{
		if(std::find(ids.begin(), ids.begin() + i, ids[i]) != ids.begin() + i || !behaviorTypeExists(ids[i])) continue;
		Scripting::callDestroy(entityId_, ids[i]);
	}
}

void GameplaySystem::callDestroys(std::vector<PoolId> entityIds_)
{
	for(PoolId entityId : entityIds_) callEntityDestroys(entityId);
}

/*
Removes every entity in Globals::Game::markedForDestroy (Entity::markForDestroy; one that was marked twice or is already gone is skipped) and empties the pool. Each one's behaviours get their onDestroy first,
except in the editor; an entity an onDestroy marks goes at the next call. Entity::destroy releases the entity's instance, collision, physics and behaviour record as the pool removes it.
*/
void GameplaySystem::destroyedCleanUp()
{
	std::vector<PoolId> marked;
	for(uint32_t i = 0; i < Globals::Game::markedForDestroy.objects.size(); i++)
	{
		if(Globals::Game::markedForDestroy.alive[i]) marked.push_back(Globals::Game::markedForDestroy.objects[i]);
	}
	Globals::Game::markedForDestroy.clear();
	for(PoolId entityId : marked)
	{
		if(!editorActive()) callEntityDestroys(entityId);
		if(entityExists(entityId)) Globals::Game::entities.remove(entityId);
	}
}

/*
The records and each one's behaviours are copied before anything is called: a behaviour can add or remove entities and behaviours, which would change the pools the loops are reading. An entity (or behaviour)
that is gone by its turn is skipped.
*/
void GameplaySystem::tick()
{
	Scripting::processPendingUnloads();
	this->destroyedCleanUp();

	/*
	Which entities are active this tick (SpatialIndex::updateActive): those within the draw distance of the camera, and those with behaviorNotCulled. Only they have their
	previous position (and a body's tickStartVelocity, PhysicsBody::moveByMeanVelocity) kept and are run by the behaviours, the physics and the collision system. There is no camera before the first one is made, then all are active.
	*/
	bool cull = this->cullFarEntities && Globals::Game::mainCamera != UninitializedPoolId;
	glm::vec3 cameraPosition = cull ? getMainCamera().position : glm::vec3(0.0f);
	float maxDistance = cull ? getMainCamera().farPlane : 0.0f;
	Globals::Game::spatialIndex.updateActive(cull, cameraPosition, maxDistance);
	for(uint32_t i : Globals::Game::spatialIndex.activeEntities)
	{
		Entity& rEntity = Globals::Game::entities.objects[i];
		rEntity.previousPosition = rEntity.position;
		rEntity.previousRotation = rEntity.rotation;
		if(rEntity.physicsId != UninitializedPoolId)
		{
			Physics::PhysicsBody& rBody = Globals::Physics::bodies[rEntity.physicsId];
			rBody.tickStartVelocity = rBody.velocity + rBody.floorCancelledVelocity;
			rBody.floorCancelledVelocity = glm::vec3(0.0f);
		}
	}

	/*
	In the editor (editorActive) nothing is simulated except the collision: no behaviours, no physics, no effects. The collision system moves an entity to its stagingPosition (PhysicsSystem::update), so each active
	entity's is set to where it is: collision then only pushes it out of what it overlaps and calls the interactions.
	*/
	if(editorActive())
	{
		for(uint32_t i : Globals::Game::spatialIndex.activeEntities)
		{
			Entity& rEntity = Globals::Game::entities.objects[i];
			rEntity.stagingPosition = rEntity.position;
		}
		Globals::Physics::collisionSystem.update();
		return;
	}

	/* Copies of the records (a behaviour may change them). */
	std::vector<EntityBehaviorSet> sets;
	for(uint32_t i = 0; i < Globals::Game::entityBehaviors.objects.size(); i++)
	{
		if(Globals::Game::entityBehaviors.alive[i]) sets.push_back(Globals::Game::entityBehaviors.objects[i]);
	}

	for(const EntityBehaviorSet& rSet : sets)
	{
		if(!entityExists(rSet.entityId) || !getEntity(rSet.entityId).active) continue;
		for(PoolId behaviorId : rSet.behaviorIds)
		{
			if(!entityExists(rSet.entityId)) break;
			if(!behaviorTypeExists(behaviorId)) continue;
			const EntityBehavior& rBehavior = Globals::Game::entityBehaviorTypes[behaviorId];
			if(rBehavior.pBehave != nullptr) rBehavior.pBehave(rSet.entityId);
			else Scripting::callBehavior(rSet.entityId, behaviorId);
		}
	}

	Globals::Physics::physicsSystem.update(this->tickTime());
	Globals::Physics::collisionSystem.update();
	Graphics::tickGameEffects(this->tickTime());
}

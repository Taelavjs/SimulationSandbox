#include "Rigidbody.hpp"
#include <box2d/box2d.h>
#include "WorldManager.hpp"
#include "cppFallingSands-master/src/Utility/GlobalVariables.hpp"

RigidBody::RigidBody(
	ShapeType shapeType,
	b2Vec2 position,
	b2Rot rotation,
	float density,
	float friction,
	bool isStatic,
	b2Vec2 size,
	float radius,
	b2Vec2 positionSecond
) : size(size) {
	b2BodyDef bodyDef = b2DefaultBodyDef();
	if (!isStatic) {
		bodyDef.type = b2_dynamicBody;
	}
	bodyDef.position = position;
	bodyId = b2CreateBody(WorldManager::GetInstance().GetWorldId(), &bodyDef);
	b2ShapeDef shapeDef = b2DefaultShapeDef();
	shapeDef.density = density;
	shapeDef.friction = friction;
	shapeDef.userData = this;

	switch (shapeType) {
	case ShapeType::Box: {
		b2Polygon box = b2MakeBox(size.x * 0.5f, size.y * 0.5f); // full size -> half extents
		b2CreatePolygonShape(bodyId, &shapeDef, &box);
		break;
	}
	case ShapeType::Circle: {
		b2Circle circle;
		circle.center = position;
		circle.radius = radius;
		b2CreateCircleShape(bodyId, &shapeDef, &circle);
		break;
	}
	case ShapeType::Capsule: {
		b2Capsule capsule;
		float halfHeight = size.y * 0.5f;
		float segmentHalfLength = halfHeight - radius;
		if (segmentHalfLength < 0.0f) {
			segmentHalfLength = 0.0f;
		}
		capsule.center1 = { 1.0f, -segmentHalfLength };
		capsule.center2 = { 1.0f,  segmentHalfLength };
		capsule.radius = radius;

		b2CreateCapsuleShape(bodyId, &shapeDef, &capsule);
		break;
	}
	default:
		printf("Unsupported shape type!\n");
		break;
	}
}


void RigidBody::draw(SDL_Renderer* renderer, Vector2D<float>& playerOffset) {
	if (texture == nullptr) {
		texture = SDL_CreateTexture(
			renderer,
			SDL_PIXELFORMAT_RGBA32,
			SDL_TEXTUREACCESS_TARGET,
			size.x * GlobalVariables::rendererScale,
			size.y * GlobalVariables::rendererScale
		);
		SDL_Texture* originalTarget = SDL_GetRenderTarget(renderer);
		SDL_SetRenderTarget(renderer, texture);
		SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
		SDL_RenderClear(renderer);
		SDL_SetRenderTarget(renderer, originalTarget);
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
	}

	b2Vec2 position = b2Body_GetPosition(bodyId);
	auto rotation = b2Body_GetRotation(bodyId);

	float halfWidth = size.x * 0.5f;
	float halfHeight = size.y * 0.5f;

	// World position of rigid body
	float worldX = position.x - halfWidth;
	float worldY = position.y - halfHeight;

	// Apply same transformation as drawChunks
	SDL_Rect destRect;
	destRect.x = worldX * GlobalVariables::rendererScale;
	destRect.y = worldY * GlobalVariables::rendererScale;
	destRect.w = size.x * GlobalVariables::rendererScale;
	destRect.h = size.y * GlobalVariables::rendererScale;

	// Apply camera offset (same as drawChunks)
	destRect.x -= (playerOffset.x * GlobalVariables::rendererScale) - ((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2);
	destRect.y -= (playerOffset.y * GlobalVariables::rendererScale) - ((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2);

	// Rotation angle
	double angle = atan2(rotation.s, rotation.c) * (180.0 / M_PI);
	SDL_Point center = { destRect.w / 2, destRect.h / 2 };

	SDL_RenderCopyEx(
		renderer,
		texture,
		NULL,
		&destRect,
		angle,
		&center,
		SDL_FLIP_NONE
	);
}
#include "Rigidbody.hpp"
#include <box2d/box2d.h>
#include "WorldManager.hpp"
#include "cppFallingSands-master/src/Utility/GlobalVariables.hpp"
#include "Camera.hpp"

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
			break;
	}
}

void RigidBody::draw(SDL_Renderer* renderer)
{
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
	}

	b2Vec2 position = b2Body_GetPosition(bodyId);
	b2Rot rotation = b2Body_GetRotation(bodyId);

	// World coordinates (top left)
	SDL_Rect worldRect;

	worldRect.x = static_cast<int>(position.x - size.x * 0.5f);
	worldRect.y = static_cast<int>(position.y - size.y * 0.5f);
	worldRect.w = static_cast<int>(size.x);
	worldRect.h = static_cast<int>(size.y);

	// Convert world -> screen
	SDL_Rect destRect = Camera::getInstance().WorldToScreen(worldRect);

	double angle = atan2(rotation.s, rotation.c) * (180.0 / M_PI);

	SDL_Point center = {
		destRect.w / 2,
		destRect.h / 2
	};

	SDL_RenderCopyEx(
		renderer,
		texture,
		nullptr,
		&destRect,
		angle,
		&center,
		SDL_FLIP_NONE
	);
}
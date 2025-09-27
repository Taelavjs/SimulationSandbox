#ifndef RIGIDBODY
#define RIGIDBODY
#include "cppFallingSands-master/src/Utility/Velocity.hpp"
#include <box2d/box2d.h>
#include <SDL.h>
enum class ShapeType {
	Box,
	Circle,
	Capsule, // optional, depending on Box2D version
	Edge,
	Triangle // You can add more as needed
};
class RigidBody {
public:
	RigidBody(
		ShapeType shapeType,
		b2Vec2 position,
		b2Rot rotation,
		float density,
		float friction,
		bool isStatic,
		b2Vec2 size,
		float radius,
		b2Vec2 positionSecond = { 0.f, 0.f }
	);

	void draw(SDL_Renderer* renderer, Vector2D<float>& playerOffset);
	b2BodyId getBodyId() { return bodyId; };
private:
	b2BodyId bodyId;
	b2Vec2 size;
	SDL_Color colour;
	SDL_Texture* texture;
};
#endif;
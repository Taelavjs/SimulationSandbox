#ifndef PLAYERANCHOR_HPP
#define PLAYERANCHOR_HPP

#include <box2d/math_functions.h>
#include <box2d/id.h>
#include <box2d/types.h>
#include <SDL.h>
#include <box2d/box2d.h>

#include "cppFallingSands-master/src/Utility/GlobalVariables.hpp"

class PlayerAnchor {
public:
	PlayerAnchor(b2Vec2 playerCenter, float yOff, float xOff, b2Vec2 castDirection);

	const float xOffset;
	const float yOffset;
	b2Vec2 playerCenter;

	b2Vec2 getAnchorPosition();
	void updateAnchorPosition(b2Vec2 updatedCenterPlayer);

	class Raycast {
	public:
		Raycast(b2Vec2 rayDirection);

		struct MyRayCastContext {
			b2ShapeId shapeId{};
			b2Vec2 point{};
			b2Vec2 normal{};
			float fraction = 1.0f;
			bool hit = false;
		};

		MyRayCastContext castRayPositive(b2Vec2 startAnchor, b2WorldId myWorldId, b2QueryFilter viewFilter);
		MyRayCastContext castRayNegative(b2Vec2 startAnchor, b2WorldId myWorldId, b2QueryFilter viewFilter);

		void drawRay(b2Vec2 start, const b2Vec2& playerCenter);

		void setPositiveEnabled(const bool& enabled);
		bool getPositiveEnabled();

		void setNegativeEnabled(const bool& enabled);
		bool getNegativeEnabled();

	private:
		const b2Vec2 rayDirection;
		bool isPositiveEnabled{ true };
		bool isNegativeEnabled{ true };

		Uint8 r1 = std::rand() % 256;
		Uint8 g1 = std::rand() % 256;
		Uint8 b1 = std::rand() % 256;
		Uint8 r2 = std::rand() % 256;
		Uint8 g2 = std::rand() % 256;
		Uint8 b2 = std::rand() % 256;

		static float MyCastCallback(b2ShapeId shapeId, b2Vec2 point, b2Vec2 normal, float fraction, void* userContext);
	};

	Raycast f;
};

#endif // PLAYERANCHOR_HPP

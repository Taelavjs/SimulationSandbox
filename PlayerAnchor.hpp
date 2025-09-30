#include <box2d/math_functions.h>
#include <box2d/id.h>
#include <box2d/types.h>
#include "cppFallingSands-master/src/Utility/GlobalVariables.hpp"
#include <SDL.h>
#include <box2d/box2d.h>

#ifndef PLAYERANCHOR
#define PLAYERANCHOR
class PlayerAnchor {
public:
	PlayerAnchor(b2Vec2 playerCenter, const float yOff, const float xOff, const b2Vec2 castDirection)
		: f(castDirection), xOffset(xOff), yOffset(yOff), playerCenter(playerCenter)
	{
	}
public:
	const float xOffset;
	const float yOffset;
	b2Vec2 playerCenter;

	b2Vec2 getAnchorPosition() {
		return { playerCenter.x + xOffset, playerCenter.y + yOffset };
	}

	void updateAnchorPosition(b2Vec2 updatedCenterPlayer) {
		playerCenter = updatedCenterPlayer;
	}

	class Raycast {
	public:
		Raycast(b2Vec2 rayDirection)
			: rayDirection(rayDirection)
		{
		}

		int r1 = std::rand() % 256;
		int g1 = std::rand() % 256;
		int b1 = std::rand() % 256;
		int r2 = std::rand() % 256;
		int g2 = std::rand() % 256;
		int b2 = std::rand() % 256;
		struct MyRayCastContext {
			b2ShapeId shapeId{};
			b2Vec2 point{};
			b2Vec2 normal{};
			float fraction = 1.0f;
			bool hit = false;
		};

		MyRayCastContext castRayPositive(b2Vec2 startAnchor, b2WorldId myWorldId, b2QueryFilter viewFilter) {
			b2Vec2 destination = {
				startAnchor.x + rayDirection.x,
				startAnchor.y + rayDirection.y
			};
			b2Vec2 translation = b2Sub(destination, startAnchor);
			MyRayCastContext context = {};
			b2World_CastRay(myWorldId, startAnchor, translation, viewFilter, &Raycast::MyCastCallback, &context);

			return context;
		}

		MyRayCastContext castRayNegative(b2Vec2 startAnchor, b2WorldId myWorldId, b2QueryFilter viewFilter) {
			b2Vec2 destination = {
				startAnchor.x - rayDirection.x,
				startAnchor.y - rayDirection.y
			};
			b2Vec2 translation = b2Sub(destination, startAnchor);
			MyRayCastContext context = {};
			b2World_CastRay(myWorldId, startAnchor, translation, viewFilter, &Raycast::MyCastCallback, &context);

			return context;
		}

		void drawRay(SDL_Renderer* renderer, b2Vec2 start, b2Vec2 playerCenter) {
			float startX = start.x;
			float startY = start.y;
			float endX = start.x + rayDirection.x;
			float endY = start.y + rayDirection.y;
			if (isPositiveEnabled) {
				SDL_SetRenderDrawColor(renderer, r1, g1, b1, 255);
				SDL_RenderDrawLineF(renderer,
					(startX)+((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2) - playerCenter.x,
					(startY)+((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2) - playerCenter.y,
					(endX)+((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2) - playerCenter.x,
					(endY)+((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2) - playerCenter.y);
			}
			endX = ((start.x - rayDirection.x));
			endY = ((start.y - rayDirection.y));
			if (isNegativeEnabled) {
				SDL_SetRenderDrawColor(renderer, r2, g2, b2, 255);
				SDL_RenderDrawLine(renderer,
					(startX)+((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2) - playerCenter.x,
					(startY)+((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2) - playerCenter.y,
					(endX)+((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2) - playerCenter.x,
					(endY)+((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2) - playerCenter.y);
			}
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
		}

		void setPositiveEnabled(const bool& enbaled) {
			isPositiveEnabled = enbaled;
		}
		bool getPositiveEnabled() {
			return isPositiveEnabled;
		}

		void setNegativeEnabled(const bool& enbaled) {
			isNegativeEnabled = enbaled;
		}
		bool getNegativeEnabled() {
			return isNegativeEnabled;
		}
	private:
		const b2Vec2 rayDirection;
		bool isPositiveEnabled{ true };
		bool isNegativeEnabled{ true };

		static float MyCastCallback(b2ShapeId shapeId, b2Vec2 point, b2Vec2 normal, float fraction, void* userContext) {
			MyRayCastContext* context = static_cast<MyRayCastContext*>(userContext);

			if (fraction < context->fraction) {
				context->shapeId = shapeId;
				context->point = point;
				context->normal = normal;
				context->fraction = fraction;
				context->hit = true;
			}
			return fraction;
		}
	};
	Raycast f;
};
#endif
#ifndef PLAYER_HPP
#define PLAYER_HPP
#include "../Textures/Sprite.hpp"
#include "SDL.h"
#include "SDL_image.h"
#include <vector>
#include "../Elements/BaseElements/Pixel.hpp"
#include "../Utility/Velocity.hpp"
#include "PlayerHandlers/PlayerStateManager.hpp"
#include "../Textures/Animation.hpp"
#include <stack>
#include <map>
#include "../../../RigidBody.hpp"
class Sprite;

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
			float fraction = 1.0f;  // Start with max (1.0 means no hit)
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

		void setPositiveEnabled(bool enbaled) {
			isPositiveEnabled = enbaled;
		}
		bool getPositiveEnabled() {
			return isPositiveEnabled;
		}

		void setNegativeEnabled(bool enbaled) {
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


class Player {
public:
	Player(Sprite* sprite);
	~Player();

	Sprite* getSprite();
	const Vector2D<float>& getCoordinates();
	const Vector2D<float>& getDimensions();
	const SDL_Rect& getPlayerPositionRect();
	void renderPlayer(SDL_Renderer* renderer, int screenWidth);
	void renderDebugRects(SDL_Renderer* renderer);

	void update(SDL_Renderer* renderer, WorldGeneration& worldGeneration);
	std::stack<SDL_Rect> getStackRender();

	void playerInputHandler(SDL_Scancode e);
	void playerReleaseHandler(SDL_Scancode e);
private:
	bool checkAreaCollision(WorldGeneration& worldGeneration);
	bool checkFeetCollision(WorldGeneration& worldGeneration);
	int highestFeetCollisionPoint(WorldGeneration& worldGeneration);
	SDL_Rect renderWorldToScreenCoords(SDL_Rect& rectToRender);
	bool isFlipTexture();
	void handleCollision(SDL_Rect* colliderRect);
	void playerForcesInputs();
	void collisionHandler(WorldGeneration& worldGeneration);
	void resetPlayerColliders();
	std::vector<SDL_Rect> collisions;

private:
	std::stack<SDL_Rect> stckToRender;
	Sprite* playerSprite;
	Vector2D<float> playerScale;
	bool dLeft{ false }, dRight{ false }, dUp{ false }, dDown{ false };
	bool isFlipped{ false };
	std::map<playerStates, Animation> animations;
	bool isGrounded{ false };
	PlayerStateManager stateManager;
	playerStates prev;

private:
	Vector2D<float> positionPlayerCenter{ 0.0f, -0.0f };
	Vector2D<float> lastValidPosition{ 0.0f, -0.0f };
	SDL_Rect positionRectTopLeft;
	SDL_Rect playerWorldFeetRect;
	SDL_Rect leftDirection;
	SDL_Rect rightDirection;

	PlayerAnchor leftTorsoAnchor;
	PlayerAnchor rightTorsoAnchor;
	PlayerAnchor centerAnchor;
	void checkAreaCollision();
	void updatePlayerPositionWithVelocity();
	float xVelocity{ 0 };
	float xAcceleration{ 720.0f };
	float transitionSpeed{ 3.8f };
	float desired_velocity{ 205.0f };
	void JumpHandling();

	float yVelocity{ 0 };
	float jumpTimeElapsed{ 0.f };
	float jumpDelay{ 0.5f };

	float jumpHeight{ 15 };
	float timeToApex{ 0.3f };
	float gravity{ 0.f };
	float initJumpVelocity;
};

#endif /* PLAYER_HPP */

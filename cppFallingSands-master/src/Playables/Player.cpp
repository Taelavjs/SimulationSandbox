#include "Player.hpp"
#include "../Utility/GlobalVariables.hpp"
#include "../Textures/SpriteAnimation.hpp"
#include <iostream>
#include <string>
#include <tuple>
#include "../../../RigidBody.hpp"
#include "../../../WorldManager.hpp"
#include <algorithm>


Player::Player(Sprite* sprite) :
	playerSprite(sprite),
	stateManager(),
	playerScale(16, 16),
	positionRectTopLeft(),
	playerWorldFeetRect(),
	leftTorsoAnchor({ 5.f, 0.f }, 0.f, 3.f, { 0.0, 8.0f }),
	rightTorsoAnchor({ 5.f, 0.f }, 0.f, -3.f, { 0.0, 8.0f }),
	centerAnchor({ 5.f, 0.f }, 0.f, 0.f, { 6.0f, 0.0f }),
	movementHandler(
		205.f,
		720.0f,
		205.f,
		120.f,
		3.8f,
		9.8f,
		3.f * 0.3f,
		256.f,
		0.3f,
		4.9f,
		15.f
	)
{
	positionPlayerCenter.x = 5.f;
	positionPlayerCenter.y = -190.f;
	positionRectTopLeft.w = 6;
	positionRectTopLeft.h = 10;


	SDL_Texture* texture = playerSprite->getTexture();
	prev = playerStates::Falling;
	animations[playerStates::Idle] = SpriteAnimation::createAnimation("Idle", playerSprite->getRects()[1], texture, 2, 2, true);
	animations[playerStates::Running] = SpriteAnimation::createAnimation("Running", playerSprite->getRects()[3], texture, 4, 18, true);
	animations[playerStates::Jumping] = SpriteAnimation::createAnimation("Jumping", playerSprite->getRects()[5], texture, 7, 14, false);
	animations[playerStates::Falling] = SpriteAnimation::createAnimation("Falling", playerSprite->getRects()[7], texture, 7, 8, false);
}

Player::~Player() {
	delete playerSprite;
}


std::stack<SDL_Rect> Player::getStackRender() { return stckToRender; };
void Player::playerReleaseHandler(SDL_Scancode e) {
	if (e == SDL_SCANCODE_RIGHT) {
		dRight = false;
	}
	if (e == SDL_SCANCODE_LEFT) {
		dLeft = false;
	}
	if (e == SDL_SCANCODE_UP) {
		dUp = false;
	}
	if (e == SDL_SCANCODE_DOWN) {
		dDown = false;
	}
}


void Player::playerInputHandler(SDL_Scancode e) {
	if (e == SDL_SCANCODE_RIGHT) {
		dRight = true;
	}
	if (e == SDL_SCANCODE_LEFT) {
		dLeft = true;
	}
	if (e == SDL_SCANCODE_UP) {
		dUp = true;
	}
	if (e == SDL_SCANCODE_DOWN) {
		dDown = true;
	}
}

// Player Handling Code
// Player Handling Code

Sprite* Player::getSprite() {
	return playerSprite;
}
const Vector2D<float>& Player::getCoordinates() {
	return positionPlayerCenter;
}
const Vector2D<float>& Player::getDimensions() {
	return playerScale;
}
const SDL_Rect& Player::getPlayerPositionRect() {
	return positionRectTopLeft;
}




// Player Handling Code
// Player Handling Code
void Player::updatePlayerPositionWithVelocity() {
	positionPlayerCenter.x += movementHandler.getXVelocity() * GlobalVariables::getDeltaTime();
	positionPlayerCenter.y += movementHandler.getYVelocity() * GlobalVariables::getDeltaTime();
}

using RayCastContext = PlayerAnchor::Raycast::MyRayCastContext;
void Player::JumpHandling() {
	movementHandler.jump();
	isGrounded = false;
}

void Player::checkAreaCollision() {
	RayCastContext leftFoot;
	if (leftTorsoAnchor.f.getPositiveEnabled()) {
		leftFoot = leftTorsoAnchor.f.castRayPositive(
			leftTorsoAnchor.getAnchorPosition(),
			WorldManager::GetInstance().GetWorldId(),
			b2DefaultQueryFilter());
	}

	RayCastContext rightFoot;
	if (rightTorsoAnchor.f.getPositiveEnabled()) {
		rightFoot = rightTorsoAnchor.f.castRayPositive(
			rightTorsoAnchor.getAnchorPosition(),
			WorldManager::GetInstance().GetWorldId(),
			b2DefaultQueryFilter());
	}

	RayCastContext rightWall = centerAnchor.f.castRayPositive(
		centerAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());

	RayCastContext leftWall = centerAnchor.f.castRayNegative(
		centerAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());

	RayCastContext rightCeiling = rightTorsoAnchor.f.castRayNegative(
		rightTorsoAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());

	RayCastContext leftCeiling = leftTorsoAnchor.f.castRayNegative(
		rightTorsoAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());
	if (leftCeiling.hit || rightCeiling.hit) {
		if (movementHandler.getYVelocity() < 0) {
			movementHandler.setYVelocity(0.5f);
		}

		if (leftCeiling.hit && rightCeiling.hit) {
			positionPlayerCenter.y = std::min(leftCeiling.point.y, rightCeiling.point.y) + positionRectTopLeft.h;
		}
		else if (leftCeiling.hit) {
			positionPlayerCenter.y = leftCeiling.point.y + positionRectTopLeft.h;
		}
		else {
			positionPlayerCenter.y = rightCeiling.point.y + positionRectTopLeft.h;
		}
	}

	if (dUp && isGrounded && !leftCeiling.hit && !rightCeiling.hit) {
		JumpHandling();
		leftTorsoAnchor.f.setPositiveEnabled(false);
		rightTorsoAnchor.f.setPositiveEnabled(false);
		std::cout << "Jumped" << '\n';
	}
	else {
		leftTorsoAnchor.f.setPositiveEnabled(true);
		rightTorsoAnchor.f.setPositiveEnabled(true);
	}

	if (leftFoot.hit || rightFoot.hit) {
		if (movementHandler.getYVelocity() >= 0) {
			isGrounded = true;
			movementHandler.setYVelocity(0.f);

			if (leftFoot.hit && rightFoot.hit) {
				positionPlayerCenter.y = std::min(leftFoot.point.y, rightFoot.point.y) - positionRectTopLeft.h / 2;
			}
			else if (leftFoot.hit) {
				positionPlayerCenter.y = leftFoot.point.y - positionRectTopLeft.h / 2;
			}
			else {
				positionPlayerCenter.y = rightFoot.point.y - positionRectTopLeft.h / 2;
			}
		}
	}




	if (dRight) {
		movementHandler.moveXDirection(1, GlobalVariables::getDeltaTime());
	}
	if (dLeft) {
		movementHandler.moveXDirection(-1, GlobalVariables::getDeltaTime());
	}

	if (rightWall.hit) {
		movementHandler.resetPositiveXSpeed();
	}
	if (leftWall.hit) {
		movementHandler.resetNegativeXSpeed();
	}

}


void Player::update(SDL_Renderer* renderer, WorldGeneration& worldGeneration)
{
	movementHandler.gravityTick(GlobalVariables::getDeltaTime());
	leftTorsoAnchor.updateAnchorPosition({ positionPlayerCenter.x, positionPlayerCenter.y });
	rightTorsoAnchor.updateAnchorPosition({ positionPlayerCenter.x, positionPlayerCenter.y });
	centerAnchor.updateAnchorPosition({ positionPlayerCenter.x, positionPlayerCenter.y });

	checkAreaCollision();
	updatePlayerPositionWithVelocity();
	std::cout << positionPlayerCenter.x << " : " << positionPlayerCenter.y << " : " << movementHandler.getXVelocity() << " : " << movementHandler.getYVelocity() << '\n';

	// Update players positioning rect for use elsewhere and offputting camera coords
	positionRectTopLeft.x = positionPlayerCenter.x - positionRectTopLeft.w / 2;
	positionRectTopLeft.y = positionPlayerCenter.y - positionRectTopLeft.h / 2;
}

SDL_Rect Player::renderWorldToScreenCoords(SDL_Rect& rectToRender) {
	const int camOffsetX = (GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2 - positionPlayerCenter.x;
	const int camOffsetY = (GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2 - positionPlayerCenter.y;
	SDL_Rect screenRect = {
		rectToRender.x + camOffsetX,
		rectToRender.y + camOffsetY,
		rectToRender.w,
		rectToRender.h
	};
	return screenRect;
}

void Player::renderPlayer(SDL_Renderer* renderer, int screenWidth) {
	if (prev != stateManager.getCurrentState()) {
		animations[prev].resetCounter();
		prev = stateManager.getCurrentState();
	}
	SDL_Texture* texture = playerSprite->getTexture();
	const SDL_Rect* rect = animations[stateManager.getCurrentState()].play();

	SDL_Rect dst = SDL_Rect{
		-(positionRectTopLeft.w / 2) + (GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2,
		-(positionRectTopLeft.h / 2) + (GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2,
		positionRectTopLeft.w,
		positionRectTopLeft.h };

	SDL_RendererFlip flip;
	if (isFlipTexture()) {
		flip = SDL_FLIP_HORIZONTAL;
	}
	else {
		flip = SDL_FLIP_NONE;
	}
	SDL_SetRenderDrawColor(renderer, 0, 0, 200, 255);
	SDL_RenderCopyEx(renderer, texture, rect, &dst, NULL, NULL, flip);
	leftTorsoAnchor.f.drawRay(renderer, leftTorsoAnchor.getAnchorPosition(), leftTorsoAnchor.playerCenter);
	rightTorsoAnchor.f.drawRay(renderer, rightTorsoAnchor.getAnchorPosition(), rightTorsoAnchor.playerCenter);
	centerAnchor.f.drawRay(renderer, centerAnchor.getAnchorPosition(), centerAnchor.playerCenter);
}

bool Player::isFlipTexture() {
	//if (playerVelocity.x < 0) {
	//	isFlipped = true;
	//}
	//else {
	//	isFlipped = false;
	//}
	//return isFlipped;
	return false;
}


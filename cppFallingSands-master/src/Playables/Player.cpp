#include "Player.hpp"
#include "../Utility/GlobalVariables.hpp"
#include "../Textures/SpriteAnimation.hpp"
#include <iostream>
#include <string>
#include <tuple>
#include "../../../RigidBody.hpp"
#include "../../../WorldManager.hpp"
#include <algorithm>
#include "../../../PlayerRaycasts.hpp"
#include "../GameSetup/Rendering.hpp"
Player::Player(Sprite* sprite) :
	playerSprite(sprite),
	stateManager(),
	playerScale(16, 16),
	positionRectTopLeft(),
	playerWorldFeetRect(),
	playerCollision({ { 5.f, 0.f }, 0.f, 3.f, { 0.0, 8.0f } }, { { 5.f, 0.f }, 0.f, -3.f, { 0.0, 8.0f } }, { { 5.f, 0.f }, 0.f, 0.f, { 6.0f, 0.0f } }),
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
	positionRectTopLeft.w = 16;
	positionRectTopLeft.h = 16;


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
	if (playerCollision.isLeftFootEnabled()) {
		leftFoot = playerCollision.findLeftFootContext();
	}

	RayCastContext rightFoot;
	if (playerCollision.isRightFootEnabled()) {
		rightFoot = playerCollision.findRightFootContext();
	}

	RayCastContext rightWall = playerCollision.findRightWallContext();

	RayCastContext leftWall = playerCollision.findLeftWallContext();

	RayCastContext rightCeiling = playerCollision.findRightCeilingContext();

	RayCastContext leftCeiling = playerCollision.findLeftCeilingContext();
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
		playerCollision.setLeftFootEnabled(false);
		playerCollision.setRightFootEnabled(false);
		std::cout << "Jumped" << '\n';
	}
	else {
		playerCollision.setLeftFootEnabled(true);
		playerCollision.setRightFootEnabled(true);
	}

	if (leftFoot.hit || rightFoot.hit)
	{
		float groundY;
		if (leftFoot.hit && rightFoot.hit) {
			groundY = std::min(leftFoot.point.y, rightFoot.point.y);
		}
		else if (leftFoot.hit) {
			groundY = leftFoot.point.y;
		}
		else {
			groundY = rightFoot.point.y;
		}

		if (movementHandler.getYVelocity() >= 0.0f)
		{
			isGrounded = true;
			movementHandler.setYVelocity(0.0f);

			positionPlayerCenter.y =
				groundY - positionRectTopLeft.h / 2.0f;
		}
		else
		{
			isGrounded = false;
		}
	}
	else
	{
		isGrounded = false;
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


void Player::update(SDL_Renderer* renderer, WorldGeneration& worldGeneration, Camera& camera)
{
	movementHandler.gravityTick(GlobalVariables::getDeltaTime());

	checkAreaCollision();

	updatePlayerPositionWithVelocity();

	positionRectTopLeft.x = positionPlayerCenter.x - positionRectTopLeft.w / 2;
	positionRectTopLeft.y = positionPlayerCenter.y - positionRectTopLeft.h / 2;

	playerCollision.UpdateAnchorsPositions({
		positionPlayerCenter.x,
		positionPlayerCenter.y
		});

	camera.setCamPosition(positionRectTopLeft);
}

void Player::renderPlayer(SDL_Renderer* renderer)
{
	if (prev != stateManager.getCurrentState()) {
		animations[prev].resetCounter();
		prev = stateManager.getCurrentState();
	}

	SDL_Texture* texture = playerSprite->getTexture();
	stateManager.updatePlayerState({ movementHandler.getXVelocity(), movementHandler.getYVelocity() }, isGrounded);
	const SDL_Rect* rect = animations[stateManager.getCurrentState()].play();

	SDL_Rect dst = Camera::getInstance().WorldToScreen(positionRectTopLeft);

	SDL_RendererFlip flip = isFlipTexture()
		? SDL_FLIP_HORIZONTAL
		: SDL_FLIP_NONE;

	Rendering::drawTexture(texture, rect, dst, flip);

	playerCollision.DrawAnchors();
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
}

bool Player::isFlipTexture() {

	if (movementHandler.getXVelocity() < 0) {
		isFlipped = true;
	}
	else {
		isFlipped = false;
	}
	return isFlipped;
}


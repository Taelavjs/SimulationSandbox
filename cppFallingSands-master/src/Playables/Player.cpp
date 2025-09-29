#include "Player.hpp"
#include "../Utility/GlobalVariables.hpp"
#include "../Textures/SpriteAnimation.hpp"
#include <iostream>
#include <string>
#include <tuple>
#include "../../../RigidBody.hpp"


Player::Player(Sprite* sprite) :
	playerSprite(sprite),
	stateManager(),
	playerScale(16, 16),
	positionRectTopLeft(),
	playerWorldFeetRect(),
	leftTorsoAnchor({ 0.f, 0.f }, 0.f, 3.f, { 0.0, 5.0f }),
	rightTorsoAnchor({ 0.f, 0.f }, 0.f, -3.f, { 0.0, 5.0f }),
	centerAnchor({ 0.f, 0.f }, 0.f, 0.f, { 3.5, 0.0f })
{
	positionPlayerCenter.x = 0;
	positionPlayerCenter.y = 0;

	// Players Width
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

void Player::update(SDL_Renderer* renderer, WorldGeneration& worldGeneration)
{


	// Update players positioning rect for use elsewhere and offputting camera coords
	positionRectTopLeft.x = positionPlayerCenter.x + positionRectTopLeft.w / 2;
	positionRectTopLeft.y = positionPlayerCenter.y + positionRectTopLeft.h / 2;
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

	SDL_Rect dst = SDL_Rect{ -(positionRectTopLeft.w / 2) + (GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2, -(positionRectTopLeft.h / 2) + (GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2, (int)positionRectTopLeft.w, (int)positionRectTopLeft.h };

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


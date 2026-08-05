#include "PlayerMovement.hpp"
#include <utility>

PlayerMovement::PlayerMovement(float xMax, float xAcceleration, float desiredVelocity, float yMax,
							   float transitionSpeed, float gravity, float initJumpVelocity, float jumpHeight, float jumpDelay, float timeToApex,
							   float weight)
	: xVelocity(0.0f),
	xVelocityMax(xMax),
	xAcceleration(xAcceleration),
	desiredVelocity(desiredVelocity),
	yVelocity(0.0f),
	yVelocityMax(yMax),
	transitionSpeed(transitionSpeed),
	jumpTimeElapsed(0.0f),
	jumpDelay(jumpDelay),
	jumpHeight(jumpHeight),
	timeToApex(timeToApex),
	weight(weight)
{
	this->gravity = (2.0f * this->jumpHeight) / (this->timeToApex * this->timeToApex);
	this->initJumpVelocity = this->gravity * this->timeToApex;
}

void PlayerMovement::setXVelocity(float val) {
	xVelocity = val;
};
void PlayerMovement::setYVelocity(float val) {
	yVelocity = val;
};
float PlayerMovement::getXVelocity() {
	return xVelocity;
};
float PlayerMovement::getYVelocity() {
	return yVelocity;
};

void PlayerMovement::moveXDirection(const float direction, const float& deltaTime) {
	float alpha = deltaTime * transitionSpeed;
	xVelocity = xVelocity * (1 - alpha) + (desiredVelocity * direction) * alpha;
}

void PlayerMovement::resetPositiveXSpeed() {
	xVelocity = std::min(xVelocity, 0.f);
}
void PlayerMovement::resetNegativeXSpeed() {
	xVelocity = std::max(xVelocity, 0.f);
}

void PlayerMovement::gravityTick(float deltaTIme) {
	yVelocity += weight * gravity * deltaTIme;
	yVelocity = std::min(yVelocity, 150.f);
}

void PlayerMovement::jump() {
	yVelocity = -initJumpVelocity;
}
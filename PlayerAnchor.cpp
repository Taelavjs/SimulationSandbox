#include "PlayerAnchor.hpp"
#include "cppFallingSands-master/src/GameSetup/Rendering.hpp"

// === PlayerAnchor Implementation ===
PlayerAnchor::PlayerAnchor(b2Vec2 playerCenter, float yOff, float xOff, b2Vec2 castDirection)
	: f(castDirection), xOffset(xOff), yOffset(yOff), playerCenter(playerCenter)
{
}

b2Vec2 PlayerAnchor::getAnchorPosition() {
	return { playerCenter.x + xOffset, playerCenter.y + yOffset };
}

void PlayerAnchor::updateAnchorPosition(b2Vec2 updatedCenterPlayer) {
	playerCenter = updatedCenterPlayer;
}

// === Raycast Implementation ===

PlayerAnchor::Raycast::Raycast(b2Vec2 rayDirection)
	: rayDirection(rayDirection)
{
	r1 = std::rand() % 256;
	g1 = std::rand() % 256;
	b1 = std::rand() % 256;
	r2 = std::rand() % 256;
	g2 = std::rand() % 256;
	b2 = std::rand() % 256;
}

PlayerAnchor::Raycast::MyRayCastContext PlayerAnchor::Raycast::castRayPositive(
	b2Vec2 startAnchor, b2WorldId myWorldId, b2QueryFilter viewFilter) {

	b2Vec2 destination = { startAnchor.x + rayDirection.x, startAnchor.y + rayDirection.y };
	b2Vec2 translation = b2Sub(destination, startAnchor);
	MyRayCastContext context = {};
	b2World_CastRay(myWorldId, startAnchor, translation, viewFilter, &Raycast::MyCastCallback, &context);
	return context;
}

PlayerAnchor::Raycast::MyRayCastContext PlayerAnchor::Raycast::castRayNegative(
	b2Vec2 startAnchor, b2WorldId myWorldId, b2QueryFilter viewFilter) {

	b2Vec2 destination = { startAnchor.x - rayDirection.x, startAnchor.y - rayDirection.y };
	b2Vec2 translation = b2Sub(destination, startAnchor);
	MyRayCastContext context = {};
	b2World_CastRay(myWorldId, startAnchor, translation, viewFilter, &Raycast::MyCastCallback, &context);
	return context;
}

void PlayerAnchor::Raycast::drawRay(b2Vec2 start, const b2Vec2& playerCenter) {
	float startX = start.x;
	float startY = start.y;
	float endX = start.x + rayDirection.x;
	float endY = start.y + rayDirection.y;

	if (isPositiveEnabled) {

		Rendering::drawLineF({ startX, startY }, { endX, endY }, { r1, g1, b1, 255 }, playerCenter);
	}

	endX = start.x - rayDirection.x;
	endY = start.y - rayDirection.y;

	if (isNegativeEnabled) {
		Rendering::drawLineF({ startX, startY }, { endX, endY }, { r2, g2, b2, 255 }, playerCenter);
	}
}

void PlayerAnchor::Raycast::setPositiveEnabled(const bool& enabled) {
	isPositiveEnabled = enabled;
}

bool PlayerAnchor::Raycast::getPositiveEnabled() {
	return isPositiveEnabled;
}

void PlayerAnchor::Raycast::setNegativeEnabled(const bool& enabled) {
	isNegativeEnabled = enabled;
}

bool PlayerAnchor::Raycast::getNegativeEnabled() {
	return isNegativeEnabled;
}

float PlayerAnchor::Raycast::MyCastCallback(b2ShapeId shapeId, b2Vec2 point, b2Vec2 normal, float fraction, void* userContext) {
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

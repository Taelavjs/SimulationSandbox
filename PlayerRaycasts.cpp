#include "PlayerRaycasts.hpp"
#include "PlayerAnchor.hpp"
#include "cppFallingSands-master/src/Playables/Player.hpp"
#include "WorldManager.hpp"
using RayCastContext = PlayerAnchor::Raycast::MyRayCastContext;

PlayerRayCasts::PlayerRayCasts(
	PlayerAnchor leftTorso,
	PlayerAnchor rightTorso,
	PlayerAnchor centerTorso
) : leftTorsoAnchor(leftTorso), rightTorsoAnchor(rightTorso), centerAnchor(centerTorso)
{

};
RayCastContext PlayerRayCasts::findLeftFootContext() {
	return leftTorsoAnchor.f.castRayPositive(
		leftTorsoAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());
}

RayCastContext PlayerRayCasts::findRightFootContext() {
	return rightTorsoAnchor.f.castRayPositive(
		rightTorsoAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());
}

RayCastContext PlayerRayCasts::findLeftWallContext() {
	return centerAnchor.f.castRayNegative(
		centerAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());
}

RayCastContext PlayerRayCasts::findRightWallContext() {
	return centerAnchor.f.castRayPositive(
		centerAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());
}

RayCastContext PlayerRayCasts::findLeftCeilingContext() {
	return leftTorsoAnchor.f.castRayNegative(
		leftTorsoAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());
}

RayCastContext PlayerRayCasts::findRightCeilingContext() {
	return rightTorsoAnchor.f.castRayNegative(
		rightTorsoAnchor.getAnchorPosition(),
		WorldManager::GetInstance().GetWorldId(),
		b2DefaultQueryFilter());
}

bool PlayerRayCasts::isLeftCeilingEnabled() {
	return leftTorsoAnchor.f.getNegativeEnabled();
};
bool PlayerRayCasts::isRightCeilingEnabled() {
	return rightTorsoAnchor.f.getNegativeEnabled();

};
bool PlayerRayCasts::isLeftFootEnabled() {
	return leftTorsoAnchor.f.getPositiveEnabled();

};
bool PlayerRayCasts::isRightFootEnabled() {
	return rightTorsoAnchor.f.getPositiveEnabled();

};
bool PlayerRayCasts::isLeftWallEnabled() {
	return centerAnchor.f.getNegativeEnabled();

};
bool PlayerRayCasts::isRightWallEnabled() {
	return centerAnchor.f.getPositiveEnabled();

};

void PlayerRayCasts::setLeftCeilingEnabled(const bool& value) {
	leftTorsoAnchor.f.setNegativeEnabled(value);
};
void PlayerRayCasts::setRightCeilingEnabled(const bool& value) {
	rightTorsoAnchor.f.setNegativeEnabled(value);
};
void PlayerRayCasts::setLeftFootEnabled(const bool& value) {
	leftTorsoAnchor.f.setPositiveEnabled(value);
};
void PlayerRayCasts::setRightFootEnabled(const bool& value) {
	rightTorsoAnchor.f.setPositiveEnabled(value);
};
void PlayerRayCasts::setLeftWallEnabled(const bool& value) {
	centerAnchor.f.setNegativeEnabled(value);
};
void PlayerRayCasts::setRightWallEnabled(const bool& value) {
	centerAnchor.f.setPositiveEnabled(value);
};

void PlayerRayCasts::UpdateAnchorsPositions(b2Vec2 newPlayerCenter) {
	leftTorsoAnchor.updateAnchorPosition(newPlayerCenter);
	rightTorsoAnchor.updateAnchorPosition(newPlayerCenter);
	centerAnchor.updateAnchorPosition(newPlayerCenter);
};

void PlayerRayCasts::DrawAnchors(SDL_Renderer* renderer) {
	leftTorsoAnchor.f.drawRay(renderer, leftTorsoAnchor.getAnchorPosition(), leftTorsoAnchor.playerCenter);
	rightTorsoAnchor.f.drawRay(renderer, rightTorsoAnchor.getAnchorPosition(), rightTorsoAnchor.playerCenter);
	centerAnchor.f.drawRay(renderer, centerAnchor.getAnchorPosition(), centerAnchor.playerCenter);
};

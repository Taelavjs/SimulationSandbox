#include "PlayerAnchor.hpp"
#ifndef PLAYERRAYCASTS
#define PLAYERRAYCASTS
using RayCastContext = PlayerAnchor::Raycast::MyRayCastContext;
class PlayerRayCasts {
public:
	PlayerRayCasts(
		PlayerAnchor leftTorso,
		PlayerAnchor rightTorso,
		PlayerAnchor centerTorso
	);
public:
	RayCastContext findLeftFootContext();
	RayCastContext findRightFootContext();
	RayCastContext findLeftWallContext();
	RayCastContext findRightWallContext();
	RayCastContext findLeftCeilingContext();
	RayCastContext findRightCeilingContext();

	bool isLeftCeilingEnabled();
	bool isRightCeilingEnabled();
	bool isLeftFootEnabled();
	bool isRightFootEnabled();
	bool isLeftWallEnabled();
	bool isRightWallEnabled();

	void setLeftCeilingEnabled(const bool& value);
	void setRightCeilingEnabled(const bool& value);
	void setLeftFootEnabled(const bool& value);
	void setRightFootEnabled(const bool& value);
	void setLeftWallEnabled(const bool& value);
	void setRightWallEnabled(const bool& value);
	void UpdateAnchorsPositions(b2Vec2 newPlayerCenter);
	void DrawAnchors(SDL_Renderer* renderer);

private:
	PlayerAnchor leftTorsoAnchor;
	PlayerAnchor rightTorsoAnchor;
	PlayerAnchor centerAnchor;
};

#endif
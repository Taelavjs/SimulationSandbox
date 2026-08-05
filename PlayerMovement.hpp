#ifndef PLAYER_MOVEMENT
#define PLAYER_MOVEMENT

class PlayerMovement {
public:
	PlayerMovement(float xMax, float xAcceleration, float desiredVelocity, float yMax,
				   float transitionSpeed, float gravity, float initJumpVelocity, float jumpHeight, float jumpDelay, float timeToApex, float weight = 10.f);

	void setXVelocity(float val);
	void setYVelocity(float val);
	float getXVelocity();
	float getYVelocity();
	void moveXDirection(const float direction, const float& deltaTime);
	void resetPositiveXSpeed();
	void resetNegativeXSpeed();
	void gravityTick(float deltaTIme);
	void jump();
private:
	// X SPEED VARS
	float xVelocity;
	float xVelocityMax;
	float xAcceleration;
	float desiredVelocity;

	// Y SPEED VARS
	float yVelocity;
	float yVelocityMax;
	float transitionSpeed;
	float jumpTimeElapsed;
	float jumpDelay;
	float jumpHeight;
	float timeToApex;
	float gravity;
	float initJumpVelocity;

	// ECT
	float weight = 30.f;
};

#endif
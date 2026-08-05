#include "PlayerStateManager.hpp"

PlayerStateManager::PlayerStateManager()
{
}

PlayerStateManager::~PlayerStateManager()
{
}

playerStates PlayerStateManager::getCurrentState()
{
	return currentState;
}

void PlayerStateManager::updatePlayerState(Vector2D<float> playerVelocity, bool isGrounded)
{
	switch (currentState) {
		case playerStates::Idle:
			//std::cout << "Current State : " << "Idle" << "Velocity : " << playerVelocity.x << " " << playerVelocity.y << '\n';
			idleStateChangeConditions(playerVelocity, isGrounded);
			break;
		case playerStates::Jumping:
			//std::cout << "Current State : " << "Jumping" << "Velocity : " << playerVelocity.x << " " << playerVelocity.y << '\n';
			jumpingStateChangeConditions(playerVelocity, isGrounded);
			break;
		case playerStates::Falling:
			//std::cout << "Current State : " << "Falling" << "Velocity : " << playerVelocity.x << " " << playerVelocity.y << '\n';
			fallingStateChangeConditions(playerVelocity, isGrounded);
			break;
		case playerStates::Running:
			//std::cout << "Current State : " << "Running" << "Velocity : " << playerVelocity.x << " " << playerVelocity.y << '\n';
			runningStateChangeConditions(playerVelocity, isGrounded);
			break;
	}
}

void PlayerStateManager::idleStateChangeConditions(
	Vector2D<float> velocity,
	bool isGrounded)
{
	if (!isGrounded)
	{
		if (velocity.y < 0)
			currentState = playerStates::Jumping;

		else if (velocity.y > 0)
			currentState = playerStates::Falling;
	}
	else if (std::abs(velocity.x) > 0)
	{
		currentState = playerStates::Running;
	}
}

void PlayerStateManager::runningStateChangeConditions(
	Vector2D<float> velocity,
	bool isGrounded)
{
	if (!isGrounded)
	{
		if (velocity.y < 0)
			currentState = playerStates::Jumping;

		else if (velocity.y > 0)
			currentState = playerStates::Falling;
	}
	else if (std::abs(velocity.x) == 0)
	{
		currentState = playerStates::Idle;
	}
}

void PlayerStateManager::jumpingStateChangeConditions(
	Vector2D<float> velocity,
	bool isGrounded)
{
	if (isGrounded)
	{
		if (std::abs(velocity.x) > 0)
			currentState = playerStates::Running;
		else
			currentState = playerStates::Idle;
	}
	else if (velocity.y > 0)
	{
		currentState = playerStates::Falling;
	}
}

void PlayerStateManager::fallingStateChangeConditions(
	Vector2D<float> velocity,
	bool isGrounded)
{
	if (isGrounded)
	{
		if (std::abs(velocity.x) > 0)
			currentState = playerStates::Running;
		else
			currentState = playerStates::Idle;
	}
	else if (velocity.y < 0)
	{
		currentState = playerStates::Jumping;
	}
}
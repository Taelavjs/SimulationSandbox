#include "Camera.hpp"
#include "cppFallingSands-master/src/Utility/GlobalVariables.hpp"
#include <SDL.h> 

// Static member definitions
float Camera::x = 0.0f;
float Camera::y = 0.0f;
int Camera::width = 1920;
int Camera::height = 1080;


void Camera::setCamPosition(const SDL_Rect& playerRect) {
	x = playerRect.x + playerRect.w / 2.0f
		- Camera::width / (2.0f * GlobalVariables::rendererScale);

	y = playerRect.y + playerRect.h / 2.0f
		- Camera::height / (2.0f * GlobalVariables::rendererScale);
}

Vector2D<float> Camera::getCameraOffset() {
	return {
		-x,
		-y
	};
}

SDL_Rect Camera::WorldToScreen(const SDL_Rect& worldRect)
{
	return {
		static_cast<int>((worldRect.x - x) * GlobalVariables::rendererScale),
		static_cast<int>((worldRect.y - y) * GlobalVariables::rendererScale),
		static_cast<int>(worldRect.w * GlobalVariables::rendererScale),
		static_cast<int>(worldRect.h * GlobalVariables::rendererScale)
	};
}

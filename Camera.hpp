#include "cppFallingSands-master/src/Utility/Velocity.hpp"
#include <SDL_rect.h>
#ifndef CAMERA 
#define CAMERA 

class Camera {
public:
	static Camera& getInstance() {
		static Camera camera;
		return camera;
	}

	// Core Camera Getters/Setters (Using your existing code)
	static Vector2D<float> getCamPosition() { return { x, y }; };
	static Vector2D<int> getCamSize() { return { width, height }; };
	static void setCamSize(int w, int h) {
		height = h;
		width = w;
	}
	// This method will be used to center the camera on the player
	static void setCamPosition(const SDL_Rect& playerRect);
	static SDL_Rect calculateChunkScreenRect(const Vector2D<int>& globalCoords, const SDL_Rect& playerRect);
	static SDL_Rect calculateObjectScreenRect(const SDL_Rect& worldObjectRect);

	static SDL_Rect WorldToScreen(const SDL_Rect& worldRect);
	// Gets the current camera offset (the amount to shift a world point)
	static Vector2D<float> getCameraOffset();

	Camera(Camera const&) = delete;
	void operator=(Camera const&) = delete;

private:
	Camera() {};

	// Static member declarations (You already have these)
	static float x; // Camera's center X world coordinate
	static float y; // Camera's center Y world coordinate
	static int width;
	static int height;
};

#endif
#include "Camera.hpp"
#include "cppFallingSands-master/src/Utility/GlobalVariables.hpp"
#include <SDL.h> 

// Static member definitions
float Camera::x = 0.0f;
float Camera::y = 0.0f;
int Camera::width = 1920; // <-- Now representing the desired screen width
int Camera::height = 1080; // <-- Now representing the desired screen height


void Camera::setCamPosition(const SDL_Rect& playerRect) {
	x = playerRect.x + playerRect.w / 2.0f;
	y = playerRect.y + playerRect.h / 2.0f;
}

// NOTE: This function's meaning changes slightly. 
// It now defines the offset from the screen center to the camera's world position, 
// using the screen size as the frame of reference.
Vector2D<float> Camera::getCameraOffset() {
	// We use half of the screen's logical size (width/height) as the new reference center
	const float screen_center_x = (float)Camera::width / 2.0f;
	const float screen_center_y = (float)Camera::height / 2.0f;

	// The offset is the difference between the screen center and the camera's position (x,y)
	// in world space, but scaled. Since the coordinate systems are mixed here, we must 
	// rely on the chunk/object functions for the final screen coordinates.
	// We will keep this function simple for now, as it is only used by WorldToScreen.

	// Since WorldToScreen only seems to apply a non-scaled offset, we'll revert this to the 
	// previous world-based center if WorldToScreen is used for non-chunk rendering:

	const float world_center_unit = (GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2.0f;

	return {
		world_center_unit - x,
		world_center_unit - y
	};
}

SDL_Rect Camera::WorldToScreen(const SDL_Rect& worldRect) {
	Vector2D<float> offset = getCameraOffset();

	SDL_Rect screenRect = {
		(int)(worldRect.x + offset.x),
		(int)(worldRect.y + offset.y),
		worldRect.w,
		worldRect.h
	};
	return screenRect;
}

SDL_Rect Camera::calculateChunkScreenRect(const Vector2D<int>& globalCoords, const SDL_Rect& playerRect) {

	const int playerCenterX = playerRect.x + playerRect.w / 2;
	const int playerCenterY = playerRect.y + playerRect.h / 2;

	const int globalOffputX = globalCoords.x * GlobalVariables::chunkSize;
	const int globalOffputY = globalCoords.y * GlobalVariables::chunkSize;

	// **KEY CHANGE 1**: We use Camera::width and Camera::height for the half-size calculation
	const int screenHalfWidth = Camera::width / 2;
	const int screenHalfHeight = Camera::height / 2;

	SDL_Rect dstRect = {
		// Initial X/Y Position Calculation (using the World Map Size constant as offset, which is unusual, but keeping your original math structure)
		(((GlobalVariables::chunkSize / GlobalVariables::worldChunkWidth)) + globalOffputX) * GlobalVariables::rendererScale ,
		(((GlobalVariables::chunkSize / GlobalVariables::worldChunkWidth)) + globalOffputY) * GlobalVariables::rendererScale,

		// Size:
		GlobalVariables::chunkSize * GlobalVariables::rendererScale,
		GlobalVariables::chunkSize * GlobalVariables::rendererScale
	};

	// Corrected Logic (Using new screen center):
	dstRect.x -= playerCenterX * GlobalVariables::rendererScale - screenHalfWidth;
	dstRect.y -= playerCenterY * GlobalVariables::rendererScale - screenHalfHeight;

	return dstRect;
}


// Function to handle centering for the player/objects
SDL_Rect Camera::calculateObjectScreenRect(const SDL_Rect& worldObjectRect) {
	// **KEY CHANGE 3**: Replace the map size constant with the actual screen size constant.
	const int screenHalfWidth = Camera::width / 2;
	const int screenHalfHeight = Camera::height / 2;

	SDL_Rect dst = {
		// X position: -(scaled_width / 2) + screenHalfWidth (960)
		(int)(-(worldObjectRect.w * GlobalVariables::rendererScale / 2) + screenHalfWidth) ,
		// Y position: -(scaled_height / 2) + screenHalfHeight (540)
		(int)(-(worldObjectRect.h * GlobalVariables::rendererScale / 2) + screenHalfHeight)  ,

		// Width and Height: scaled size
		(int)(worldObjectRect.w * GlobalVariables::rendererScale) ,
		(int)(worldObjectRect.h * GlobalVariables::rendererScale)
	};

	return dst;
}
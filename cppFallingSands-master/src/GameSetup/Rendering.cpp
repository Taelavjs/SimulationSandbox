#include "Rendering.hpp"
#include "../Utility/GlobalVariables.hpp"
#include <stack>
#include <iostream>
#include <vector>
#include "../../../Camera.hpp"

SDL_Window* Rendering::window = nullptr;
SDL_Renderer* Rendering::renderer = nullptr;
int Rendering::offsetX = 0;
int Rendering::offsetY = 0;
uint32_t Rendering::blackColor = SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32), 0, 0, 30, 255);
uint32_t Rendering::redColor = SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32), 255, 0, 0, 255);

void Rendering::setValues() {
	SDL_Init(SDL_INIT_VIDEO);
	std::cout << "Everything SDL Initialized Correctly" << '\n';
	Camera& camera = Camera::getInstance();

	int worldWidth = 1920;
	int worldHeight = 1080;

	camera.setCamSize(worldWidth, worldHeight);

	Rendering::window = SDL_CreateWindow(
		GlobalVariables::title.c_str(),
		SDL_WINDOWPOS_CENTERED,
		SDL_WINDOWPOS_CENTERED,
		worldWidth,
		worldHeight,
		SDL_WINDOW_SHOWN
	);
	Rendering::renderer = SDL_CreateRenderer(Rendering::window, -1, 0);

	SDL_RenderSetLogicalSize(renderer, worldWidth, worldHeight);

	SDL_SetRenderTarget(renderer, nullptr);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
	SDL_RenderPresent(Rendering::renderer);
	SDL_PumpEvents();
}

Rendering::~Rendering()
{
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
}

SDL_Renderer* Rendering::getRenderer() {
	return renderer;
};

void Rendering::ShowSubchunks(uint32_t* pixels, const int& row, const int& col) {
	if (row % GlobalVariables::subChunkSizeX == 0 || col % GlobalVariables::subChunkSizeX == 0) pixels[row * GlobalVariables::chunkSize + col] = redColor;
}

void Rendering::renderPlayer(Player* player) {
	player->renderPlayer(renderer);
	// DEBUG RENDER QUEUE
	//std::stack<SDL_Rect> toRender = player->getStackRender();
}

void Rendering::showRendering() {
	SDL_RenderPresent(renderer);
	SDL_RenderClear(renderer);
}

void Rendering::drawLineF(const b2Vec2& startPosition,
						  const b2Vec2& endPosition,
						  const SDL_Color& color)
{
	const Camera& camera = Camera::getInstance();

	b2Vec2 screenStart = camera.worldToScreenPoint(startPosition);
	b2Vec2 screenEnd = camera.worldToScreenPoint(endPosition);

	SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
	SDL_RenderDrawLineF(renderer, screenStart.x, screenStart.y, screenEnd.x, screenEnd.y);
}

void Rendering::drawLine(const Vector2D<int>& startPosition, const Vector2D<int> endPosition,
						 const SDL_Color& color, const SDL_Rect& playerCenter)
{
	const int worldCenterX = (GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2;
	const int worldCenterY = (GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2;

	const int playerCenterX = playerCenter.x + playerCenter.w / 2;
	const int playerCenterY = playerCenter.y + playerCenter.h / 2;

	SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
	SDL_RenderDrawLine(renderer,
					   ((startPosition.x - playerCenter.x) * GlobalVariables::rendererScale + worldCenterX),
					   ((startPosition.y - playerCenter.y) * GlobalVariables::rendererScale + worldCenterY),
					   ((endPosition.x - playerCenter.x) * GlobalVariables::rendererScale + worldCenterX),
					   ((endPosition.y - playerCenter.y) * GlobalVariables::rendererScale + worldCenterY));
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
}
void Rendering::drawTexture(
	SDL_Texture* textureToRender,
	const SDL_Rect* rect,
	const SDL_Rect& dst,
	SDL_RendererFlip flip)
{
	SDL_RenderCopyEx(
		renderer,
		textureToRender,
		rect,
		&dst,
		0.0,
		nullptr,
		flip
	);
}
void Rendering::drawChunks(SDL_Texture* textureToRender, SDL_Texture* debugTexture, const Vector2D<int>& globalCoords, const SDL_Rect& playerRect) {
	Camera& camera = Camera::getInstance();

	SDL_Rect worldRect{
		globalCoords.x * GlobalVariables::chunkSize,
		globalCoords.y * GlobalVariables::chunkSize,
		GlobalVariables::chunkSize,
		GlobalVariables::chunkSize
	};

	SDL_Rect dstRect = camera.WorldToScreen(worldRect);

	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
	SDL_SetTextureBlendMode(debugTexture, SDL_BLENDMODE_BLEND);

	SDL_RenderCopy(renderer, textureToRender, nullptr, &dstRect);
	SDL_RenderCopy(renderer, debugTexture, nullptr, &dstRect);
}
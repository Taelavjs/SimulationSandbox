#include "Sprite.hpp" // Test Commit
#include "../GameSetup/Rendering.hpp"
#include <iostream>

Sprite::Sprite()
{
	const char* srcPath{ "C:\\Users\\taela\\source\\repos\\FallingSandsSumoSimulation\\cppFallingSands-master\\Sprites\\AnimationSheet_Character.png" };
	int width{ 32 };
	int height{ 32 };
	int rows{ 9 };
	int cols{ 8 };

	SDL_Renderer* renderer = Rendering::getRenderer();
	rectSheet.resize(rows);
	for (int i = 0; i < rows; ++i) {
		rectSheet[i].resize(cols, { 0, 0, 0, 0 });
	}

	surface = IMG_Load(srcPath);
	texture = SDL_CreateTextureFromSurface(renderer, surface);

	for (int y = 0; y < rows; ++y) {
		for (int x = 0; x < cols; ++x) {

			SDL_Rect srcRect = { x * width, y * height, width, height };
			rectSheet[y][x] = srcRect;
		}
	}
}

void Sprite::showSpriteSheet(int& rows, int& cols) {
	// RENDERER DEBUG SETUP PRIOR TO INITIAL SETUP IN RENDERING CLASS
	SDL_Renderer* renderer = Rendering::getRenderer();
	SDL_SetRenderTarget(renderer, nullptr);  // Reset the rendering target after the loop
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
	SDL_RenderClear(renderer);
	// ***

	int tileSize = 32;
	int spacing = 0;
	for (int i = 0; i < rows; ++i)
	{
		for (int j = 0; j < cols; ++j)
		{
			SDL_Rect rect = {
				j * (tileSize + spacing),
				i * (tileSize + spacing),
				tileSize ,
				tileSize
			};
			SDL_RenderCopy(renderer, texture, &rectSheet[i][j], &rect);
		}
	}
	SDL_RenderPresent(renderer);
	SDL_PumpEvents();
}

Sprite::~Sprite() {
	SDL_DestroyTexture(texture);
	SDL_FreeSurface(surface);
}

// This is flawed but works fine - sprite animation is based on fps not time currently
// This is not universally reusable
// SDL_Rect* Sprite::blinkCycle(){
//     if(rowTwoCounter >= 2) {
//         rowTwoCounter = 0;
//     }
//     rowTwoCounter++;
//     return &rectSheet[1][rowTwoCounter-1];
// }

// SDL_Rect* Sprite::runCycle(){
//     if(rowFourCounter >=5) {
//         rowFourCounter = 0;
//     }
//     return &rectSheet[3][rowFourCounter++];
// }

SDL_Texture* Sprite::getTexture() {
	return texture;
}

std::vector<std::vector<SDL_Rect>> Sprite::getRects() {
	return rectSheet;
}

#include "Game.hpp"
#include <string>
#include <future>
#include <iostream>
#include "../Playables/Player.hpp"
#include "../Textures/Sprite.hpp"
#include "Rendering.hpp"
#include "../Utility/GlobalVariables.hpp"
#include <random>
#include "../../../RigidBody.hpp"
#include "../../../WorldManager.hpp"
#include "../../../DynamicObject.cpp"

// INSTANTIATION AND DELETION

Game::Game()
	: isRunning(true),
	threadPool(2),
	camera(Camera::getInstance()),
	// Initialize PixelType members directly.
	rockType(false, false, true, false, false, 20, 10, 0, SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32), 150, 170, 100, 255)),
	sandType(true, false, true, false, false, 2, 5, 0, SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32), 200, 200, 0, 255)),
	waterType(true, true, false, false, false, 8, 5, 0, SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32), 0, 50, 180, 200)),
	oilType(true, true, false, false, true, 14, 10, 0.7, SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32), 155, 155, 21, 255)),
	napalmType(true, true, false, false, true, 8, 8, 0, SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32), 255, 50, 25, 200)),
	smokeType(true, false, false, true, false, 5, 2, 0, SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32), 130, 130, 130, 255)),

	rock(new Rock(&rockType)),
	sand(new Sand(&sandType)),
	water(new Water(&waterType)),
	oil(new Oil(&oilType)),
	napalm(new Napalm(&napalmType)),
	smoke(new Smoke(&smokeType)),

	terrainGenerator(sand, water, rock, smoke, napalm, oil),
	worldGeneration(),
	prevPosition(0, 0) {
	// Initializing keyboard state
	SDL_GetKeyboardState(&numKeys);
	prevKeys = new Uint8[numKeys];
	SDL_PumpEvents();

	// Initializing chunk variables
	numChunksX = GlobalVariables::chunkSize / GlobalVariables::subChunkSizeY;
	numChunksY = GlobalVariables::chunkSize / GlobalVariables::subChunkSizeY;
}

Game::~Game()
{
}

void Game::init()
{
	// Init rendering
	Rendering::setValues();

	// Player Init
	Sprite* playerSprite = new Sprite();
	player = new Player(playerSprite);
	// Generate World
	terrainMapWorld = terrainGenerator.generateTerrainMap();
	noiseMapWorld = terrainGenerator.generateNoiseMap();
	terrainGenerator.markChunksLive({ 0, 0 }, { 0, 0 });
	terrainGenerator.instantiateChunks({ 0, 0 }, worldGeneration, terrainMapWorld, noiseMapWorld);
}

// Handles player input
void Game::handleEvents()
{
	const Uint8* e = SDL_GetKeyboardState(&numKeys);

	int xScreen{}, yScreen{};
	if (e)
	{
		int xScreen, yScreen;
		float x, y;
		SDL_GetMouseState(&xScreen, &yScreen);
		SDL_RenderWindowToLogical(Rendering::getRenderer(), xScreen, yScreen, &x, &y);
		const SDL_Rect& playerRect = player->getPlayerPositionRect();
		x = x / GlobalVariables::rendererScale + (playerRect.x + playerRect.w / 2) - ((Camera::getCamSize().x) / 2) / GlobalVariables::rendererScale;
		y = y / GlobalVariables::rendererScale + (playerRect.y + playerRect.h / 2) - ((Camera::getCamSize().y) / 2) / GlobalVariables::rendererScale;

		if (e[SDL_SCANCODE_P])
		{
			setRunning(false);
		}
		else if (e[SDL_SCANCODE_A])
		{
			playerPlacedPixelsSquare(x, y, water);
		}
		else if (e[SDL_SCANCODE_D])
		{
			playerPlacedPixelsSquare(x, y, oil);
		}
		else if (e[SDL_SCANCODE_S])
		{
			playerPlacedPixelsSquare(x, y, napalm);
		}
		else if (e[SDL_SCANCODE_W])
		{
			playerPlacedPixelsSquare(x, y, sand);
		}
		else if (e[SDL_SCANCODE_Q])
		{
			playerPlacedPixelsSquare(x, y, smoke);
		}
		else if (e[SDL_SCANCODE_F])
		{
			playerPlacedPixelsSquare(x, y, rock);
		}
		else if (e[SDL_SCANCODE_U])
		{
			// Create a 1x1 square at cursor
			std::unique_ptr<RigidBody> res = std::make_unique<RigidBody>(
				ShapeType::Box,
				b2Vec2{ 1.f * x,  1.f * y },
				b2Rot{ 0.f },
				111.f,
				11.f,
				false,
				b2Vec2{ 4.f, 4.f },
				1.f
			);
			rigidBodies.push_back(std::move(res));
		}

		for (int i = 0; i < numKeys; ++i) {
			if (e[i] == 1) {
				player->playerInputHandler((SDL_Scancode)i);
			}
		}
	}
	for (int i = 0; i < numKeys; ++i) {
		if (prevKeys[i] == 1 && e[i] == 0) {
			player->playerReleaseHandler((SDL_Scancode)i);
		}
	}
	if (numKeys > 0) {
		memcpy(prevKeys, e, numKeys);
	}
	SDL_PumpEvents();
}

void Game::playerPlacedPixelsSquare(const int x, const int y, Pixel* type) {
	for (int i = x - 10; i < x + 10; i++) {
		for (int j = y - 10; j < y + 10; j++) {
			if (i < 0 || i >= GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth ||
				j < 0 || j >= GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) continue;
			Pixel*& pix = worldGeneration.getPixelFromGlobal({ i, j });
			if (pix != nullptr) {
				delete pix;
			}
			pix = type->clone();
			worldGeneration.forceUpdatePixelFromGlobal({ i, j });
		}
	}
}

// Logic to update a single pixel, sets its updated state and the state of its neighbors if required
void Game::updateSequence(const int& row, const int& col)
{
	frameCount++;
	Pixel* pixel = worldGeneration.getPixelFromGlobal(Vector2D(col, row));
	if (pixel == nullptr)
		return;
	if (pixel->getProcessed())
		return;
	if (pixel->type->isFlammable)
	{
		if (worldGeneration.getPixelFromGlobal(Vector2D(col, row))->getOnFire()) {
			worldGeneration.forceUpdatePixelFromGlobal({ col, row });
		}

		if (worldGeneration.getPixelFromGlobal(Vector2D(col, row))->fireTick(worldGeneration, row, col, terrainGenerator.getSmokePtr()))
		{
			worldGeneration.burntSmoke(row, col, terrainGenerator.getSmokePtr());
			return;
		};
	}
	pixel->update(row, col, worldGeneration);
}

// Updates a region within a chunk
void Game::worker(const Vector2D<int>& globalChunk, const Vector2D<float>& playerCoords, chunkBoundingBox& box) {
	const int minRow = box.getMinY();
	const int maxRow = box.getMaxY();
	const int minCol = box.getMinX();
	const int maxCol = box.getMaxX();
	for (int row = minRow; row <= maxRow; ++row) {
		const int globalRow = globalChunk.y * GlobalVariables::chunkSize + row;
		for (int col = minCol; col <= maxCol; ++col) {
			const int globalCol = globalChunk.x * GlobalVariables::chunkSize + col;
			updateSequence(globalRow, globalCol);
		}
	}
}

// Sets up multithreading to work on disconnected chunks, in set regions
void Game::MultiThreadWorker(const int startIndex, const int startYIndex,
							 const Vector2D<float>& playerCoords) {
	for (int y = startYIndex; y < GlobalVariables::worldChunkWidth; y += 2)
	{
		for (int x = startIndex; x < GlobalVariables::worldChunkWidth; x += 2)
		{
			if (!terrainGenerator.isLiveChunk(x, y))
				continue;

			Vector2D<int> chunkPos{ x, y };

			auto& box = worldGeneration.getChunk(chunkPos).getDirtyRect();

			threadPool.enqueue([this, chunkPos, &box, playerCoords]()
							   {
								   worker(chunkPos, playerCoords, box);
							   });
		}
	}

	threadPool.wait_for_all_tasks();
}

void Game::update() {
	Vector2D dimensions = player->getDimensions();
	const Vector2D<float>& playerCoords = player->getCoordinates();
	const Vector2D<int> currChunk = { (int)(playerCoords.x / GlobalVariables::chunkSize), (int)(playerCoords.y / GlobalVariables::chunkSize) };

	if (prevPosition.x != currChunk.x || prevPosition.y != currChunk.y) {
		terrainGenerator.markChunksLive(currChunk, prevPosition);
		terrainGenerator.instantiateChunks(currChunk, worldGeneration, terrainMapWorld, noiseMapWorld);
		prevPosition = currChunk;
	}

	MultiThreadWorker(0, 0, playerCoords);
	MultiThreadWorker(1, 0, playerCoords);
	MultiThreadWorker(0, 1, playerCoords);
	MultiThreadWorker(1, 1, playerCoords);
	WorldManager::GetInstance().step();

	player->update(Rendering::getRenderer(), worldGeneration, camera);
	const auto& pos = player->getCoordinates();
	for (int y = currChunk.y - GlobalVariables::playerLiveChunkRadius; y <= currChunk.y + GlobalVariables::playerLiveChunkRadius; ++y)
	{
		for (int x = currChunk.x - GlobalVariables::playerLiveChunkRadius; x <= currChunk.x + GlobalVariables::playerLiveChunkRadius; ++x)
		{
			if (y < 0 || y >= GlobalVariables::worldChunkWidth)
				continue;

			if (x < 0 || x >= GlobalVariables::worldChunkWidth)
				continue;

			if (!terrainGenerator.isLiveChunk(x, y))
				continue;

			Chunk& chunk = worldGeneration.getChunk({ x, y });

			if (!chunk.getDirtyRect().getIsDirty())
				continue;

			chunk.updateb2ChunkRb();
			chunk.drawSimplifiedPolygonsTexture();
		}
	}
	worldGeneration.clearPixelProcessed();
}

void Game::RenderThreads() {
}

void Game::render()
{
	const auto& playerPositionRect = player->getPlayerPositionRect();
	const Vector2D<int> currChunk = { (int)(playerPositionRect.x / GlobalVariables::chunkSize), (int)(playerPositionRect.y / GlobalVariables::chunkSize) };
	for (int y = currChunk.y - GlobalVariables::playerLiveChunkRadius; y <= currChunk.y + GlobalVariables::playerLiveChunkRadius; ++y)
	{
		if (y < 0 || y >= GlobalVariables::worldChunkWidth)
			continue;

		for (int x = currChunk.x - GlobalVariables::playerLiveChunkRadius; x <= currChunk.x + GlobalVariables::playerLiveChunkRadius; ++x)
		{
			if (x < 0 || x >= GlobalVariables::worldChunkWidth)
				continue;

			if (!terrainGenerator.isLiveChunk(x, y))
				continue;

			Chunk& chunk = worldGeneration.getChunk({ x, y });
			chunk.generateChunkTexture(playerPositionRect);
			chunk.RenderDirtyRectToTexture(playerPositionRect);
			chunk.SDLRenderFunctions(playerPositionRect);

			chunk.getDirtyRect().reset();
		}
	}
	Rendering::renderPlayer(player);
	renderRigidBodies({ (float)playerPositionRect.x + playerPositionRect.w / 2, (float)playerPositionRect.y + playerPositionRect.h / 2 });
	renderDynamicObjs(worldDynamicObjs);
	Rendering::showRendering();
}

void Game::clean() {
};

double Game::randomnumber()
{
	static std::default_random_engine rng;
	std::uniform_real_distribution<double> dist(0.0, 1.0);
	return dist(rng);
}

void Game::renderRigidBodies(Vector2D<float> playerOffset) {
	for (const auto& ptr : rigidBodies) {
		ptr->draw(Rendering::getRenderer());
	}
}

void Game::renderDynamicObjs(std::vector<std::unique_ptr<DynamicObject>>& dynamicObjects) { // Pass by reference	for (auto& ptr : dynamicObjects) {
	for (auto& ptr : dynamicObjects) {
		ptr->update(); // Use -> to call methods on the pointer
		ptr->Render();
	}
}
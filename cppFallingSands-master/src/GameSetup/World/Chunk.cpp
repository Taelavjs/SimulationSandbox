#include "../../../../WorldManager.hpp"
#include "../../Algorithm/Douglas.hpp"
#include "../../Algorithm/MarchingSquares.hpp"
#include "../../Elements/BaseElements/Pixel.hpp"
#include "../../Utility/GlobalVariables.hpp"
#include "../Rendering.hpp"
#include "..\..\..\..\SubChunkBoundingBox.hpp"
#include "..\..\..\..\triangulate.h"
#include "..\..\Utility\Velocity.hpp"
#include "Chunk.hpp"
#include <box2d/box2d.h>
#include <box2d/types.h>
#include <box2d\collision.h>
#include <box2d\math_functions.h>
#include <chrono>
#include <cstdint>
#include <random>
#include <SDL_blendmode.h>
#include <SDL_pixels.h>
#include <SDL_rect.h>
#include <SDL_render.h>
#include <SDL_stdinc.h>
#include <stack>
#include <unordered_map>
#include <utility>
#include <vector>

// Instantion and deletion
// Create chunk at global chunk position
Chunk::Chunk(Vector2D<int> chunkGlobalCoords)
	:globalCoords(chunkGlobalCoords), texture(nullptr), linesTexture(nullptr)
{
	pixels = new uint32_t[GlobalVariables::chunkSize * GlobalVariables::chunkSize];
	for (int i = 0; i < GlobalVariables::chunkSize; i++) {
		for (int j = 0; j < GlobalVariables::chunkSize; j++) {
			vec[i][j] = nullptr;
		}
	}
}
// Create empty placeholder chunk
Chunk::Chunk()
	:globalCoords(Vector2D(999, 999))
{
	pixels = new uint32_t[GlobalVariables::chunkSize * GlobalVariables::chunkSize];
	texture = nullptr;
	linesTexture = nullptr;
	for (int i = 0; i < GlobalVariables::chunkSize; i++) {
		for (int j = 0; j < GlobalVariables::chunkSize; j++) {
			vec[i][j] = nullptr;
		}
	}
}

Chunk::~Chunk() {
	for (auto& row : vec) {
		for (Pixel* pix : row) {
			delete pix;
		}
	}

	if (texture) {
		SDL_DestroyTexture(texture);
	}
	delete[] pixels;
}

// Creates empty square texture to cover entire chunk
void Chunk::CreateBaseTextures(SDL_Renderer* renderer) {
	texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, GlobalVariables::chunkSize, GlobalVariables::chunkSize);
	if (linesTexture == nullptr) {
		linesTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, GlobalVariables::chunkSize, GlobalVariables::chunkSize);
	}
}

const Vector2D<int>& Chunk::getGlobalCoords() {
	return globalCoords;
}

// Fill in chunk texture based on the current pixel blocks filling this chunk
void Chunk::generateChunkTexture(const SDL_Rect& playerRect) {
	if (texture == nullptr) {
		CreateBaseTextures(Rendering::getRenderer());
	}
	resetPixels(0xFF000000);
	firstRender = false;
	for (int row = 0; row < GlobalVariables::chunkSize; ++row)
	{
		for (int col = 0; col < GlobalVariables::chunkSize; ++col)
		{
			const uint32_t color = (vec[row][col] != nullptr) ? vec[row][col]->type->color : 0xFF000000;
			pixels[row * GlobalVariables::chunkSize + col] = color;

			if (vec[row][col] == nullptr)
				continue;
			vec[row][col]->setProcessed(false);
		}
	}
}

// Debug render to show updating region between frames
void Chunk::RenderDirtyRectToTexture(const SDL_Rect& playerRect) {
	SDL_UpdateTexture(texture, NULL, pixels, GlobalVariables::chunkSize * sizeof(uint32_t));

	if (dirtyRec.getIsDirty()) {
		SDL_Renderer* renderer = Rendering::getRenderer();
		SDL_Texture* originalTarget = SDL_GetRenderTarget(renderer);
		SDL_SetRenderTarget(renderer, texture);
		SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
		SDL_Rect debugRect = {
			dirtyRec.getMinX(),
			dirtyRec.getMinY(),
			dirtyRec.getMaxX() - dirtyRec.getMinX(),
			dirtyRec.getMaxY() - dirtyRec.getMinY()
		};
		SDL_RenderDrawRect(renderer, &debugRect);

		SDL_SetRenderTarget(renderer, originalTarget);
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	}
}

// Helper function to reset texture
void Chunk::resetPixels(const uint32_t& blackColor) {
	std::fill(pixels, pixels + (GlobalVariables::chunkSize * GlobalVariables::chunkSize), blackColor);
}

void Chunk::SDLRenderFunctions(const SDL_Rect& playerRect) {
	Rendering::drawChunks(texture, linesTexture, globalCoords, playerRect);
}

// Debug render function to show output of terrain simplification
void Chunk::createLinesTexture(std::stack<std::pair<Vector2D<float>, Vector2D<float>>> _lines, SDL_Renderer* renderer) {
	lines = _lines;
	if (linesTexture == nullptr) {
		CreateBaseTextures(renderer);
	}

	SDL_SetRenderTarget(renderer, linesTexture);
	SDL_RenderClear(renderer);
	Uint8 r{}, g{}, b{}, a{};
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	while (!lines.empty()) {
		std::pair<Vector2D<float>, Vector2D<float>> line = lines.top();
		SDL_RenderDrawLineF(renderer,
							line.first.x,
							line.first.y,
							line.second.x,
							line.second.y);
		lines.pop();
	}
	SDL_RenderPresent(renderer);

	SDL_SetRenderTarget(renderer, NULL);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, a);
}
Uint8 getRandomColorComponent(std::mt19937& gen) {
	std::uniform_int_distribution<> distrib(0, 255);
	return (Uint8)distrib(gen);
}

unsigned seed = std::chrono::steady_clock::now().time_since_epoch().count();
std::mt19937 gen(seed);
Uint8 rand_r = getRandomColorComponent(gen);
Uint8 rand_g = getRandomColorComponent(gen);
Uint8 rand_b = getRandomColorComponent(gen);
using Polyline = std::vector<Vector2D<float>>;

void Chunk::drawSimplifiedPolygonsTexture()
{
	SDL_Renderer* renderer = Rendering::getRenderer();
	if (linesTexture == nullptr)
	{
		CreateBaseTextures(renderer);
		SDL_SetTextureBlendMode(linesTexture, SDL_BLENDMODE_BLEND);
	}
	SDL_Texture* previousTarget = SDL_GetRenderTarget(renderer);
	SDL_SetRenderTarget(renderer, linesTexture);

	// Clear previous frame
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
	SDL_RenderClear(renderer);
	SDL_SetRenderDrawColor(renderer, 255, 255, 0, 40);
	for (size_t i = 0; i + 2 < tris.size(); i += 3)
	{
		const Vector2d& a = tris[i];
		const Vector2d& b = tris[i + 1];
		const Vector2d& c = tris[i + 2];
		SDL_RenderDrawLineF(
			renderer,
			a.GetX(),
			a.GetY(),
			b.GetX(),
			b.GetY()
		);

		SDL_RenderDrawLineF(
			renderer,
			b.GetX(),
			b.GetY(),
			c.GetX(),
			c.GetY()
		);

		SDL_RenderDrawLineF(
			renderer,
			c.GetX(),
			c.GetY(),
			a.GetX(),
			a.GetY()
		);
	}

	SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
	for (size_t i = 0; i + 2 < tris.size(); i += 3)
	{
		const Vector2d& a = tris[i];
		const Vector2d& b = tris[i + 1];
		const Vector2d& c = tris[i + 2];
		SDL_RenderDrawLineF(
			renderer,
			a.GetX(),
			a.GetY(),
			b.GetX(),
			b.GetY()
		);

		SDL_RenderDrawLineF(
			renderer,
			b.GetX(),
			b.GetY(),
			c.GetX(),
			c.GetY()
		);

		SDL_RenderDrawLineF(
			renderer,
			c.GetX(),
			c.GetY(),
			a.GetX(),
			a.GetY()
		);
	}
	SDL_SetRenderTarget(renderer, previousTarget);
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
}
int Chunk::size() {
	return GlobalVariables::chunkSize;
}

/* Regernerate chunk rigid body to interact with Box2D objects
* Should only be called when chunk content has been updated
*/
void Chunk::updateb2ChunkRb()
{
	if (!dirtyRec.getIsDirty())
		return;

	// Remove previous collision geometry
	if (b2Body_IsValid(chunkBodyId))
	{
		b2DestroyBody(chunkBodyId);
	}

	tris.clear();

	auto segments = MarchingSquares::run(*this);

	if (segments.empty())
	{
		dirtyRec.reset();
		return;
	}

	std::unordered_map<Vector2D<float>, std::vector<Vector2D<float>>> adjacency;
	adjacency.reserve(segments.size());

	for (const auto& segment : segments)
	{
		adjacency[segment.first].push_back(segment.second);
		adjacency[segment.second].push_back(segment.first);
	}

	auto connectedGroups = Douglas::SegmentingLines(adjacency);

	for (const auto& group : connectedGroups)
	{
		if (group.size() < 3)
			continue;

		auto simplified = Douglas::DouglasPeucker(group, 1.2f);
		if (simplified.size() < 3)
			continue;
		if (simplified.front() != simplified.back())
		{
			simplified.push_back(simplified.front());
		}

		Vector2dVector polygon;
		polygon.reserve(simplified.size());
		for (const auto& point : simplified)
		{
			polygon.emplace_back(point.x, point.y);
		}

		Triangulate::Process(polygon, tris);
	}

	if (tris.empty())
	{
		dirtyRec.reset();
		return;
	}

	// Create new Box2D body
	b2BodyDef bodyDef = b2DefaultBodyDef();

	bodyDef.position =
	{
		static_cast<float>(globalCoords.x * GlobalVariables::chunkSize),
		static_cast<float>(globalCoords.y * GlobalVariables::chunkSize)
	};

	chunkBodyId =
		b2CreateBody(
			WorldManager::GetInstance().GetWorldId(),
			&bodyDef
		);

	b2ShapeDef shapeDef = b2DefaultShapeDef();

	for (size_t i = 0; i + 2 < tris.size(); i += 3)
	{
		b2Vec2 points[3]
		{
			{tris[i].GetX(),     tris[i].GetY()},
			{tris[i + 1].GetX(),   tris[i + 1].GetY()},
			{tris[i + 2].GetX(),   tris[i + 2].GetY()}
		};

		b2Hull hull = b2ComputeHull(points, 3);

		if (hull.count < 3)
			continue;

		b2Polygon polygon =
			b2MakePolygon(&hull, 0.05f);

		b2CreatePolygonShape(
			chunkBodyId,
			&shapeDef,
			&polygon
		);
	}

	drawSimplifiedPolygonsTexture();
	dirtyRec.reset();
}

Pixel** Chunk::operator[](int x) {
	return vec[x];
}
chunkBoundingBox& Chunk::getDirtyRect() {
	return dirtyRec;
};
SDL_Texture* Chunk::getTexture() {
	return texture;
};
uint32_t* Chunk::getPixels() {
	return pixels;
};
#include "Chunk.hpp"
#include "WorldGeneration.hpp"
#include "../../Elements/BaseElements/Pixel.hpp"
#include "../../Utility/GlobalVariables.hpp"
#include <random>
#include <chrono>
#include <box2d/types.h>
#include <box2d/box2d.h>
#include <set>
#include "../../../../WorldManager.hpp"
#include "../../Algorithm/MarchingSquares.hpp"
#include "../../Algorithm/Douglas.hpp"
#include "../Rendering.hpp"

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

// Generates b2 Rigid body to interact with b2 objects, and displays its debug render
void Chunk::drawSimplifiedPolygonsTexture() {


	SDL_Renderer* renderer = Rendering::getRenderer();
	if (linesTexture == nullptr) {
		CreateBaseTextures(renderer);
		SDL_SetTextureBlendMode(linesTexture, SDL_BLENDMODE_BLEND);
	}


	SDL_Texture* originalTarget = SDL_GetRenderTarget(renderer);
	Uint8 r{}, g{}, b{}, a{};
	SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);

	SDL_SetRenderTarget(renderer, linesTexture);


	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 5);
	b2BodyDef groundBodyDef = b2DefaultBodyDef();
	groundBodyDef.position = { (float)globalCoords.x * GlobalVariables::chunkSize , (float)globalCoords.y * GlobalVariables::chunkSize };
	if (!b2Body_IsValid(chunkBodyId)) {
		chunkBodyId = b2CreateBody(WorldManager::GetInstance().GetWorldId(), &groundBodyDef);
		SDL_RenderClear(renderer);
	}
	for (size_t i = 0; i < tris.size(); i += 3) {
		if (i + 2 >= tris.size()) break;
		const Vector2d& pA = tris[i];
		const Vector2d& pB = tris[i + 1];
		const Vector2d& pC = tris[i + 2];

		//SDL_RenderDrawLineF(renderer, pA.GetX(), pA.GetY(), pB.GetX(), pB.GetY());
		//SDL_RenderDrawLineF(renderer, pB.GetX(), pB.GetY(), pC.GetX(), pC.GetY());
		//SDL_RenderDrawLineF(renderer, pC.GetX(), pC.GetY(), pA.GetX(), pA.GetY());
	}

	for (size_t i = 0; i + 2 < tris.size(); i += 3) {
		const Vector2d& pA = tris[i];
		const Vector2d& pB = tris[i + 1];
		const Vector2d& pC = tris[i + 2];
		b2Vec2 points[3] = {
			b2Vec2({pA.GetX(), pA.GetY()}),
			b2Vec2({pB.GetX(), pB.GetY()}),
			b2Vec2({pC.GetX(), pC.GetY()})
		};
		b2Hull hull = b2ComputeHull(points, 3);
		b2Polygon roundedTriangle = b2MakePolygon(&hull, 0.04f);
		b2ShapeDef groundShapeDef = b2DefaultShapeDef();

		b2CreatePolygonShape(chunkBodyId, &groundShapeDef, &roundedTriangle);
	}
	SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

	SDL_SetRenderTarget(renderer, originalTarget);
	SDL_SetRenderDrawColor(renderer, r, g, b, a);
}
int Chunk::size() {
	return GlobalVariables::chunkSize;
}

/* Regernerate chunk rigid body to interact with Box2D objects
* Should only be called when chunk content has been updated
*/
void Chunk::updateb2ChunkRb() {
	if (!dirtyRec.getIsDirty()) return;
	if (b2Body_IsValid(chunkBodyId)) {
		b2DestroyBody(chunkBodyId);
	}
	tris.clear();
	const Vector2D<int> currentCoords = globalCoords;
	std::vector<std::pair<Vector2D<float>, Vector2D<float>>> segments = MarchingSquares::run(*this);
	std::unordered_map<Vector2D<float>, std::vector<Vector2D<float>>> adjacency;
	for (auto& [p1, p2] : segments) {
		adjacency[p1].push_back(p2);
		adjacency[p2].push_back(p1);
	}

	auto connectedLineGroups = Douglas::SegmentingLines(adjacency);
	for (const auto& group : connectedLineGroups) {
		if (group.size() < 3) continue;
		std::vector<Vector2D<float>> simplified = Douglas::DouglasPeucker(group, 1.2f);
		if (group.front() == group.back() && simplified.front() != simplified.back()) {
			simplified.push_back(simplified.front());
		}
		if (simplified.size() < 3) continue;
		Vector2dVector a;
		for (const auto& val : simplified) {
			a.push_back(Vector2d(val.x, val.y));
		}
		Triangulate::Process(a, tris);
	}
	drawSimplifiedPolygonsTexture();
}


Pixel** Chunk::operator[](int x) { return vec[x]; }
chunkBoundingBox& Chunk::getDirtyRect() { return dirtyRec; };
SDL_Texture* Chunk::getTexture() { return texture; };
uint32_t* Chunk::getPixels() { return pixels; };


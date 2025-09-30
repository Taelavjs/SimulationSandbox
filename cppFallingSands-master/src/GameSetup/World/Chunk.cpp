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
void Chunk::CreateBaseTextures(SDL_Renderer* renderer) {
	texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, GlobalVariables::chunkSize, GlobalVariables::chunkSize);
	if (linesTexture == nullptr) {
		linesTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, GlobalVariables::chunkSize, GlobalVariables::chunkSize);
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
const Vector2D<int>& Chunk::getGlobalCoords() {
	return globalCoords;
}

// Render functions
void Chunk::render(SDL_Renderer* renderer, const SDL_Rect& playerRect) {


	if (texture == nullptr) {
		CreateBaseTextures(renderer);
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

void Chunk::RenderDirtyRectToTexture(const SDL_Rect& playerRect) {
	const uint32_t greenColor = 0xFF00FF00;
	chunkBoundingBox& dirtyRect = getDirtyRect();
	const int& minX = dirtyRect.getMinX();
	const int& minY = dirtyRect.getMinY();
	const int& maxX = dirtyRect.getMaxX();
	const int& maxY = dirtyRect.getMaxY();

	if (dirtyRec.getIsDirty()) {
		for (int x = minX; x < maxX; ++x) {
			if (minY >= 0 && minY < GlobalVariables::chunkSize) {
				pixels[minY * GlobalVariables::chunkSize + x] = greenColor;
			}
			if (maxY >= 0 && maxY < GlobalVariables::chunkSize) {
				pixels[maxY * GlobalVariables::chunkSize + x] = greenColor;
			}
		}
		for (int y = minY; y < maxY; ++y) {
			if (minX >= 0 && minX < GlobalVariables::chunkSize) {
				pixels[y * GlobalVariables::chunkSize + minX] = greenColor;
			}
			if (maxX >= 0 && maxX < GlobalVariables::chunkSize) {
				pixels[y * GlobalVariables::chunkSize + maxX] = greenColor;
			}
		}
	}
	SDL_UpdateTexture(texture, NULL, pixels, GlobalVariables::chunkSize * sizeof(uint32_t));
}

void Chunk::UpdateChunkRenderLocation(const SDL_Rect& playerRect) {
	const int globalOffputX = globalCoords.x * GlobalVariables::chunkSize;
	const int globalOffputY = globalCoords.y * GlobalVariables::chunkSize;
	dstRect = {
		((GlobalVariables::chunkSize / GlobalVariables::worldChunkWidth)) + globalOffputX,
		((GlobalVariables::chunkSize / GlobalVariables::worldChunkWidth)) + globalOffputY,
		GlobalVariables::chunkSize,
		GlobalVariables::chunkSize
	};

	dstRect.x -= (playerRect.x + playerRect.w / 2) - ((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2);
	dstRect.y -= (playerRect.y + playerRect.h / 2) - ((GlobalVariables::chunkSize * GlobalVariables::worldChunkWidth) / 2);
}

void Chunk::resetPixels(const uint32_t& blackColor) {
	std::fill(pixels, pixels + (GlobalVariables::chunkSize * GlobalVariables::chunkSize), blackColor);
}


void Chunk::SDLRenderFunctions(SDL_Renderer* renderer, const SDL_Rect& playerRect) {
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
	SDL_SetTextureBlendMode(linesTexture, SDL_BLENDMODE_BLEND);
	SDL_RenderCopy(renderer, texture, NULL, &dstRect);
	SDL_RenderCopy(renderer, linesTexture, NULL, &dstRect);

}

void Chunk::createLinesTexture(std::stack<std::pair<Vector2D<float>, Vector2D<float>>> _lines, SDL_Renderer* renderer) {
	lines = _lines;
	if (linesTexture == nullptr) {
		CreateBaseTextures(renderer);
	}

	SDL_SetRenderTarget(renderer, linesTexture);
	SDL_RenderClear(renderer);
	Uint8 r{}, g{}, b{}, a{};
	SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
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
	SDL_SetRenderDrawColor(renderer, r, g, b, a);

}
Uint8 getRandomColorComponent(std::mt19937& gen) {
	std::uniform_int_distribution<> distrib(0, 255);
	return (Uint8)distrib(gen);
}
using Polyline = std::vector<Vector2D<float>>;
void Chunk::drawSimplifiedPolygonsTexture(const std::vector<Polyline>& simplified_polygons, Vector2dVector tris, SDL_Renderer* renderer) {
	if (linesTexture == nullptr) {
		CreateBaseTextures(renderer);
		SDL_SetTextureBlendMode(linesTexture, SDL_BLENDMODE_BLEND);
	}

	unsigned seed = std::chrono::steady_clock::now().time_since_epoch().count();
	std::mt19937 gen(seed);
	SDL_Texture* originalTarget = SDL_GetRenderTarget(renderer);
	Uint8 r{}, g{}, b{}, a{};
	SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);

	SDL_SetRenderTarget(renderer, linesTexture);
	for (const auto& polyline : simplified_polygons) {
		if (polyline.size() < 2) continue;
		Uint8 rand_r = getRandomColorComponent(gen);
		Uint8 rand_g = getRandomColorComponent(gen);
		Uint8 rand_b = getRandomColorComponent(gen);

		SDL_SetRenderDrawColor(renderer, rand_r, rand_g, rand_b, 255);
		for (size_t i = 0; i < polyline.size(); ++i) {
			const Vector2D<float>& p1 = polyline[i];

			size_t next_index = (i + 1) % polyline.size();
			const Vector2D<float>& p2 = polyline[next_index];

			SDL_RenderDrawLineF(renderer,
				p1.x, p1.y,
				p2.x, p2.y
			);

			if (next_index == 0) {
				break;
			}
		}
	}
	Uint8 rand_r = getRandomColorComponent(gen);
	Uint8 rand_g = getRandomColorComponent(gen);
	Uint8 rand_b = getRandomColorComponent(gen);
	SDL_SetRenderDrawColor(renderer, rand_r, rand_g, rand_b, 128);
	b2BodyDef groundBodyDef = b2DefaultBodyDef();
	groundBodyDef.position = { (float)globalCoords.x * GlobalVariables::chunkSize , (float)globalCoords.y * GlobalVariables::chunkSize };
	b2BodyId groundId = b2CreateBody(WorldManager::GetInstance().GetWorldId(), &groundBodyDef);

	for (size_t i = 0; i < tris.size(); i += 3) {
		if (i + 2 >= tris.size()) break;
		const Vector2d& pA = tris[i];
		const Vector2d& pB = tris[i + 1];
		const Vector2d& pC = tris[i + 2];

		SDL_RenderDrawLineF(renderer, pA.GetX(), pA.GetY(), pB.GetX(), pB.GetY());
		SDL_RenderDrawLineF(renderer, pB.GetX(), pB.GetY(), pC.GetX(), pC.GetY());
		SDL_RenderDrawLineF(renderer, pC.GetX(), pC.GetY(), pA.GetX(), pA.GetY());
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
		b2Polygon roundedTriangle = b2MakePolygon(&hull, 0.0f);
		b2ShapeDef groundShapeDef = b2DefaultShapeDef();
		b2CreatePolygonShape(groundId, &groundShapeDef, &roundedTriangle);
	}
	SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

	SDL_SetRenderTarget(renderer, originalTarget);
	SDL_SetRenderDrawColor(renderer, r, g, b, a);
}
int Chunk::size() {
	return GlobalVariables::chunkSize;
}

void Chunk::updateb2ChunkRb() {
	std::vector<std::vector<Vector2D<float>>> simplifiedPolyLines;
	const Vector2D<int> currentCoords = globalCoords;
	std::stack<std::pair<Vector2D<float>, Vector2D<float>>> marchingSquaresResults = MarchingSquares::run(*this);
	std::vector<std::pair<Vector2D<float>, Vector2D<float>>> segments;
	while (!marchingSquaresResults.empty()) {
		segments.push_back(marchingSquaresResults.top());
		marchingSquaresResults.pop();
	}

	std::unordered_map<Vector2D<float>, std::vector<Vector2D<float>>> adjacency;
	for (auto& [p1, p2] : segments) {
		adjacency[p1].push_back(p2);
		adjacency[p2].push_back(p1);
	}

	auto connectedLineGroups = Douglas::SegmentingLines(adjacency);
	std::vector<std::vector<Vector2D<float>>> allSimplifiedPolylines;
	Vector2dVector a;
	Vector2dVector result;
	for (const auto& group : connectedLineGroups) {
		if (group.size() < 3) continue;
		std::vector<Vector2D<float>> simplified = Douglas::DouglasPeucker(group, 0.05f);
		if (group.front() == group.back() && simplified.front() != simplified.back()) {
			simplified.push_back(simplified.front());
		}
		if (simplified.size() < 3) continue;

		for (const auto& val : simplified) {
			a.push_back(Vector2d(val.x, val.y));
		}
		Triangulate::Process(a, result);
	}
	drawSimplifiedPolygonsTexture(simplifiedPolyLines, result, Rendering::getRenderer());
}


Pixel** Chunk::operator[](int x) { return vec[x]; }
chunkBoundingBox& Chunk::getDirtyRect() { return dirtyRec; };
SDL_Texture* Chunk::getTexture() { return texture; };
uint32_t* Chunk::getPixels() { return pixels; };


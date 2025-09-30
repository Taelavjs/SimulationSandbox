#include "TerrainGenerator.hpp"
#include "cppFallingSands-master/src/GameSetup/World/Chunk.hpp"
#include "./cppFallingSands-master/src/Elements/BaseElements/Pixel.hpp"
#include "./cppFallingSands-master/src/Elements/Napalm.hpp"
#include "./cppFallingSands-master/src/Elements/Oil.hpp"
#include "./cppFallingSands-master/src/Elements/Rock.hpp"
#include "./cppFallingSands-master/src/Elements/Sand.hpp"
#include "./cppFallingSands-master/src/Elements/Smoke.hpp"
#include "./cppFallingSands-master/src/Elements/Water.hpp"
#include "./cppFallingSands-master/src/Utility/GlobalVariables.hpp"
#include "./cppFallingSands-master/src/Algorithm/MarchingSquares.hpp"
#include <random>
#include "cppFallingSands-master/src/Algorithm/Douglas.hpp"

TerrainGenerator::TerrainGenerator(
	Sand* sand, Water* water, Rock* rock,
	Smoke* smoke, Napalm* napalm, Oil* oil) {
	this->sand = sand;
	this->water = water;
	this->rock = rock;
	this->smoke = smoke;
	this->napalm = napalm;
	this->oil = oil;
}
TerrainGenerator::~TerrainGenerator()
{
	delete sand;
	delete smoke;
	delete napalm;
	delete oil;
	delete rock;
	delete water;
}
void TerrainGenerator::pixelsToBlocks(std::vector<float> noise, Vector2D<int> worldQuad, Chunk& vec) {
	int noiseChunkWidth = GlobalVariables::chunkSize / GlobalVariables::noiseScalingFactor;
	int chunkStartX = worldQuad.x * noiseChunkWidth;
	int chunkStartY = worldQuad.y * noiseChunkWidth;
	const int NOISE_MAP_WIDTH = GlobalVariables::worldChunkWidth * noiseChunkWidth;
	for (int noiseRow = 0; noiseRow < noiseChunkWidth; ++noiseRow) {
		for (int noiseCol = 0; noiseCol < noiseChunkWidth; ++noiseCol) {

			int globalNoiseRow = chunkStartY + noiseRow; // R
			int globalNoiseCol = chunkStartX + noiseCol; // C

			const float pixValue = noise[
				globalNoiseRow * NOISE_MAP_WIDTH +
					globalNoiseCol
			];

			int blockRow = noiseRow * GlobalVariables::noiseScalingFactor;
			int blockCol = noiseCol * GlobalVariables::noiseScalingFactor;

			if (pixValue > -0.2f) {
				for (int c = 0; c < GlobalVariables::noiseScalingFactor; ++c) {
					for (int r = 0; r < GlobalVariables::noiseScalingFactor; ++r) {
						for (int c = 0; c < GlobalVariables::noiseScalingFactor; ++c) {
							vec[blockRow + r][blockCol + c] = rock->clone();
						}
					}
				}
			}
		}
	}
}
double getRandomDouble(double min, double max) {
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_real_distribution<> dis(min, max);
	return dis(gen);
}

void TerrainGenerator::generateCorridors(std::vector<float> noise, Vector2D<int> worldQuad, Chunk& vec)
{
	int chunkStartX = worldQuad.x * GlobalVariables::chunkSize;
	int chunkStartY = worldQuad.y * GlobalVariables::chunkSize;
	for (int row = 0; row < GlobalVariables::chunkSize; ++row)
	{
		for (int col = 0; col < GlobalVariables::chunkSize; ++col)
		{
			if (chunkStartY < 15) {
				vec[row][col] = nullptr;
				continue;
			}

			if (vec[row][col] != nullptr) {
				continue;
			}
			double rng = getRandomDouble(0, 1);
			if (rng < 0.2 / 2) {
				vec[row][col] = water->clone();
			}
			else if (rng < 0.4 / 2)
			{
				vec[row][col] = sand->clone();
			}
			else if (rng < 0.6 / 2) {
				vec[row][col] = oil->clone();
			}
			else if (rng < 0.8 / 2) {
				vec[row][col] = napalm->clone();
			}
		}
	}
}

void TerrainGenerator::generateBlock(SDL_Renderer* renderer, std::unordered_map<Vector2D<int>, Chunk>& worldVecStore) {
	for (int i = 0; i < GlobalVariables::worldChunkWidth; i++) {
		for (int j = 0; j < GlobalVariables::worldChunkWidth; j++) {
			Pixel* vec[GlobalVariables::chunkSize][GlobalVariables::chunkSize] = { nullptr };

			worldVecStore.emplace(std::piecewise_construct,
				std::forward_as_tuple(i, j),
				std::forward_as_tuple(Vector2D(i, j)));
		}
	}

	std::vector<float> terrainMap = ProceduralTerrainGen::createTerrain(GlobalVariables::chunkSize / GlobalVariables::noiseScalingFactor * GlobalVariables::worldChunkWidth, GlobalVariables::worldChunkWidth / GlobalVariables::noiseScalingFactor * GlobalVariables::chunkSize);
	std::vector<float> noiseMap = ProceduralTerrainGen::createNoise(GlobalVariables::chunkSize / GlobalVariables::noiseScalingFactor * GlobalVariables::worldChunkWidth, GlobalVariables::worldChunkWidth / GlobalVariables::noiseScalingFactor * GlobalVariables::chunkSize);

	for (auto& mapEntry : worldVecStore) {
		std::vector<std::vector<Vector2D<float>>> simplifiedPolyLines;
		Chunk& currentChunk = mapEntry.second;
		pixelsToBlocks(noiseMap, mapEntry.first, currentChunk);
		generateCorridors(terrainMap, mapEntry.first, currentChunk);

		const Vector2D<int> currentCoords = mapEntry.first;
		std::stack<std::pair<Vector2D<float>, Vector2D<float>>> marchingSquaresResults = MarchingSquares::run(currentChunk);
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
		currentChunk.drawSimplifiedPolygonsTexture(simplifiedPolyLines, result, renderer);
	}
}



Pixel* TerrainGenerator::getSmokePtr() { return smoke->clone(); };
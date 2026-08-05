#include "./cppFallingSands-master/src/Algorithm/MarchingSquares.hpp"
#include "./cppFallingSands-master/src/Elements/BaseElements/Pixel.hpp"
#include "./cppFallingSands-master/src/Elements/Napalm.hpp"
#include "./cppFallingSands-master/src/Elements/Oil.hpp"
#include "./cppFallingSands-master/src/Elements/Rock.hpp"
#include "./cppFallingSands-master/src/Elements/Sand.hpp"
#include "./cppFallingSands-master/src/Elements/Smoke.hpp"
#include "./cppFallingSands-master/src/Elements/Water.hpp"
#include "./cppFallingSands-master/src/Utility/GlobalVariables.hpp"
#include "cppFallingSands-master/src/Algorithm/Douglas.hpp"
#include "cppFallingSands-master/src/GameSetup/World/Chunk.hpp"
#include "cppFallingSands-master/src/GameSetup/World/WorldGeneration.hpp"
#include "cppFallingSands-master/src/Utility/Velocity.hpp"
#include "TerrainGenerator.hpp"
#include <random>

TerrainGenerator::TerrainGenerator(
	Sand* sand, Water* water, Rock* rock,
	Smoke* smoke, Napalm* napalm, Oil* oil) {
	this->sand = sand;
	this->water = water;
	this->rock = rock;
	this->smoke = smoke;
	this->napalm = napalm;
	this->oil = oil;
	std::cout << "TerrainGenerator constructed\n";

	liveChunks = std::vector<std::vector<int>>(
		GlobalVariables::worldChunkWidth,
		std::vector<int>(GlobalVariables::worldChunkWidth, 0)
	);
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
	static std::mt19937 gen(std::random_device{}());
	static std::uniform_real_distribution<> dis(min, max);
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

std::vector<float> TerrainGenerator::generateTerrainMap() {
	return ProceduralTerrainGen::createTerrain(GlobalVariables::chunkSize / GlobalVariables::noiseScalingFactor * GlobalVariables::worldChunkWidth, GlobalVariables::worldChunkWidth / GlobalVariables::noiseScalingFactor * GlobalVariables::chunkSize);
}

std::vector<float> TerrainGenerator::generateNoiseMap() {
	return ProceduralTerrainGen::createNoise(GlobalVariables::chunkSize / GlobalVariables::noiseScalingFactor * GlobalVariables::worldChunkWidth, GlobalVariables::worldChunkWidth / GlobalVariables::noiseScalingFactor * GlobalVariables::chunkSize);
}

void TerrainGenerator::GenerateChunkFromNoise(std::vector<float> terrainMap, std::vector<float> noiseMap, Chunk& emptyChunk, Vector2D<int> coord) {
	std::vector<std::vector<Vector2D<float>>> simplifiedPolyLines;
	Chunk& currentChunk = emptyChunk;
	pixelsToBlocks(noiseMap, coord, currentChunk);
	currentChunk.updateb2ChunkRb();
}

Pixel* TerrainGenerator::getSmokePtr() { return smoke->clone(); };


Chunk& TerrainGenerator::createChunk(const Vector2D<int>& coord, std::unordered_map<Vector2D<int>, Chunk>& worldVecStore)
{
	auto [it, inserted] = worldVecStore.emplace(
		std::piecewise_construct,
		std::forward_as_tuple(coord),
		std::forward_as_tuple(coord)
	);
	// worldVecStore.emplace(coord, Chunk(coord));

	return it->second;
}

/*
0 = DEAD UNGENERATED CHUNK
1 = DEAD GENERATED CHUNK
2 = LIVE GENERATED CHUNK
*/

void TerrainGenerator::instantiateChunks(const Vector2D<int>& curChunk, WorldGeneration& worldGeneration, std::vector<float> terrainMapWorld, std::vector<float> noiseMapWorld) {
	// Generate 0,0 chunk at start
	for (int y = curChunk.y - GlobalVariables::playerLiveChunkRadius; y < curChunk.y + GlobalVariables::playerLiveChunkRadius; ++y)
	{
		if (y < 0) continue;
		if (y >= GlobalVariables::worldChunkWidth) continue;
		for (int x = curChunk.x - GlobalVariables::playerLiveChunkRadius; x < curChunk.x + GlobalVariables::playerLiveChunkRadius; ++x)
		{
			if (x < 0) continue;
			if (x >= GlobalVariables::worldChunkWidth) continue;
			if (x == 5 && y == 0)
			{
				std::cout << "Chunk (5,0) state = " << liveChunks[0][5] << '\n';
			}
			switch (liveChunks[y][x])
			{
			case 0:
			{
				Chunk& chunk = createChunk({ x,y }, worldGeneration.getVecStore());

				GenerateChunkFromNoise(
					terrainMapWorld,
					noiseMapWorld,
					chunk,
					{ x,y }
				);

				liveChunks[y][x] = 2;
				break;
			}

			case 1:
				// Already generated, just make it live again.
				liveChunks[y][x] = 2;
				break;

			case 2:
				// Already live.
				break;
			}
		}
	}
	std::cout << "============================ " << '\n';

	//std::cout << "\nLive Chunk Grid:\n";

	//for (size_t y = 0; y < liveChunks.size(); ++y)
	//{
	//	for (size_t x = 0; x < liveChunks[y].size(); ++x)
	//	{
	//		std::cout << static_cast<int>(liveChunks[y][x]) << ' ';
	//	}

	//	std::cout << '\n';
	//}

	//std::cout << std::endl;
}

bool TerrainGenerator::isLiveChunk(int x, int y) {
	return liveChunks[y][x] == 2;
}

void TerrainGenerator::markChunksLive(const Vector2D<int>& curChunk, const Vector2D<int>& previousChunk)
{
	for (auto& row : liveChunks)
	{
		for (auto& val : row)
		{
			if (val == 2)
				val = 1;
		}
	}

	// Activate/generate-needed area
	for (int x = curChunk.x - GlobalVariables::playerLiveChunkRadius;
		x <= curChunk.x + GlobalVariables::playerLiveChunkRadius;
		x++)
	{
		for (int y = curChunk.y - GlobalVariables::playerLiveChunkRadius;
			y <= curChunk.y + GlobalVariables::playerLiveChunkRadius;
			y++)
		{
			if (x < 0 || y < 0 ||
				x >= GlobalVariables::worldChunkWidth ||
				y >= GlobalVariables::worldChunkWidth)
				continue;

			if (liveChunks[y][x] == 1)
			{
				// Existing chunk, just reactivate
				liveChunks[y][x] = 2;
			}
			else if (liveChunks[y][x] == 0)
			{
				// Leave it for instantiateChunks()
				continue;
			}
		}
	}

}
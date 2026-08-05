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

void TerrainGenerator::GenerateChunkFromNoise(
	const std::vector<float>& terrainMap,
	const std::vector<float>& noiseMap,
	Chunk& emptyChunk,
	const Vector2D<int>& coord) {
	std::vector<std::vector<Vector2D<float>>> simplifiedPolyLines;
	Chunk& currentChunk = emptyChunk;
	pixelsToBlocks(noiseMap, coord, currentChunk);
	//currentChunk.updateb2ChunkRb();
}

Pixel* TerrainGenerator::getSmokePtr() {
	return smoke->clone();
};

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

void TerrainGenerator::instantiateChunks(
	const Vector2D<int>& curChunk,
	WorldGeneration& worldGeneration,
	const std::vector<float>& terrainMapWorld,
	const std::vector<float>& noiseMapWorld)
{
	for (int y = curChunk.y - GlobalVariables::playerLiveChunkRadius;
		 y <= curChunk.y + GlobalVariables::playerLiveChunkRadius;
		 y++)
	{
		for (int x = curChunk.x - GlobalVariables::playerLiveChunkRadius;
			 x <= curChunk.x + GlobalVariables::playerLiveChunkRadius;
			 x++)
		{
			if (x < 0 || y < 0 ||
				x >= GlobalVariables::worldChunkWidth ||
				y >= GlobalVariables::worldChunkWidth)
				continue;

			Vector2D<int> pos{ x,y };

			if (!generatedChunks.contains(pos))
			{
				generateChunk(
					pos,
					worldGeneration,
					terrainMapWorld,
					noiseMapWorld
				);
			}
			else
			{
				activeChunks.insert(pos);
			}
		}
	}
}

bool TerrainGenerator::isLiveChunk(int x, int y)
{
	return activeChunks.contains({ x,y });
}

void TerrainGenerator::markChunksLive(
	const Vector2D<int>& curChunk,
	const Vector2D<int>& previousChunk)
{
	// Remove previous active chunks

	for (int x = previousChunk.x - GlobalVariables::playerLiveChunkRadius;
		 x <= previousChunk.x + GlobalVariables::playerLiveChunkRadius;
		 x++)
	{
		for (int y = previousChunk.y - GlobalVariables::playerLiveChunkRadius;
			 y <= previousChunk.y + GlobalVariables::playerLiveChunkRadius;
			 y++)
		{
			activeChunks.erase({ x,y });
		}
	}

	// Add new active chunks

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

			Vector2D<int> pos{ x,y };

			if (generatedChunks.contains(pos))
			{
				activeChunks.insert(pos);
			}
		}
	}
}

void TerrainGenerator::generateChunk(
	const Vector2D<int>& coord,
	WorldGeneration& worldGeneration,
	const std::vector<float>& terrainMapWorld,
	const std::vector<float>& noiseMapWorld)
{
	Chunk& chunk = createChunk(
		coord,
		worldGeneration.getVecStore()
	);

	GenerateChunkFromNoise(
		terrainMapWorld,
		noiseMapWorld,
		chunk,
		coord
	);

	generatedChunks.insert(coord);
	activeChunks.insert(coord);
}
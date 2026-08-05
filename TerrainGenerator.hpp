#include <vector>
#include <SDL_render.h>
#include <unordered_map>
#include "./cppFallingSands-master/src/Utility/Velocity.hpp"
#include <unordered_set>
#ifndef TERRAINGENERATOR
#define TERRAINGENERATOR
class Chunk;
class Napalm;
class Oil;
class Smoke;
class Rock;
class Water;
class Sand;
class Pixel;
class Chunk;
class WorldGeneration;
class TerrainGenerator {
public:
	TerrainGenerator(
		Sand* sand, Water* water, Rock* rock,
		Smoke* smoke, Napalm* napalm, Oil* oil);
	~TerrainGenerator();
	std::vector<float> generateTerrainMap();
	std::vector<float> generateNoiseMap();
	void pixelsToBlocks(std::vector<float> noise, Vector2D<int> worldQuad, Chunk& chunk);
	void generateCorridors(std::vector<float> noise, Vector2D<int> worldQuad, Chunk& chunk);
	void GenerateChunkFromNoise(
		const std::vector<float>& terrainMap,
		const std::vector<float>& noiseMap,
		Chunk& emptyChunk,
		const Vector2D<int>& coord);
	Pixel* getSmokePtr();
	Chunk& createChunk(const Vector2D<int>& coord, std::unordered_map<Vector2D<int>, Chunk>& worldVecStore);
	void instantiateChunks(
		const Vector2D<int>& curChunk,
		WorldGeneration& worldGeneration,
		const std::vector<float>& terrainMapWorld,
		const std::vector<float>& noiseMapWorld);
	bool isLiveChunk(int x, int y);
	void markChunksLive(const Vector2D<int>& curChunk, const Vector2D<int>& previousChunk);
	void generateChunk(
		const Vector2D<int>& coord,
		WorldGeneration& worldGeneration,
		const std::vector<float>& terrainMapWorld,
		const std::vector<float>& noiseMapWorld);

private:
	Sand* sand;
	Water* water;
	Rock* rock;
	Smoke* smoke;
	Oil* oil;
	Napalm* napalm;
	std::unordered_set<Vector2D<int>> generatedChunks;
	std::unordered_set<Vector2D<int>> activeChunks;
};

#endif
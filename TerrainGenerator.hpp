#include <vector>
#include <SDL_render.h>
#include <unordered_map>
#include "./cppFallingSands-master/src/Utility/Velocity.hpp"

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
class TerrainGenerator {
public:
	TerrainGenerator(
		Sand* sand, Water* water, Rock* rock,
		Smoke* smoke, Napalm* napalm, Oil* oil);
	~TerrainGenerator();
	void generateBlock(SDL_Renderer* renderer, std::unordered_map<Vector2D<int>, Chunk>& worldVecStore);
	void pixelsToBlocks(std::vector<float> noise, Vector2D<int> worldQuad, Chunk& chunk);
	void generateCorridors(std::vector<float> noise, Vector2D<int> worldQuad, Chunk& chunk);
	Pixel* getSmokePtr();
private:
	Sand* sand;
	Water* water;
	Rock* rock;
	Smoke* smoke;
	Oil* oil;
	Napalm* napalm;
};

#endif

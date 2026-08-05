#ifndef WORLDGENERATION
#define WORLDGENERATION
#include "../../Utility/ProceduralTerrainGen.hpp"
#include "../../Utility/Velocity.hpp"
#include <vector>
#include "Chunk.hpp"
#include <unordered_map>
#include "../../../../TerrainGenerator.hpp"
class Chunk;
class Napalm;
class Oil;
class Smoke;
class Rock;
class Water;
class Sand;
class Pixel;
class Chunk;
class WorldGeneration {
public:
	WorldGeneration();

	void cleanUp();
	Chunk& getLocalVec();
	Vector2D<float> getGlobalCoordinates(Vector2D<float> position);
	std::unordered_map<Vector2D<int>, Chunk>& getVecStore();
	Vector2D<int> getGlobalCoordinates(int chunkX, int chunkY, int localX, int localY, int chunkSizeX, int chunkSizeY);
	Chunk& getChunk(const Vector2D<int>& chunkGlobalCoord);
	void forceUpdatePixelFromGlobal(const Vector2D<int>& position);
	Pixel*& getPixelFromGlobal(const Vector2D<int>& position);
	void clearPixelProcessed();
	void swapTwoValues(Vector2D<int> pos1, Vector2D<int> pos2);
	void burntSmoke(const int row, const int col, Pixel* smokePtr);
	void updateNeighbors(const Vector2D<int>& globalPos, const Vector2D<int>& dir);
	Chunk& createChunk(const Vector2D<int>& coord);
	std::pair<Vector2D<int>, Vector2D<int>> getCoords(const Vector2D<int>& globalPos);
	void instantiateChunk();

private:
	std::unordered_map<Vector2D<int>, Chunk> worldVecStore;
	int width{ 0 };
	Chunk emptyChunk;
};

#endif /* WORLDGENERATION */

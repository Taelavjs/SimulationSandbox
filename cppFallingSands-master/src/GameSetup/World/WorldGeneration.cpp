#include "WorldGeneration.hpp"
#include "../../Elements/BaseElements/Pixel.hpp"
#include "../../Elements/Napalm.hpp"
#include "../../Elements/Oil.hpp"
#include "../../Elements/Rock.hpp"
#include "../../Elements/Sand.hpp"
#include "../../Elements/Smoke.hpp"
#include "../../Elements/Water.hpp"
#include "../../Utility/GlobalVariables.hpp"
#include "../../Algorithm/MarchingSquares.hpp"
#include "../../Algorithm/Douglas.hpp"
#include <map>
#include <iomanip> 
#include <iostream>
#include <math.h>   
#include <random>
#include <box2d/box2d.h>
#include "../../../../WorldManager.hpp"

WorldGeneration::WorldGeneration()
	: emptyChunk()
{


}



void WorldGeneration::cleanUp() {
}

void printVector(const std::vector<float>& vec) {
	std::cout << "Vector elements:\n";
	std::cout << std::fixed << std::setprecision(2);
	for (const auto& element : vec) {
		std::cout << element << " ";
	}
	std::cout << std::endl;
}



Chunk& WorldGeneration::getLocalVec() {
	return worldVecStore[Vector2D(0, 0)];
}

std::unordered_map<Vector2D<int>, Chunk>& WorldGeneration::getVecStore() {
	return worldVecStore;
}

Vector2D<float> WorldGeneration::getGlobalCoordinates(Vector2D<float> position) {
	return Vector2D<float>((position.x / GlobalVariables::chunkSize), (position.y / GlobalVariables::chunkSize));
}

Vector2D<int> WorldGeneration::getGlobalCoordinates(int chunkX, int chunkY, int localX, int localY, int chunkSizeX, int chunkSizeY) {
	return Vector2D(chunkX * GlobalVariables::chunkSize + localX, chunkY * GlobalVariables::chunkSize + localY);
}

Chunk& WorldGeneration::getChunk(Vector2D<float> chunkGlobalCoord) {
	Vector2D<int> floatToIntVec = Vector2D<int>((int)chunkGlobalCoord.x, (int)chunkGlobalCoord.y);
	if (!(floatToIntVec.x < GlobalVariables::worldChunkWidth && floatToIntVec.x >= 0 && floatToIntVec.y < GlobalVariables::worldChunkWidth && floatToIntVec.y >= 0)) {
		return emptyChunk;
	}
	return worldVecStore[floatToIntVec];
}


void WorldGeneration::forceUpdatePixelFromGlobal(const Vector2D<int>& position) {
	Vector2D<int> chunkCoord(0, 0);
	Vector2D<int> localCoord(0, 0);

	chunkCoord.x = position.x / GlobalVariables::chunkSize;
	chunkCoord.y = position.y / GlobalVariables::chunkSize;

	localCoord.x = (position.x % GlobalVariables::chunkSize + GlobalVariables::chunkSize) % GlobalVariables::chunkSize;
	localCoord.y = (position.y % GlobalVariables::chunkSize + GlobalVariables::chunkSize) % GlobalVariables::chunkSize;

	if (chunkCoord.x < GlobalVariables::worldChunkWidth && chunkCoord.x >= 0 && chunkCoord.y < GlobalVariables::worldChunkWidth && chunkCoord.y >= 0) {
		worldVecStore[chunkCoord].getDirtyRect().expand(localCoord.x, localCoord.y);
	}
}


Pixel*& WorldGeneration::getPixelFromGlobal(const Vector2D<int>& position) {
	Vector2D<int> chunkCoord(0, 0);
	Vector2D<int> localCoord(0, 0);

	chunkCoord.x = position.x / GlobalVariables::chunkSize;
	chunkCoord.y = position.y / GlobalVariables::chunkSize;

	localCoord.x = (position.x % GlobalVariables::chunkSize + GlobalVariables::chunkSize) % GlobalVariables::chunkSize;
	localCoord.y = (position.y % GlobalVariables::chunkSize + GlobalVariables::chunkSize) % GlobalVariables::chunkSize;

	if (chunkCoord.x < GlobalVariables::worldChunkWidth && chunkCoord.x >= 0 && chunkCoord.y < GlobalVariables::worldChunkWidth && chunkCoord.y >= 0) {
		return worldVecStore[chunkCoord][localCoord.y][localCoord.x];
	}
	static Pixel* nullpixel = nullptr;
	return nullpixel;
}

void WorldGeneration::clearPixelProcessed() {
	for (auto& mapEntry : worldVecStore) {

		Chunk& vec2D = mapEntry.second;
		Vector2D<int> globalCoords = mapEntry.first;

		for (int i = 0; i < GlobalVariables::chunkSize; i++) {
			for (int j = 0; j < GlobalVariables::chunkSize; j++) {
				Pixel*& pix = vec2D[i][j];
				if (pix != nullptr) {
					pix->setProcessed(false);
				}

			}
		}
	}
}
void WorldGeneration::updateNeighbors(const Vector2D<int>& globalPos, const Vector2D<int>& dir) {
	Vector2D<int> neighborPos = globalPos + dir;
	if (!(neighborPos.x >= 0 &&
		neighborPos.x < GlobalVariables::worldChunkWidth * GlobalVariables::chunkSize &&
		neighborPos.y >= 0 &&
		neighborPos.y < GlobalVariables::worldChunkWidth * GlobalVariables::chunkSize)) {
		return;
	}

	auto [neighborChunkCoord, neighborLocalCoord] = getCoords(neighborPos);
	if (!(neighborChunkCoord.x >= 0 &&
		neighborChunkCoord.x < GlobalVariables::worldChunkWidth &&
		neighborChunkCoord.y >= 0 &&
		neighborChunkCoord.y < GlobalVariables::worldChunkWidth)) {
		return;
	}

	worldVecStore[neighborChunkCoord].getDirtyRect().expand(neighborLocalCoord.x, neighborLocalCoord.y);
}

std::pair<Vector2D<int>, Vector2D<int>> WorldGeneration::getCoords(const Vector2D<int>& globalPos) {
	Vector2D<int> chunkCoord(
		std::floor(globalPos.x) / GlobalVariables::chunkSize,
		std::floor(globalPos.y) / GlobalVariables::chunkSize
	);
	Vector2D<int> localCoord(
		(globalPos.x % GlobalVariables::chunkSize + GlobalVariables::chunkSize) % GlobalVariables::chunkSize,
		(globalPos.y % GlobalVariables::chunkSize + GlobalVariables::chunkSize) % GlobalVariables::chunkSize
	);
	return std::make_pair(chunkCoord, localCoord);
};

void WorldGeneration::swapTwoValues(Vector2D<int> pos1, Vector2D<int> pos2) {
	auto [chunkCoord1, localCoord1] = getCoords(pos1);
	auto [chunkCoord2, localCoord2] = getCoords(pos2);
	if (!(chunkCoord1.x < GlobalVariables::worldChunkWidth && chunkCoord1.x >= 0 && chunkCoord1.y < GlobalVariables::worldChunkWidth && chunkCoord1.y >= 0)) {
		return;
	}
	if (!(chunkCoord2.x < GlobalVariables::worldChunkWidth && chunkCoord2.x >= 0 && chunkCoord2.y < GlobalVariables::worldChunkWidth && chunkCoord2.y >= 0)) {
		return;
	}
	Chunk& ch1 = worldVecStore[chunkCoord1];
	Chunk& ch2 = worldVecStore[chunkCoord2];

	ch1.getDirtyRect().expand(localCoord1.x, localCoord1.y);
	ch2.getDirtyRect().expand(localCoord2.x, localCoord2.y);

	if (ch1.size() == 0 || ch2.size() == 0) return;
	if (Pixel* px1 = ch1[localCoord1.y][localCoord1.x]) {
		px1->setProcessed(true);
	}
	if (Pixel* px2 = ch2[localCoord2.y][localCoord2.x]) {
		px2->setProcessed(true);
	}

	std::swap(ch1[localCoord1.y][localCoord1.x], ch2[localCoord2.y][localCoord2.x]);


	if ((localCoord1.x == 0 || localCoord1.x == GlobalVariables::chunkSize - 1 ||
		localCoord1.y == 0 || localCoord1.y == GlobalVariables::chunkSize - 1)) {
		if (localCoord1.x == 0)
			updateNeighbors(pos1, { -1, 0 });
		else if (localCoord1.x == GlobalVariables::chunkSize - 1)
			updateNeighbors(pos1, { 1, 0 });

		if (localCoord1.y == 0)
			updateNeighbors(pos1, { 0, -1 });
		else if (localCoord1.y == GlobalVariables::chunkSize - 1)
			updateNeighbors(pos1, { 0, 1 });
	}

	if (!(localCoord2.x == 0 || localCoord2.x == GlobalVariables::chunkSize - 1 ||
		localCoord2.y == 0 || localCoord2.y == GlobalVariables::chunkSize - 1)) return;

	if (localCoord2.x == 0)
		updateNeighbors(pos2, { -1, 0 });
	else if (localCoord2.x == GlobalVariables::chunkSize - 1)
		updateNeighbors(pos2, { 1, 0 });

	if (localCoord2.y == 0)
		updateNeighbors(pos2, { 0, -1 });
	else if (localCoord2.y == GlobalVariables::chunkSize - 1)
		updateNeighbors(pos2, { 0, 1 });
}

void WorldGeneration::burntSmoke(const int row, const int col, Pixel* smokePtr) {
	Pixel*& pixelRef = getPixelFromGlobal(Vector2D(col, row));
	delete pixelRef;
	pixelRef = smokePtr;
	pixelRef->setProcessed(true);
}
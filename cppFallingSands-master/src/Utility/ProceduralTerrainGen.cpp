#include "ProceduralTerrainGen.hpp"
#include <random>

std::vector<float> ProceduralTerrainGen::gatherNoiseData(FastNoiseLite& noise, int w, int h) {
	// Correct vector size for a w x h grid
	std::vector<float> noiseData(w * h);
	int index = 0;

	// Correct loop boundaries for a w x h grid
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			noiseData[index++] = noise.GetNoise((float)x, (float)y);
		}
	}
	return noiseData;
}

std::vector<float> ProceduralTerrainGen::createNoise(int w, int h) {
	FastNoiseLite noise;
	noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2S);
	noise.SetFrequency(0.014f); // Reduced frequency for more organic shapes

	std::random_device rd;
	std::mt19937 rng(rd());
	std::uniform_int_distribution<int> uni(0, 99999);
	auto random_integer = uni(rng);
	noise.SetSeed(random_integer);

	return gatherNoiseData(noise, w, h);
}

std::vector<float> ProceduralTerrainGen::createTerrain(int w, int h) {
	FastNoiseLite noise2;
	noise2.SetNoiseType(FastNoiseLite::NoiseType_Value);
	noise2.SetFrequency(0.05f);

	noise2.SetSeed(31231); // Kept hardcoded seed for consistent corridors
	noise2.SetFractalType(FastNoiseLite::FractalType_DomainWarpIndependent);
	noise2.SetFractalOctaves(3);
	noise2.SetFractalLacunarity(1.920f);
	noise2.SetFractalGain(2.180f);
	noise2.SetDomainWarpType(FastNoiseLite::DomainWarpType_OpenSimplex2);
	noise2.SetDomainWarpAmp(30.0f); // Increased amplitude for more significant warping

	return gatherNoiseData(noise2, w, h);
}

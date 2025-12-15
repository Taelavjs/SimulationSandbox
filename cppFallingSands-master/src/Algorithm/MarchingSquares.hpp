#include "../Elements/BaseElements/Pixel.hpp"
#include <vector>
#include "../Utility/Velocity.hpp" // Assuming this contains Vector2D

#ifndef MARCHING
#define MARCHING

struct MarchingSquares {
	static std::vector<std::pair<Vector2D<float>, Vector2D<float>>> runTexture(
		const std::vector<uint32_t>& pixels,
		int imageWidth
	) {
		std::vector<std::pair<Vector2D<float>, Vector2D<float>>> lines;

		if (imageWidth == 0) return lines;
		const int imageHeight = pixels.size() / imageWidth;
		auto get_state = [&](int row, int col) -> int {
			if (row < 0 || row >= imageHeight || col < 0 || col >= imageWidth) {
				return 0;
			}
			int index = row * imageWidth + col;
			if (index >= pixels.size()) {
				return 0; // Safety check
			}
			return (pixels[index] != 0x00000000) ? 1 : 0;
			};

		for (int i = 0; i < imageHeight; i++) { // i = row
			for (int j = 0; j < imageWidth; j++) { // j = col
				if (get_state(i, j) == 0) {
					continue;
				}
				if (get_state(i - 1, j) == 0) {
					lines.push_back({
						{ static_cast<float>(j),       static_cast<float>(i)     },
						{ static_cast<float>(j + 1),   static_cast<float>(i)     }
						});
				}
				if (get_state(i + 1, j) == 0) {
					lines.push_back({
						{ static_cast<float>(j),       static_cast<float>(i + 1) },
						{ static_cast<float>(j + 1),   static_cast<float>(i + 1) }
						});
				}
				if (get_state(i, j - 1) == 0) {
					lines.push_back({
						{ static_cast<float>(j),       static_cast<float>(i)     },
						{ static_cast<float>(j),       static_cast<float>(i + 1) }
						});
				}
				if (get_state(i, j + 1) == 0) {
					lines.push_back({
						{ static_cast<float>(j + 1),   static_cast<float>(i)     },
						{ static_cast<float>(j + 1),   static_cast<float>(i + 1) }
						});
				}
			}
		}
		return lines;
	}

	static std::vector<std::pair<Vector2D<float>, Vector2D<float>>> run(
		Chunk& chunk) {

		std::vector<std::pair<Vector2D<float>, Vector2D<float>>> lines;
		const int chunkSize = GlobalVariables::chunkSize;

		// Lambda to get the state of a pixel: 1 if solid (immoveable), 0 otherwise.
		// Crucially, it returns 0 for coordinates outside the chunk,
		// which correctly creates the outer boundary.
		auto get_state = [&](int row, int col) -> int {
			if (row < 0 || row >= chunkSize || col < 0 || col >= chunkSize) {
				return 0;
			}
			const Pixel* pixel = chunk[row][col];
			return (pixel && !pixel->type->isMoveable) ? 1 : 0;
			};

		// Iterate over every pixel in the chunk to check its state.
		for (int i = 0; i < chunkSize; i++) {
			for (int j = 0; j < chunkSize; j++) {
				// If the current pixel is empty, it can't contribute an edge.
				if (get_state(i, j) == 0) {
					continue;
				}

				// The current pixel is solid. Check its neighbors.
				// If a neighbor is empty, draw the edge between them.

				// Check neighbor above
				if (get_state(i - 1, j) == 0) {
					// Add top edge
					lines.push_back({
						{ static_cast<float>(j),     static_cast<float>(i) },
						{ static_cast<float>(j + 1), static_cast<float>(i) }
						});
				}

				// Check neighbor below
				if (get_state(i + 1, j) == 0) {
					// Add bottom edge
					lines.push_back({
						{ static_cast<float>(j),     static_cast<float>(i + 1) },
						{ static_cast<float>(j + 1), static_cast<float>(i + 1) }
						});
				}

				// Check neighbor to the left
				if (get_state(i, j - 1) == 0) {
					// Add left edge
					lines.push_back({
						{ static_cast<float>(j), static_cast<float>(i) },
						{ static_cast<float>(j), static_cast<float>(i + 1) }
						});
				}

				// Check neighbor to the right
				if (get_state(i, j + 1) == 0) {
					// Add right edge
					lines.push_back({
						{ static_cast<float>(j + 1), static_cast<float>(i) },
						{ static_cast<float>(j + 1), static_cast<float>(i + 1) }
						});
				}
			}
		}
		return lines;
	}
};

#endif
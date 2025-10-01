#include "../Elements/BaseElements/Pixel.hpp"
#include <vector>
#include "../Utility/Velocity.hpp" // Assuming this contains Vector2D

#ifndef MARCHING
#define MARCHING

struct MarchingSquares {
	/**
	 * @brief Runs the Marching Squares algorithm on a chunk to generate an outline.
	 *
	 * This optimized version uses a single pass to improve cache locality and
	 * removes the need for an intermediate grid, saving memory. It returns
	 * a std::vector instead of a std::stack for better flexibility.
	 * @param chunk The chunk data to process.
	 * @return A vector of line segments representing the object outlines.
	 */
	static std::vector<std::pair<Vector2D<float>, Vector2D<float>>> run(
		Chunk& chunk) {

		std::vector<std::pair<Vector2D<float>, Vector2D<float>>> lines;
		const int chunkSize = GlobalVariables::chunkSize;
		// Reserve space to avoid reallocations. A chunk can have at most
		// ~2 * chunkSize * chunkSize lines in the most complex case.
		// A simple average is closer to chunkSize * chunkSize.
		lines.reserve(chunkSize * chunkSize);

		auto get_state = [&](int row, int col) -> int {
			if (row < 0 || row >= chunkSize || col < 0 || col >= chunkSize) {
				return 0; // Treat pixels outside the chunk as empty
			}
			const Pixel* pixel = chunk[row][col];
			// Return 1 if the pixel is a solid, unmovable object, else 0.
			return (pixel && !pixel->type->isMoveable) ? 1 : 0;
			};

		// Iterate over each 2x2 square of pixels in and around the chunk.
		// The loop bounds (-1 to chunkSize) create a (chunkSize+1)x(chunkSize+1) grid of squares.
		for (int i = -1; i < chunkSize; i++) {
			for (int j = -1; j < chunkSize; j++) {
				// Determine the state of the four corners of the square.
				// The square's top-left corner corresponds to pixel (i, j).
				int corner_tl = get_state(i, j);       // Top-Left
				int corner_tr = get_state(i, j + 1);   // Top-Right
				int corner_bl = get_state(i + 1, j);   // Bottom-Left
				int corner_br = get_state(i + 1, j + 1); // Bottom-Right

				// Calculate the 4-bit square index based on the corners' states.
				int squareIndex = corner_tl * 1 | corner_tr * 2 | corner_bl * 4 | corner_br * 8;

				// No lines are generated for fully empty or fully solid squares.
				if (squareIndex == 0 || squareIndex == 15) {
					continue;
				}

				// Define the midpoints of the square's four edges.
				// Coordinates are relative to the chunk's top-left corner.
				const float x = static_cast<float>(j);
				const float y = static_cast<float>(i);

				const Vector2D<float> top(x + 1.0f, y + 0.5f);
				const Vector2D<float> bottom(x + 1.0f, y + 1.5f);
				const Vector2D<float> left(x + 0.5f, y + 1.0f);
				const Vector2D<float> right(x + 1.5f, y + 1.0f);

				// Generate line segments based on the square's index.
				switch (squareIndex) {
					// 1 solid corner
				case 1:  lines.push_back({ left, bottom }); break; // TL
				case 2:  lines.push_back({ bottom, right }); break; // TR
				case 4:  lines.push_back({ top, left }); break;   // BL
				case 8:  lines.push_back({ right, top }); break;   // BR

					// 2 adjacent solid corners
				case 3:  lines.push_back({ left, right }); break;
				case 6:  lines.push_back({ top, bottom }); break;
				case 9:  lines.push_back({ top, bottom }); break;
				case 12: lines.push_back({ left, right }); break;

					// 2 diagonal solid corners (ambiguous cases)
				case 5:  // TL, BR
					lines.push_back({ top, left });
					lines.push_back({ bottom, right });
					break;
				case 10: // TR, BL
					lines.push_back({ top, right });
					lines.push_back({ bottom, left });
					break;

					// 3 solid corners (or 1 empty corner)
				case 7:  lines.push_back({ top, right }); break;
				case 11: lines.push_back({ top, left }); break;
				case 13: lines.push_back({ bottom, right }); break;
				case 14: lines.push_back({ left, bottom }); break;
				}
			}
		}
		return lines;
	}
};

#endif
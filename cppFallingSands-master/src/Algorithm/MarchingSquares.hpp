#include "../Elements/BaseElements/Pixel.hpp"
#include <vector>
#include "../Utility/Velocity.hpp"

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
		Chunk& chunk)
	{
		const int size = GlobalVariables::chunkSize;
		std::vector<std::pair<Vector2D<float>, Vector2D<float>>> lines;

		lines.reserve(size * size);
		auto solid = [&](int row, int col)
			{
				if (row < 0 || row >= size ||
					col < 0 || col >= size)
				{
					return false;
				}

				Pixel* pixel = chunk[row][col];
				return pixel &&
					!pixel->type->isMoveable;
			};

		for (int row = 0; row < size; row++)
		{
			for (int col = 0; col < size; col++)
			{
				if (!solid(row, col))
					continue;
				const float x = static_cast<float>(col);
				const float y = static_cast<float>(row);

				// Top
				if (!solid(row - 1, col))
				{
					lines.emplace_back(
						Vector2D<float>(x, y),
						Vector2D<float>(x + 1, y)
					);
				}

				// Bottom
				if (!solid(row + 1, col))
				{
					lines.emplace_back(
						Vector2D<float>(x, y + 1),
						Vector2D<float>(x + 1, y + 1)
					);
				}

				// Left
				if (!solid(row, col - 1))
				{
					lines.emplace_back(
						Vector2D<float>(x, y),
						Vector2D<float>(x, y + 1)
					);
				}

				// Right
				if (!solid(row, col + 1))
				{
					lines.emplace_back(
						Vector2D<float>(x + 1, y),
						Vector2D<float>(x + 1, y + 1)
					);
				}
			}
		}
		return lines;
	}
};

#endif
#include "Douglas.hpp"
#include <cmath>       // For std::sqrt, std::abs
#include <limits>      // For std::numeric_limits
#include <algorithm>   // For std::remove_if
#include <unordered_set>

// Define Polyline for clarity, assuming Vector2D is defined elsewhere.
using Polyline = std::vector<Vector2D<float>>;

// =================================================================
// Optimized Implementation
// =================================================================

/**
 * @brief Segments a graph of points into polylines.
 *
 * This function is now non-destructive. It creates an internal copy of the
 * adjacency list to safely modify it while tracing paths. This provides a
 * much safer API, as the caller's original data is not altered.
 * @param adjList An adjacency list representing connections between points.
 * @return A vector of polylines (paths) found in the graph.
 */
std::vector<Polyline> Douglas::SegmentingLines(const std::unordered_map<Vector2D<float>, std::vector<Vector2D<float>>>& adjList) {
	std::vector<Polyline> polyLines;
	// Create a mutable copy to work with, preserving the original input.
	auto listPoints = adjList;

	// Lambda to remove a specific neighbor connection (p1 -> p2).
	auto remove_neighbor = [](std::unordered_map<Vector2D<float>, std::vector<Vector2D<float>>>& map, const Vector2D<float>& p1, const Vector2D<float>& p2) {
		if (auto it = map.find(p1); it != map.end()) {
			auto& neighbors = it->second;
			neighbors.erase(std::remove(neighbors.begin(), neighbors.end(), p2), neighbors.end());
		}
		};

	// Iterate through all potential starting points.
	// Using a separate keys vector is necessary because we are modifying the map during iteration.
	std::vector<Vector2D<float>> keys;
	keys.reserve(listPoints.size());
	for (const auto& [key, val] : listPoints) {
		keys.push_back(key);
	}

	for (const auto& start_point : keys) {
		// If the start_point has already been consumed by another polyline, skip it.
		if (listPoints.find(start_point) == listPoints.end() || listPoints.at(start_point).empty()) {
			continue;
		}

		Polyline current_polyline;
		current_polyline.push_back(start_point);
		Vector2D current_point = start_point;

		// Trace a path from the start point, consuming edges as we go.
		while (!listPoints.at(current_point).empty()) {
			// Take the next point from the adjacency list.
			Vector2D<float> next_point = listPoints.at(current_point).back();

			// Remove the bidirectional edge between current_point and next_point.
			remove_neighbor(listPoints, current_point, next_point);
			remove_neighbor(listPoints, next_point, current_point);

			current_polyline.push_back(next_point);
			current_point = next_point;

			// Stop if we have formed a closed loop.
			if (current_point == start_point) {
				break;
			}
		}

		if (current_polyline.size() > 1) {
			polyLines.push_back(std::move(current_polyline));
		}
	}

	return polyLines;
}

/**
 * @brief Simplifies a polyline using the Douglas-Peucker algorithm.
 *
 * This is the public interface. It sets up the result vector and calls the
 * recursive helper function.
 * @param original_polyline The polyline to simplify.
 * @param epsilon The tolerance for simplification.
 * @return A new, simplified polyline.
 */
Polyline Douglas::DouglasPeucker(const Polyline& original_polyline, float epsilon) {
	if (original_polyline.size() < 3) {
		return original_polyline;
	}

	Polyline simplified_polyline;
	// Reserve memory to potentially avoid reallocations.
	simplified_polyline.reserve(original_polyline.size());
	simplified_polyline.push_back(original_polyline.front());

	// Pre-calculate epsilon squared for performance.
	const float epsilonSq = epsilon * epsilon;
	simplifyRecursive(original_polyline, 0, original_polyline.size() - 1, epsilonSq, simplified_polyline);

	return simplified_polyline;
}

// --- Private Helper Functions ---

/**
 * @brief Calculates the squared perpendicular distance from a point to a line segment.
 *
 * By working with squared distances, we avoid the expensive std::sqrt operation
 * inside the main loop of the simplification algorithm, only comparing squared values.
 * This function is now private, static, and marked noexcept.
 * @param p The point.
 * @param a The start of the line segment.
 * @param b The end of the line segment.
 * @return The squared perpendicular distance.
 */
float Douglas::perpendicularDistanceSq(const Vector2D<float>& p, const Vector2D<float>& a, const Vector2D<float>& b) noexcept {
	const float dx = b.x - a.x;
	const float dy = b.y - a.y;
	const float lengthSq = dx * dx + dy * dy;

	// If segment is a point, return squared distance to that point.
	if (lengthSq < std::numeric_limits<float>::epsilon()) {
		const float pointDx = p.x - a.x;
		const float pointDy = p.y - a.y;
		return pointDx * pointDx + pointDy * pointDy;
	}

	// Project p onto the line segment a-b
	const float t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / lengthSq;

	// Find the nearest point on the infinite line.
	// Note: The classic Douglas-Peucker uses distance to the infinite line,
	// not the clamped line segment.
	const float nearestX = a.x + t * dx;
	const float nearestY = a.y + t * dy;

	const float distDx = p.x - nearestX;
	const float distDy = p.y - nearestY;

	return distDx * distDx + distDy * distDy;
}

/**
 * @brief The recursive core of the Douglas-Peucker algorithm.
 *
 * @param points The original polyline.
 * @param first The index of the first point in the current segment.
 * @param last The index of the last point in the current segment.
 * @param epsilonSq The squared tolerance.
 * @param result The simplified polyline being built.
 */
void Douglas::simplifyRecursive(const Polyline& points, size_t first, size_t last, float epsilonSq, Polyline& result) {
	float maxDistSq = 0.0f;
	size_t index = 0;

	// Find the point with the maximum squared distance.
	for (size_t i = first + 1; i < last; ++i) {
		float distSq = perpendicularDistanceSq(points[i], points[first], points[last]);
		if (distSq > maxDistSq) {
			maxDistSq = distSq;
			index = i;
		}
	}

	// If the max distance is greater than epsilon, recursively simplify.
	if (maxDistSq > epsilonSq) {
		// Recurse on the first part.
		simplifyRecursive(points, first, index, epsilonSq, result);
		// Recurse on the second part.
		simplifyRecursive(points, index, last, epsilonSq, result);
	}
	else {
		// If the segment is simple enough, add the endpoint to the result.
		// The check prevents adding a duplicate point if the last point of the
		// previous recursive call is the same as this one.
		if (result.back() != points[last]) {
			result.push_back(points[last]);
		}
	}
}
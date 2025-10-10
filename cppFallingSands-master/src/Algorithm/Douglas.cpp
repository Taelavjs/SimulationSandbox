#include "Douglas.hpp"
#include <cmath>         
#include <limits>         
#include <algorithm>      
#include <unordered_set>
#include <stack>         
#include <utility>       

using Polyline = std::vector<Vector2D<float>>;

std::vector<Polyline> Douglas::SegmentingLines(const std::unordered_map<Vector2D<float>, std::vector<Vector2D<float>>>& adjList) {
	std::vector<Polyline> polyLines;
	if (adjList.empty()) {
		return polyLines;
	}

	std::unordered_set<Vector2D<float>> visited_nodes;
	visited_nodes.reserve(adjList.size());

	// --- Phase 1: Trace all open polylines starting from endpoints ---
	for (const auto& [node, neighbors] : adjList) {
		// An endpoint has only one neighbor. Start tracing from here.
		if (neighbors.size() == 1 && visited_nodes.find(node) == visited_nodes.end()) {
			Polyline current_polyline;
			Vector2D<float> current_point = node;
			Vector2D<float> prev_point = current_point; // Invalid initial previous point

			while (true) {
				// If we've already processed this node, something is wrong, but break to be safe.
				if (visited_nodes.count(current_point)) break;

				current_polyline.push_back(current_point);
				visited_nodes.insert(current_point);

				const auto& current_neighbors = adjList.at(current_point);

				// Find the next node that is not the one we just came from.
				auto it = std::find_if(current_neighbors.begin(), current_neighbors.end(),
					[&](const Vector2D<float>& n) { return n != prev_point; });

				if (it != current_neighbors.end()) {
					// Move to the next point
					prev_point = current_point;
					current_point = *it;
				}
				else {
					// Dead end, path is complete.
					break;
				}
			}
			if (current_polyline.size() > 1) {
				polyLines.push_back(std::move(current_polyline));
			}
		}
	}

	for (const auto& [node, neighbors] : adjList) {
		if (visited_nodes.find(node) == visited_nodes.end()) {
			// This node must be part of a closed loop.
			Polyline current_polyline;
			Vector2D<float> start_point = node;
			Vector2D<float> current_point = start_point;
			Vector2D<float> prev_point = adjList.at(start_point).front(); // Arbitrarily pick a direction

			// Manually add the first step to set up the loop
			current_polyline.push_back(start_point);
			visited_nodes.insert(start_point);
			current_polyline.push_back(prev_point);
			visited_nodes.insert(prev_point);

			std::swap(current_point, prev_point); // current is now the second point, prev is the first

			while (current_point != start_point) {
				const auto& current_neighbors = adjList.at(current_point);
				auto it = std::find_if(current_neighbors.begin(), current_neighbors.end(),
					[&](const Vector2D<float>& n) { return n != prev_point; });

				if (it != current_neighbors.end()) {
					prev_point = current_point;
					current_point = *it;
					if (current_point != start_point) {
						current_polyline.push_back(current_point);
						visited_nodes.insert(current_point);
					}
				}
				else {
					// Should not happen in a well-formed closed loop
					break;
				}
			}
			if (current_polyline.size() > 1) {
				polyLines.push_back(std::move(current_polyline));
			}
		}
	}

	return polyLines;
}


Polyline Douglas::DouglasPeucker(const Polyline& original_polyline, float epsilon) {
	if (original_polyline.size() < 3) {
		return original_polyline;
	}

	std::vector<bool> markers(original_polyline.size(), false);
	markers[0] = true;
	markers.back() = true;

	std::stack<std::pair<size_t, size_t>> segments;
	segments.push({ 0, original_polyline.size() - 1 });

	const float epsilonSq = epsilon * epsilon;

	while (!segments.empty()) {
		auto [first, last] = segments.top();
		segments.pop();

		float maxDistSq = 0.0f;
		size_t index = first;

		for (size_t i = first + 1; i < last; ++i) {
			float distSq = perpendicularDistanceSq(original_polyline[i], original_polyline[first], original_polyline[last]);
			if (distSq > maxDistSq) {
				maxDistSq = distSq;
				index = i;
			}
		}

		if (maxDistSq > epsilonSq) {
			markers[index] = true; // This point is significant
			// Push sub-segments onto the stack to be processed.
			if (index - first > 1) {
				segments.push({ first, index });
			}
			if (last - index > 1) {
				segments.push({ index, last });
			}
		}
	}

	Polyline simplified_polyline;
	simplified_polyline.reserve(original_polyline.size()); // Over-reserving is fine
	for (size_t i = 0; i < original_polyline.size(); ++i) {
		if (markers[i]) {
			simplified_polyline.push_back(original_polyline[i]);
		}
	}

	return simplified_polyline;
}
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
	const float nearestX = a.x + t * dx;
	const float nearestY = a.y + t * dy;

	const float distDx = p.x - nearestX;
	const float distDy = p.y - nearestY;

	return distDx * distDx + distDy * distDy;
}


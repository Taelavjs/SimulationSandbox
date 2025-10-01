#include <list>
#include <unordered_map>
#include <unordered_set>
#include "../Utility/Velocity.hpp"
class Douglas {
public:
	using Polyline = std::vector<Vector2D<float>>;
	static std::vector<Polyline> SegmentingLines(const std::unordered_map<Vector2D<float>, std::vector<Vector2D<float>>>& adjList);
	static Polyline DouglasPeucker(const Polyline& original_polyline, float epsilon);

private:
	static float perpendicularDistanceSq(const Vector2D<float>& p, const Vector2D<float>& a, const Vector2D<float>& b) noexcept;
	static void simplifyRecursive(const Polyline& points, size_t first, size_t last, float epsilonSq, Polyline& result);
	static bool points_equal(const Vector2D<float>& p1, const Vector2D<float>& p2);
};
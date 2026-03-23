#include "Object.hpp"
#include <box2d/id.h>
#include <string>
#include <vector>
#include "cppFallingSands-master/src/Algorithm/MarchingSquares.hpp"
#include "cppFallingSands-master/src/Algorithm/Douglas.hpp"
#include <box2d/collision.h>
#include <box2d/types.h>
#include <box2d/box2d.h>
#include "cppFallingSands-master/src/GameSetup/Rendering.hpp"
#include "WorldManager.hpp"

#ifndef DYNAMICOBJECT
#define DYNAMICOBJECT

class DynamicObject : public Object {
public:
	DynamicObject(int x, int y, std::string spriteSource, std::string objName) :
		name(objName)
	{
		SDL_Renderer* renderer = Rendering::getRenderer();
		this->X = x;
		this->Y = y;

		// 1. Setup Texture as a TARGET so we can draw on it
		texture = SDL_CreateTexture(
			renderer,
			SDL_PIXELFORMAT_RGBA32,
			SDL_TEXTUREACCESS_TARGET, // <--- CHANGED FROM STATIC TO TARGET
			16,
			16
		);

		// Enable blending so transparent parts stay transparent if needed
		SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);

		// 2. Create the base "Green" square
		const Uint32 GREEN_COLOR_RGBA32 = 0xFF00FF00; // Fixed hex format (AABBGGRR or RRGGBBAA depending on endian, usually ABGR)
		pixels.resize(16 * 16);
		std::fill(pixels.begin(), pixels.end(), GREEN_COLOR_RGBA32);

		// Update the texture with the base green pixels first
		SDL_UpdateTexture(texture, NULL, pixels.data(), 16 * sizeof(Uint32));

		// 3. Run Marching Squares & Triangulation
		std::vector<std::pair<Vector2D<float>, Vector2D<float>>> segments = MarchingSquares::runTexture(pixels, 16);
		std::unordered_map<Vector2D<float>, std::vector<Vector2D<float>>> adjacency;
		for (auto& [p1, p2] : segments) {
			adjacency[p1].push_back(p2);
			adjacency[p2].push_back(p1);
		}

		auto connectedLineGroups = Douglas::SegmentingLines(adjacency);
		for (const auto& group : connectedLineGroups) {
			if (group.size() < 3) continue;
			std::vector<Vector2D<float>> simplified = Douglas::DouglasPeucker(group, 1.2f);
			if (group.front() == group.back() && simplified.front() != simplified.back()) {
				simplified.push_back(simplified.front());
			}
			if (simplified.size() < 3) continue;
			Vector2dVector a;
			for (const auto& val : simplified) {
				a.push_back(Vector2d(val.x, val.y));
			}
			Triangulate::Process(a, tris);
		}

		// 4. Create Box2D Body
		b2BodyDef groundBodyDef = b2DefaultBodyDef();
		groundBodyDef.position = { (float)x, (float)y };
		groundBodyDef.type = b2_dynamicBody; // Assuming you want it to move since it's "DynamicObject"

		if (!b2Body_IsValid(bodyId)) {
			bodyId = b2CreateBody(WorldManager::GetInstance().GetWorldId(), &groundBodyDef);
		}

		// 5. Generate Box2D Shapes
		for (size_t i = 0; i + 2 < tris.size(); i += 3) {
			const Vector2d& pA = tris[i];
			const Vector2d& pB = tris[i + 1];
			const Vector2d& pC = tris[i + 2];
			b2Vec2 points[3] = {
				{(float)pA.GetX(), (float)pA.GetY()},
				{(float)pB.GetX(), (float)pB.GetY()},
				{(float)pC.GetX(), (float)pC.GetY()}
			};
			b2Hull hull = b2ComputeHull(points, 3);
			b2Polygon roundedTriangle = b2MakePolygon(&hull, 0.04f);
			b2ShapeDef groundShapeDef = b2DefaultShapeDef();
			groundShapeDef.density = 1.0f;
			b2CreatePolygonShape(bodyId, &groundShapeDef, &roundedTriangle);
		}

		SDL_Texture* originalTarget = SDL_GetRenderTarget(renderer);
		SDL_SetRenderTarget(renderer, texture);

		SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

		for (size_t i = 0; i < tris.size(); i += 3) {
			if (i + 2 >= tris.size()) break;
			const Vector2d& pA = tris[i];
			const Vector2d& pB = tris[i + 1];
			const Vector2d& pC = tris[i + 2];

			SDL_RenderDrawLineF(renderer, pA.GetX(), pA.GetY(), pB.GetX(), pB.GetY());
			SDL_RenderDrawLineF(renderer, pB.GetX(), pB.GetY(), pC.GetX(), pC.GetY());
			SDL_RenderDrawLineF(renderer, pC.GetX(), pC.GetY(), pA.GetX(), pA.GetY());
		}

		SDL_SetRenderTarget(renderer, originalTarget);
		Render();
	};

	~DynamicObject() {
		if (b2Body_IsValid(this->bodyId)) {
			b2DestroyBody(bodyId);
		}
		SDL_DestroyTexture(texture);
	}

	void Render() {
		if (!b2Body_IsValid(bodyId)) return;

		SDL_Renderer* renderer = Rendering::getRenderer();
		b2Vec2 pos = b2Body_GetPosition(bodyId);
		b2Rot rot = b2Body_GetRotation(bodyId);
		float angleRad = b2Rot_GetAngle(rot);
		float angleDeg = angleRad * (180.0f / 3.14159f);

		SDL_FRect dstRect = {
			pos.x * GlobalVariables::rendererScale,
			pos.y * GlobalVariables::rendererScale,
			16.0f * GlobalVariables::rendererScale,
			16.0f * GlobalVariables::rendererScale
		};

		SDL_RenderCopyExF(
			renderer,
			texture,
			NULL,
			&dstRect,
			angleDeg,
			NULL,
			SDL_FLIP_NONE
		);

		SDL_RenderPresent(renderer);

	}

	void update() {
		if (b2Body_IsValid(bodyId)) {
			b2Vec2 position = b2Body_GetPosition(bodyId);
			auto rotation = b2Body_GetRotation(bodyId);

			X = position.x;
			Y = position.y;
		}
	}



	b2BodyId bodyId;
	std::string name;
	SDL_Texture* texture;
	Vector2dVector tris;
	std::vector<Uint32> pixels;
};
#endif
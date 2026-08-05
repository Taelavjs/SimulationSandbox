
#ifndef GLOBALVARIABLES

#define GLOBALVARIABLES
#include <string>
class GlobalVariables {
public:
	static const int fps;
	const static inline int chunkSize{ 32 };
	static const int worldChunkWidth{ 64 };
	static const int playerClippingSize{ 44 };
	static const float rendererScale;
	static const std::string title;
	static const int subChunkSizeX;
	static const int subChunkSizeY;
	static const int noiseScalingFactor{ 4 };
	static const int playerLiveChunkRadius{ 12 };
	static inline double getDeltaTime() {
		return std::min(deltaTime, 1.0);
	}

	static inline void setDeltaTime(double time) {
		deltaTime = time;
	}
private:
	static inline double deltaTime = 1.0;
};

#endif /* */

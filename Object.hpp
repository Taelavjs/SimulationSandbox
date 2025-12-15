#include <SDL_render.h>
#include <box2d/math_functions.h>
#ifndef OBJECT
#define OBJECT
class Object {
public:
	int X{}, Y{}, W{}, H{};
	b2Rot rotation;

};


#endif
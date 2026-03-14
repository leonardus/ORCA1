#include <string.h>
#include "anim.h"
#include "geometry.h"
#include "model.h"
#include "uielem.h"

namespace Render {
void init(void);
u16 getFbWidth(void);
u16 getEfbHeight(void);
u16 getXfbHeight(void);
void resetTEV(void);
void beginFrame(void);
void endFrame(void);
namespace Colors {
const GXColor black = {0, 0, 0, 255};
const GXColor gray = {128, 128, 128, 255};
const GXColor white = {255, 255, 255, 255};
const GXColor magenta = {255, 0, 255, 255};
} // namespace Colors
} // namespace Render

namespace Render3D {
struct CameraState {
	Mtx44 projMtx3D;
	Mtx v3D; // view matrix

	Point3d position;
	Vec up;
	Point3d target;

	f32 fov;
	f32 aspectRatio;
	f32 clipNear;
	f32 clipFar;
};
void init(void);
void beginFrame(void);
CameraState getCameraState(void);
void aimCamera(Point3d* camPos, Vec* up, Point3d* target);
void resetCamera(void);
void setProjection(f32 fov, f32 aspectRatio, f32 clipNear, f32 clipFar);
void resetProjection(void);
void draw(Model& model);
} // namespace Render3D

namespace Render2D {
void init(void);
void beginFrame(void);
void draw(const UIElem& elem);
void drawRect(f32 x, f32 y, f32 width, f32 height, u8 r, u8 g, u8 b, u8 a);
void drawText(const char* text, f32 pos_x, f32 pos_y, f32 scale = 1.0F);
} // namespace Render2D

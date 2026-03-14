#include "geometry.h"
#include "texture.h"

class UIElem {
  public:
	UIElem(Texture* texture);
	Texture* texture;
	Geo::Vector2 position;
	Geo::Vector2 size;
	f32 rotDeg;
};

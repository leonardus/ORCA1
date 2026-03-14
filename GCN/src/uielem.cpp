#include "uielem.h"

UIElem::UIElem(Texture* texture)
    : texture(texture), position(Geo::Vector2(0.0F, 0.0F)),
      size(Geo::Vector2(texture->getWidth(), texture->getHeight())), rotDeg(0.0F) {}

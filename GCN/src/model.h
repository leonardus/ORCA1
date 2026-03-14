#include <dolphin.h>
#include "geometry.h"
#include "anim.h"

class Model {
  public:
	Model(void);

	AnimationPlayer* animationPlayer;
	Geo::Mesh* mesh;
	Texture* texture;

	Geo::Vector3 getPosition(void);
	MtxPtr getPosMtx(void);
	void setPosition(Geo::Vector3 position);

	Geo::Quaternion getRotation(void);
	MtxPtr getRotMtx(void);
	void setRotation(Geo::Quaternion rotation);

	Geo::Vector3 getScale(void);
	MtxPtr getScaleMtx(void);
	void setScale(Geo::Vector3 scale);

  private:
	Geo::Vector3 position;
	Geo::Quaternion rotation;
	Geo::Vector3 scale;
	Mtx posMtx;
	Mtx rotMtx;
	Mtx scaleMtx;
};

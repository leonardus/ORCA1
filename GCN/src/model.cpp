#include "model.h"

Model::Model(void) : animationPlayer((AnimationPlayer*)NULL) {
	MTXIdentity(this->posMtx);
	MTXIdentity(this->rotMtx);
	MTXIdentity(this->scaleMtx);
}

Geo::Vector3 Model::getPosition(void) { return this->position; }
MtxPtr Model::getPosMtx(void) { return this->posMtx; }
void Model::setPosition(Geo::Vector3 position) {
	this->position = position;
	MTXTrans(this->posMtx, position.x, position.y, position.z);
}

Geo::Quaternion Model::getRotation(void) { return this->rotation; }
MtxPtr Model::getRotMtx(void) { return this->rotMtx; }
void Model::setRotation(Geo::Quaternion rotation) {
	this->rotation = Geo::Quaternion(rotation);
	MTXQuat(this->rotMtx, (QuaternionPtr) & (rotation.native()));
}

Geo::Vector3 Model::getScale(void) { return this->scale; }
MtxPtr Model::getScaleMtx(void) { return this->scaleMtx; }
void Model::setScale(Geo::Vector3 scale) {
	this->scale = scale;
	MTXScale(this->scaleMtx, scale.x, scale.y, scale.z);
}

#include <string.h>
#include <dolphin.h>
#include "anim.h"
#include "mem.h"

extern Mem::StackAllocator* g_stackMRAM;

void Animation::init(const u8* buffer) {
	memcpy(&(this->numJoints), buffer + 0x06, sizeof(u8));
	memcpy(&(this->numSamples), buffer + 0x07, sizeof(u16));
	memcpy(&(this->sampleInterval), buffer + 0x09, sizeof(f32));
	const u8* sampleBase = buffer + 0x0d;

	this->samples = (AnimationSample*)g_stackMRAM->alloc(sizeof(AnimationSample) * this->numSamples, STACK_SIDE_LEFT);
	for (size_t s = 0; s < this->numSamples; s++) {
		samples[s].transforms = (Mtx*)g_stackMRAM->alloc(sizeof(Mtx) * this->numJoints, STACK_SIDE_LEFT);

		for (size_t j = 0; j < this->numJoints; j++) {
			const u8* sampleStart = sampleBase + sizeof(Mtx) * this->numJoints * s;
			const u8* jointTxStart = sampleStart + sizeof(Mtx) * j;

			memcpy(&(samples[s].transforms[j]), jointTxStart, sizeof(Mtx));
		}
	}
}

Animation::Animation(const File& file) { this->init((u8*)file.getContents()); }

Animation::Animation(const char* filename) {
	void* freeTo = g_stackMRAM->getTop(STACK_SIDE_RIGHT);
	File file(filename);
	this->init((u8*)file.getContents());
	g_stackMRAM->freeTo(freeTo, STACK_SIDE_RIGHT);
}

Animation::Animation(void* buffer) { this->init((u8*)buffer); }

AnimationSample* Animation::getSamples(void) const { return this->samples; }

u16 Animation::getNumSamples(void) const { return this->numSamples; }

u8 Animation::getNumJoints(void) const { return this->numJoints; }

f32 Animation::getInterval(void) const { return this->sampleInterval; }

AnimationPlayer::AnimationPlayer(Animation* animation, Geo::Mesh* mesh)
    : mesh(mesh), animation(animation),
      xfPos((Geo::Vertex*)g_stackMRAM->alloc(sizeof(Geo::Vertex) * mesh->getNumVertices(), STACK_SIDE_LEFT)),
      timeElapsed(0.0F), lerpSample1(0), lerpSample2(1), lastTick(OSGetTick()) {
	this->process();
}

void AnimationPlayer::step(f32 seconds) {
	this->timeElapsed += seconds;
	const f32 totalAnimTime = this->animation->getInterval() * this->animation->getNumSamples();
	while (this->timeElapsed > totalAnimTime) {
		this->timeElapsed -= totalAnimTime;
	}
	this->lerpSample1 = (u16)(timeElapsed / this->animation->getInterval());
	this->lerpSample2 = this->lerpSample1 + 1;
	if (this->lerpSample2 == this->animation->getNumSamples()) {
		this->lerpSample1 = this->animation->getNumSamples() - 1;
		this->lerpSample2 = 0;
	}
	this->lerpAlpha =
	    (this->timeElapsed - this->animation->getInterval() * lerpSample1) / this->animation->getInterval();
}

void AnimationPlayer::step(void) {
	const OSTick currentTick = OSGetTick();
	const f32 deltaTime = (f32)(OSTicksToMicroseconds(OSDiffTick(currentTick, this->lastTick))) / 1000000.0F;
	this->lastTick = currentTick;
	this->step(deltaTime);
}

Geo::Vertex* AnimationPlayer::getXfPos(void) const { return this->xfPos; }

Geo::Vertex* AnimationPlayer::process(void) {
	Geo::Vertex perJoint1[4];
	Geo::Vertex perJoint2[4];
	f32 w[4];
	for (size_t i = 0; i < this->mesh->getNumVertices(); i++) {
		Geo::VertexSkin* skin = &(this->mesh->skin[i]);
		memcpy(w, skin->weights, sizeof(f32) * 3);
		w[3] = 1.0F - w[0] - w[1] - w[2];
		for (u8 j = 0; j < 4; j++) {
			if (w[j] == 0.0F) {
				continue;
			}
			// TODO: Fix possible out-of-bounds for skins that have a joint
			// index larger than the size of the animation
			perJoint1[j] =
			    this->mesh->pos[i] * this->animation->getSamples()[this->lerpSample1].transforms[skin->joints[j]];
			perJoint2[j] =
			    this->mesh->pos[i] * this->animation->getSamples()[this->lerpSample2].transforms[skin->joints[j]];
		}

		Geo::Vertex avg1 = perJoint1[0] * w[0] + perJoint1[1] * w[1] + perJoint1[2] * w[2] + perJoint1[3] * w[3];
		Geo::Vertex avg2 = perJoint2[0] * w[0] + perJoint2[1] * w[1] + perJoint2[2] * w[2] + perJoint2[3] * w[3];
		this->xfPos[i] = avg1.lerp(avg2, this->lerpAlpha);
	}
	DCFlushRange(this->xfPos, sizeof(Geo::Vector3) * this->mesh->getNumVertices());
	return this->xfPos;
}

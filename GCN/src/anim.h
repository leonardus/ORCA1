#pragma once
#include <dolphin.h>
#include "geometry.h"

struct AnimationSample {
	Mtx* transforms;
};

class Animation {
  public:
	Animation(const File& file);
	Animation(const char* filename);
	Animation(void* buffer);
	AnimationSample* getSamples(void) const;
	u16 getNumSamples(void) const;
	u8 getNumJoints(void) const;
	f32 getInterval(void) const;

  private:
	void init(const u8* buffer);

	AnimationSample* samples;
	u8 numJoints;
	u16 numSamples;
	f32 sampleInterval;
};

class AnimationPlayer {
  public:
	AnimationPlayer(Animation* animation, Geo::Mesh* mesh);
	void step(f32 seconds);
	void step(void);
	Geo::Vertex* getXfPos(void) const;
	Geo::Vertex* process(void);

  private:
	Geo::Mesh* mesh;
	Animation* animation;
	Geo::Vertex* xfPos;
	OSTick lastTick;
	f32 timeElapsed;
	u16 lerpSample1, lerpSample2;
	f32 lerpAlpha;
};

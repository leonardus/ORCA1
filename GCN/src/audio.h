#include <dolphin.h>
#include <cstddef>

namespace Audio {
void init();
void reset(void);
const DSPADPCM& getDSPADPCMHeader(u8* buffer);

struct PCM {
	u8* samplesStart;
	std::size_t size;
	u16 sampleRate;
	u8 numChannels;
	u8 bitDepth;
};

class Voice {
  public:
	Voice(PCM sound);
	~Voice(void);
	void play(void);
	void stop(void);
	void setVolume(f32 volume);
	f32 getVolume(void) const;

  private:
	PCM sound;
	AXVPB* vpb;
	f32 volume;
};
} // namespace Audio

#include "audio.h"
#include "mem.h"
#include <cstring>
#include <new>

const std::size_t DSPADPCM_HEADER_SIZE = 96;
const std::size_t ZEROBUF_LEN = 256;
static Audio::Voice* voiceTable[AX_MAX_VOICES];

Mem::StackAllocator* g_stackARAM;

static AXPBMIX MIX_MONO = {
    0x8000, // volume left
    0x0000, // volume ramp left
    0x8000, // volume right
    0x0000, // volume ramp right
    0x0000, // volume AUX A left
    0x0000, // volume ramp AUX A left
    0x0000, // volume AUX A right
    0x0000, // volume ramp AUX A right
    0x0000, // volume AUX B left
    0x0000, // volume ramp AUX B left
    0x0000, // volume AUX B right
    0x0000, // volume ramp AUX B right
    0x0000, // volume AUX B surround
    0x0000, // volume ramp AUX B surround
    0x0000, // volume surround
    0x0000, // volume ramp surround
    0x0000, // volume AUX A surround
    0x0000, // volume ramp AUX A surround
};
static void audioFrameCallback(void) {}

const DSPADPCM& Audio::getDSPADPCMHeader(u8* buffer) {
	DSPADPCM header;
	std::memcpy(&header, buffer, sizeof(DSPADPCM));
	return header;
}

static struct ZBTransfer {
	ARQRequest request;
	void* MRAMAddr;
};

static void zbTransferDone(u32 request) {
	OSFree(((ZBTransfer*)request)->MRAMAddr);
	OSFree((void*)request);
}

void Audio::init() {
	ARQInit();
	AIInit(NULL);
	AXInit();
	AXRegisterCallback(audioFrameCallback);
	AXSetMode(AX_MODE_STEREO);

	for (size_t i = 0; i < AX_MAX_VOICES; i++) {
		voiceTable[i] = NULL;
	}

	ZBTransfer* transfer = (ZBTransfer*)OSAlloc(sizeof(ZBTransfer));
	ARQRequest* request = (ARQRequest*)transfer;
	transfer->MRAMAddr = OSAlloc(ZEROBUF_LEN);
	std::memset(transfer->MRAMAddr, 0, ZEROBUF_LEN);
	ARQPostRequest(request, 0, ARQ_TYPE_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (u32)(transfer->MRAMAddr), ARGetBaseAddress(),
	               ZEROBUF_LEN, zbTransferDone);

	g_stackARAM = (Mem::StackAllocator*)OSAlloc(sizeof(Mem::StackAllocator));
	new (g_stackARAM)
	    Mem::StackAllocator((void*)(ARGetBaseAddress() + ZEROBUF_LEN), ARGetSize() - ZEROBUF_LEN, "stackARAM");
}

void Audio::reset(void) {
	for (size_t i = 0; i < AX_MAX_VOICES; i++) {
		if (voiceTable[i] != NULL) {
			voiceTable[i]->~Voice();
			voiceTable[i] = NULL;
		}
	}
	g_stackARAM->clear(STACK_SIDE_BOTH);
}

Audio::Voice::Voice(PCM sound) : sound(sound), volume(1.0F) {
	this->vpb = AXAcquireVoice(AX_PRIORITY_NODROP, NULL, 0);
	if (this->vpb == NULL) {
		// AXAcquireVoice() returns NULL when voice acquisition failed. This
		// probably means we ran out of voices (64). See also Nintendo GameCube
		// API Reference entry for AXAcquireVoice().
		size_t count = 0;
		for (size_t i = 0; i < AX_MAX_VOICES; i++) {
			if (voiceTable[i] != NULL)
				count++;
		}
		OSReport("Number of voices in use: %u.\n", count);
		OSHalt("Voice acquisition failed.");
	}
	voiceTable[this->vpb->index] = this;
	AXSetVoiceMix(this->vpb, &MIX_MONO);

	AXPBADDR addr;
	addr.loopFlag = AXPBADDR_LOOP_OFF;
	u32 samplesStart = (u32)(sound.samplesStart);
	u32 samplesEnd = (u32)(sound.samplesStart) + sound.size;
	if (sound.bitDepth == 8) {
		addr.format = AX_PB_FORMAT_PCM8;
	} else if (sound.bitDepth == 16) {
		addr.format = AX_PB_FORMAT_PCM16;
		// 16-bit PCM data is addressed in ARAM as 16-bit words, not bytes
		samplesStart /= 2;
		samplesEnd /= 2;
	} else {
		OSHalt("Invalid bit depth.");
	}
	addr.loopAddressHi = ARGetBaseAddress() >> 16;
	addr.loopAddressLo = ARGetBaseAddress() & 0x0000FFFF;
	addr.endAddressHi = samplesEnd >> 16;
	addr.endAddressLo = samplesEnd & 0x0000FFFF;
	addr.currentAddressHi = samplesStart >> 16;
	addr.currentAddressLo = samplesStart & 0x0000FFFF;
	AXSetVoiceAddr(this->vpb, &addr);

	AXPBSRC src;
	u32 srcBits = (u32)(0x00010000 * ((f32)sound.sampleRate / AX_IN_SAMPLES_PER_SEC));
	src.ratioHi = (u16)(srcBits >> 16);
	src.ratioLo = (u16)(srcBits & 0xFFFF);
	src.currentAddressFrac = 0;
	src.last_samples[0] = 0;
	src.last_samples[1] = 0;
	src.last_samples[2] = 0;
	src.last_samples[3] = 0;
	AXSetVoiceSrcType(this->vpb, AX_SRC_TYPE_LINEAR);
	AXSetVoiceSrc(this->vpb, &src);

	AXPBVE ve = {
	    0x8000, // volume at start of frame, 0x8000 = 1.0
	    0       // signed per sample delta (160 samples per frame)
	};
	AXSetVoiceVe(this->vpb, &ve);
	AXSetVoiceType(this->vpb, AX_PB_TYPE_NORMAL);
}

Audio::Voice::~Voice(void) {
	this->stop();
	voiceTable[this->vpb->index] = NULL;
	AXFreeVoice(this->vpb);
}

void Audio::Voice::play(void) { AXSetVoiceState(this->vpb, AX_PB_STATE_RUN); }

void Audio::Voice::stop(void) { AXSetVoiceState(this->vpb, AX_PB_STATE_STOP); }

void Audio::Voice::setVolume(f32 volume) {
	if (volume < 0)
		volume = 0;
	this->volume = volume;
	AXPBVE ve = {(u16)(volume * 32768.0F), 0};
	AXSetVoiceVe(this->vpb, &ve);
}

f32 Audio::Voice::getVolume(void) const { return this->volume; }

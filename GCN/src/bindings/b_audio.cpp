#include <new>
#include "audio.h"
#include "bindings.h"
#include "scripting.h"

static enum { VOICE_PLAY, VOICE_STOP, VOICE_VOLUME } VoiceProperties;

void initPCM(Audio::PCM* ud, u8* buffer, std::size_t size) {
	ud->samplesStart = buffer;
	ud->size = size;
	ud->sampleRate = 32000;
	ud->numChannels = 1;
	ud->bitDepth = 16;
}

static void sound_onCreateInstance(void* instance, void* fileBuffer, std::size_t nb) {
	initPCM((Audio::PCM*)instance, (u8*)fileBuffer, nb);
}

static int sound_onCreateUserdata(lua_State* L) {
	luaL_setmetatable(L, "Sound");

	return 1;
}

int luaopen_sound(lua_State* L) {
	luaL_newmetatable(L, "Sound");
	const AssetDescriptor soundDescriptor = {"Sound", AssetDescriptor::DESTINATION_ARAM, sizeof(Audio::PCM),
	                                         sound_onCreateInstance, sound_onCreateUserdata};
	registerAssetDescriptor(L, soundDescriptor);

	return 0;
}

int voice_play(lua_State* L) {
	Audio::Voice* voice = (Audio::Voice*)luaL_checkudata(L, 1, "Voice");
	voice->play();
}

int voice_stop(lua_State* L) {
	Audio::Voice* voice = (Audio::Voice*)luaL_checkudata(L, 1, "Voice");
	voice->stop();
}

int voice_new(lua_State* L) {
	Audio::PCM* sound = (Audio::PCM*)luaL_checkudata(L, 1, "Sound");
	VoiceUD* ud = (VoiceUD*)lua_newuserdatauv(L, sizeof(VoiceUD), 1);
	lua_pushvalue(L, 1);
	ud->ref_sound = luaL_ref(L, LUA_REGISTRYINDEX);
	new (ud) Audio::Voice(*sound);
	luaL_setmetatable(L, "Voice");

	return 1;
}

int voice_gc(lua_State* L) {
	VoiceUD* ud = (VoiceUD*)luaL_checkudata(L, 1, "Voice");
	luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_sound);
	ud->voice.~Voice();

	return 0;
}

int voice_index(lua_State* L) {
	Audio::Voice* voice = (Audio::Voice*)luaL_checkudata(L, 1, "Voice");
	lua_Integer property = getProperty(L, &VoiceProperties, 2);

	switch (property) {
	case VOICE_PLAY:
		lua_pushcfunction(L, voice_play);
		break;
	case VOICE_STOP:
		lua_pushcfunction(L, voice_stop);
		break;
	case VOICE_VOLUME:
		lua_pushnumber(L, voice->getVolume());
		break;
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 1;
}

int voice_newindex(lua_State* L) {
	Audio::Voice* voice = (Audio::Voice*)luaL_checkudata(L, 1, "Voice");
	lua_Integer property = getProperty(L, &VoiceProperties, 2);

	switch (property) {
	case VOICE_VOLUME:
		f32 volume = luaL_checknumber(L, 3);
		voice->setVolume(volume);
		break;
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 0;
}

int luaopen_voice(lua_State* L) {
	static const PropertyMap properties[] = {
	    {"play", VOICE_PLAY}, {"stop", VOICE_STOP}, {"Volume", VOICE_VOLUME}, {NULL, NULL}};
	registerProperties(L, &VoiceProperties, properties);

	luaL_newmetatable(L, "Voice");

	lua_pushcfunction(L, voice_index);
	lua_setfield(L, -2, "__index");
	lua_pushcfunction(L, voice_newindex);
	lua_setfield(L, -2, "__newindex");
	lua_pushcfunction(L, voice_gc);
	lua_setfield(L, -2, "__gc");

	lua_pushcfunction(L, voice_new);

	return 1;
}

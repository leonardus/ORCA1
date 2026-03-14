#include <dolphin.h>
#include "lua/lua.h"
#include "lua/lauxlib.h"
#include "lua/lualib.h"
#include "audio.h"
#include "geometry.h"
#include "model.h"
#include "uielem.h"

struct PropertyMap {
	const char* lname;
	u32 cname;
};
void registerProperties(lua_State* L, void* regkey, const PropertyMap* pm);
lua_Integer getProperty(lua_State* L, void* regkey, lua_Integer index);

void vec3_new(lua_State* L, Geo::Vector3* v);
void vec2_new(lua_State* L, Geo::Vector2* v);

struct ModelUD {
	Model model;
	int ref_mesh;
	int ref_texture;
	int ref_animplayer;
};

struct VoiceUD {
	Audio::Voice voice;
	int ref_sound;
};
void initPCM(Audio::PCM* ud, u8* buffer, std::size_t size);

static struct AnimPlayerUD {
	AnimationPlayer player;
	int ref_anim;
	int ref_mesh;
};

int input_update(lua_State* L);

int camera_lookAt(lua_State* L);
int camera_setProjection(lua_State* L);
int camera_reset(lua_State* L);

struct UIElemUD {
	UIElem elem;
	int ref_texture;
};

int color_new(lua_State* L);
void color_new(lua_State* L, GXColor color);

int lighting_update(lua_State* L);
int lighting_reset(lua_State* L);

int luaopen_vec2(lua_State* L);
int luaopen_vec3(lua_State* L);
int luaopen_mesh(lua_State* L);
int luaopen_rawbuf(lua_State* L);
int luaopen_texture(lua_State* L);
int luaopen_sound(lua_State* L);
int luaopen_voice(lua_State* L);
int luaopen_animation(lua_State* L);
int luaopen_animationplayer(lua_State* L);
int luaopen_model(lua_State* L);
int luaopen_module(lua_State* L);
int luaopen_graphics(lua_State* L);
int luaopen_input(lua_State* L);
int luaopen_camera(lua_State* L);
int luaopen_uielem(lua_State* L);
int luaopen_color(lua_State* L);
int luaopen_lighting(lua_State* L);
void openAllBindings(lua_State* L);

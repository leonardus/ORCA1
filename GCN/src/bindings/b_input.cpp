#include <new>
#include "bindings.h"
#include "input.h"

static int input_getController(lua_State* L) {
	luaL_argexpected(L, lua_isinteger(L, 1), 1, "integer");
	const lua_Integer padIdx = lua_tointeger(L, 1);
	if (padIdx < 1 || padIdx > PAD_MAX_CONTROLLERS)
		luaL_error(L,
		           "Expected 0 < pad index <= %u (PAD_MAX_CONTROLLERS), got %d",
		           PAD_MAX_CONTROLLERS, padIdx);

	lua_getfield(L, LUA_REGISTRYINDEX, "INPUT_Controllers");
	lua_geti(L, -1, padIdx);

	return 1;
}

int input_update(lua_State* L) {
	static struct ButtonMap {
		u16 button;
		const char* name;
	};
	static const ButtonMap buttonMap[] = {{PAD_BUTTON_LEFT, "dpadLeft"},
	                                      {PAD_BUTTON_RIGHT, "dpadRight"},
	                                      {PAD_BUTTON_DOWN, "dpadDown"},
	                                      {PAD_BUTTON_UP, "dpadUp"},
	                                      {PAD_TRIGGER_Z, "triggerZ"},
	                                      {PAD_TRIGGER_R, "triggerRightBool"},
	                                      {PAD_TRIGGER_L, "triggerLeftBool"},
	                                      {PAD_BUTTON_A, "A"},
	                                      {PAD_BUTTON_B, "B"},
	                                      {PAD_BUTTON_X, "X"},
	                                      {PAD_BUTTON_Y, "Y"},
	                                      {PAD_BUTTON_START, "start"},
	                                      {NULL, NULL}};

	lua_getfield(L, LUA_REGISTRYINDEX, "INPUT_Controllers");
	for (lua_Integer i = 1; i <= 4; i++) {
		const PADStatus* const controller = Input::status + (i - 1);
		lua_geti(L, -1, i);

		lua_pushinteger(L, controller->stickX);
		lua_setfield(L, -2, "stickX");
		lua_pushinteger(L, controller->stickY);
		lua_setfield(L, -2, "stickY");
		lua_pushinteger(L, controller->substickX);
		lua_setfield(L, -2, "substickX");
		lua_pushinteger(L, controller->substickY);
		lua_setfield(L, -2, "substickY");
		lua_pushinteger(L, controller->triggerLeft);
		lua_setfield(L, -2, "triggerLeftAnalog");
		lua_pushinteger(L, controller->triggerRight);
		lua_setfield(L, -2, "triggerRightAnalog");
		lua_pushinteger(L, controller->analogA);
		lua_setfield(L, -2, "analogA");
		lua_pushinteger(L, controller->analogB);
		lua_setfield(L, -2, "analogB");
		lua_pushboolean(L, Input::isConnected((Input::Controller)(i - 1)));
		lua_setfield(L, -2, "isConnected");

		for (const ButtonMap* map = buttonMap; map->name; map++) {
			lua_pushboolean(L, (controller->button & map->button) != 0);
			lua_setfield(L, -2, map->name);
		}

		lua_pop(L, 1);
	}

	return 0;
}

static const luaL_Reg inputlib_f[] = {{"getController", input_getController},
                                      {"update", input_update},
                                      {NULL, NULL}};

int luaopen_input(lua_State* L) {
	lua_settop(L, 0);
	luaL_newlib(L, inputlib_f); // Input

	lua_newtable(L); // Registry.INPUT_Controllers
	lua_pushvalue(L, -1);
	lua_setfield(L, LUA_REGISTRYINDEX, "INPUT_Controllers");

	lua_newtable(L); // Input.Controllers[]
	lua_pushvalue(L, -1);
	lua_setfield(L, 1, "Controllers");

	for (lua_Integer i = 1; i <= 4; i++) {
		lua_newtable(L); // One game pad

		lua_newtable(L); // metatable
		lua_pushinteger(L, i);
		lua_setfield(L, -2, "id");
		lua_pushstring(L, "Controller");
		lua_setfield(L, -2, "__name");
		lua_pushboolean(L, 0);
		lua_setfield(L, -2, "__metatable");
		lua_setmetatable(L, -2);

		lua_pushvalue(L, -1);
		lua_seti(L, 2, i); // Registry.INPUT_Controllers
		lua_seti(L, 3, i); // Input.Controllers[]
	}

	lua_pop(L, 2);

	return 1;
}

#include <new>
#include "bindings.h"
#include "render.h"

static enum { CAM_POS, CAM_UP, CAM_TARGET, CAM_FOV, CAM_ASPECT, CAM_CNEAR, CAM_CFAR } CameraProperties;

int camera_index(lua_State* L) {
	lua_Integer property = getProperty(L, &CameraProperties, 2);

	Render3D::CameraState camera = Render3D::getCameraState();

	switch (property) {
	case CAM_POS:
		vec3_new(L, &(Geo::Vector3)camera.position);
		break;
	case CAM_UP:
		vec3_new(L, &(Geo::Vector3)camera.up);
		break;
	case CAM_TARGET:
		vec3_new(L, &(Geo::Vector3)camera.target);
		break;
	case CAM_FOV:
		lua_pushnumber(L, camera.fov);
		break;
	case CAM_ASPECT:
		lua_pushnumber(L, camera.aspectRatio);
		break;
	case CAM_CNEAR:
		lua_pushnumber(L, camera.clipNear);
		break;
	case CAM_CFAR:
		lua_pushnumber(L, camera.clipFar);
		break;
	default:
		luaL_argerror(L, 2, "no such property");
	}
	return 1;
}

int camera_lookAt(lua_State* L) {
	Geo::Vector3* camPos = (Geo::Vector3*)luaL_checkudata(L, 1, "Vector3");
	Geo::Vector3* up = (Geo::Vector3*)luaL_checkudata(L, 2, "Vector3");
	Geo::Vector3* target = (Geo::Vector3*)luaL_checkudata(L, 3, "Vector3");

	Render3D::aimCamera((Point3d*)camPos, (Vec*)up, (Point3d*)target);

	return 0;
}

int camera_setProjection(lua_State* L) {
	f32 fov = luaL_checknumber(L, 1);
	f32 aspectRatio = luaL_checknumber(L, 2);
	f32 nearClippingPlane = luaL_checknumber(L, 3);
	f32 farClippingPlane = luaL_checknumber(L, 4);

	Render3D::setProjection(fov, aspectRatio, nearClippingPlane, farClippingPlane);

	return 0;
}

int camera_reset(lua_State* L) {
	Render3D::resetCamera();
	Render3D::resetProjection();

	return 0;
}

static const luaL_Reg cameralib_f[] = {
    {"lookAt", camera_lookAt}, {"setProjection", camera_setProjection}, {"reset", camera_reset}, {NULL, NULL}};

int luaopen_camera(lua_State* L) {
	static const PropertyMap properties[] = {
	    {"Position", CAM_POS},       {"UpVector", CAM_UP},    {"Target", CAM_TARGET}, {"FOV", CAM_FOV},
	    {"AspectRatio", CAM_ASPECT}, {"ClipNear", CAM_CNEAR}, {"ClipFar", CAM_CFAR},  {NULL, NULL}};
	registerProperties(L, &CameraProperties, properties);

	luaL_newlib(L, cameralib_f);

	luaL_newmetatable(L, "Camera");
	lua_pushcfunction(L, camera_index);
	lua_setfield(L, -2, "__index");
	lua_setmetatable(L, -2);

	lua_pushcfunction(L, camera_reset);
	lua_call(L, 0, 0);

	return 1;
}

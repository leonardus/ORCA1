#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dolphin.h>
#include "geometry.h"
#include "mem.h"

const f32 M_PI = 3.14159265358979323846F;
extern Mem::StackAllocator* g_stackMRAM;

Geo::Vector3::Vector3(void) : x(0.0F), y(0.0F), z(0.0F) {}

Geo::Vector3::Vector3(Vec v) : x(v.x), y(v.y), z(v.z) {}

Geo::Vector3::Vector3(f32 x, f32 y, f32 z) : x(x), y(y), z(z) {}

Geo::Quaternion::Quaternion(Geo::Vector3 rotation) {
	// degrees to radians
	rotation.x = rotation.x * (M_PI / 180.0F);
	rotation.y = rotation.y * (M_PI / 180.0F);
	rotation.z = rotation.z * (M_PI / 180.0F);

	// https://en.wikipedia.org/wiki/Conversion_between_quaternions_and_Euler_angles
	f32 cx = cos(rotation.x * 0.5F);
	f32 sx = sin(rotation.x * 0.5F);
	f32 cy = cos(rotation.y * 0.5F);
	f32 sy = sin(rotation.y * 0.5F);
	f32 cz = cos(rotation.z * 0.5F);
	f32 sz = sin(rotation.z * 0.5F);
	this->x = sx * cy * cz - cx * sy * sz;
	this->y = cx * sy * cz + sx * cy * sz;
	this->z = cx * cy * sz - sx * sy * cz;
	this->w = cx * cy * cz + sx * sy * sz;
}

Geo::Vector2::Vector2(void) : x(0.0F), y(0.0F) {}
Geo::Vector2::Vector2(f32 x, f32 y) : x(x), y(y) {}

Geo::Quaternion::Quaternion(f32 x, f32 y, f32 z, f32 w) : x(x), y(y), z(z), w(w) {}

Geo::Quaternion::Quaternion(void) : x(0), y(0), z(0), w(0) {}

Qtrn Geo::Quaternion::native(void) const { return (Qtrn){this->x, this->y, this->z, this->w}; }

void Geo::Mesh::init(const u8* buffer) {
	bool isSkinned;
	u16 tmp_numIndices = 0;
	u16 tmp_numVertices = 0;
	memcpy(&isSkinned, buffer + 0x04, sizeof(bool));
	memcpy(&tmp_numIndices, buffer + 0x05, sizeof(u16));
	memcpy(&tmp_numVertices, buffer + 0x07, sizeof(u16));
	this->numIndices = (size_t)tmp_numIndices;
	this->numVertices = (size_t)tmp_numVertices;

	const size_t HEADER_SIZE = 9;
	const size_t SKINNING_SIZE = sizeof(f32) * 3 + sizeof(u8) * 4;
	const size_t GEO_SIZE = sizeof(f32) * 8;
	const size_t VTX_SIZE = isSkinned ? GEO_SIZE + SKINNING_SIZE : GEO_SIZE;

	this->indices = (u16*)g_stackMRAM->alloc(sizeof(u16) * (this->numIndices), STACK_SIDE_LEFT);
	this->normals = (Geo::Vector3*)g_stackMRAM->alloc(sizeof(Geo::Vector3) * (this->numVertices), STACK_SIDE_LEFT);
	this->pos = (Geo::Vertex*)g_stackMRAM->alloc(sizeof(Geo::Vertex) * (this->numVertices), STACK_SIDE_LEFT);
	this->uvs = (Geo::UV*)g_stackMRAM->alloc(sizeof(Geo::UV) * (this->numVertices), STACK_SIDE_LEFT);
	if (isSkinned) {
		this->skin =
		    (Geo::VertexSkin*)g_stackMRAM->alloc(sizeof(Geo::VertexSkin) * (this->numVertices), STACK_SIDE_LEFT);
	} else {
		this->skin = NULL;
	}

	memcpy(this->indices, buffer + HEADER_SIZE, sizeof(u16) * (this->numIndices));

	const u8* vtxStart = buffer + HEADER_SIZE + sizeof(u16) * (this->numIndices);
	for (size_t i = 0; i < (this->numVertices); i++) {
		const u8* base = (u8*)(vtxStart + i * VTX_SIZE);

		memcpy(&(this->normals[i].x), base + sizeof(f32) * 0, sizeof(f32));
		memcpy(&(this->normals[i].y), base + sizeof(f32) * 1, sizeof(f32));
		memcpy(&(this->normals[i].z), base + sizeof(f32) * 2, sizeof(f32));

		memcpy(&(this->pos[i].x), base + sizeof(f32) * 3, sizeof(f32));
		memcpy(&(this->pos[i].y), base + sizeof(f32) * 4, sizeof(f32));
		memcpy(&(this->pos[i].z), base + sizeof(f32) * 5, sizeof(f32));

		memcpy(&(this->uvs[i].u), base + sizeof(f32) * 6, sizeof(f32));
		memcpy(&(this->uvs[i].v), base + sizeof(f32) * 7, sizeof(f32));

		if (isSkinned) {
			memcpy(&(this->skin[i].weights), base + sizeof(f32) * 8, sizeof(f32) * 3);
			memcpy(&(this->skin[i].joints), base + sizeof(f32) * 11, sizeof(u8) * 4);
		}
	}

	this->flush();
}

Geo::Mesh::Mesh(const File& file) { this->init((u8*)file.getContents()); }

Geo::Mesh::Mesh(const char* filename) {
	void* freeTo = g_stackMRAM->getTop(STACK_SIDE_RIGHT);
	File file(filename);
	this->init((u8*)file.getContents());
	g_stackMRAM->freeTo(freeTo, STACK_SIDE_RIGHT);
}

Geo::Mesh::Mesh(void* buffer) { this->init((u8*)buffer); }

size_t Geo::Mesh::getNumIndices(void) { return this->numIndices; }

size_t Geo::Mesh::getNumVertices(void) { return this->numVertices; }

void Geo::Mesh::flush(void) const {
	DCFlushRange((void*)(this->indices), this->numIndices * sizeof(u16));
	DCFlushRange((void*)(this->normals), this->numVertices * sizeof(Geo::Vector3));
	DCFlushRange((void*)(this->pos), this->numVertices * sizeof(Geo::Vertex));
	DCFlushRange((void*)(this->uvs), this->numVertices * sizeof(Geo::UV));
}

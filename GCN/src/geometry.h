#include <dolphin.h>
#include "filesystem.h"
#include "texture.h"

namespace Geo {
class Quaternion;

struct Vector3 {
	f32 x;
	f32 y;
	f32 z;

	Vector3(void);
	Vector3(Vec v);
	Vector3(f32 x, f32 y, f32 z);
	inline Vec native(void) const { return (Vec){this->x, this->y, this->z}; }
	inline Vector3 operator+(const Vector3& other) const {
		return Vector3(this->x + other.x, this->y + other.y, this->z + other.z);
	}
	inline Vector3 operator-(const Vector3& other) const {
		return Vector3(this->x - other.x, this->y - other.y, this->z - other.z);
	}
	inline Vector3 operator*(const f32 scale) const {
		return Vector3(this->x * scale, this->y * scale, this->z * scale);
	}
	inline Vector3 operator*(Mtx m) const {
		Vec result;
		MTXMultVec(m, &(this->native()), &result);
		return Vector3(result);
	}
	inline Vector3 operator/(const f32 scale) const {
		return Vector3(this->x / scale, this->y / scale, this->z / scale);
	}
	inline Vector3 lerp(const Vector3& other, const f32 alpha) const {
		const Vector3 delta = other - *this;
		const f32 x = this->x + delta.x * alpha;
		const f32 y = this->y + delta.y * alpha;
		const f32 z = this->z + delta.z * alpha;
		return Geo::Vector3(x, y, z);
	}
};

struct Vector2 {
	f32 x;
	f32 y;

	Vector2(void);
	Vector2(f32 x, f32 y);
	inline Vector2 operator+(const Vector2& other) { return Vector2(this->x + other.x, this->y + other.y); }
	inline Vector2 operator-(const Vector2& other) { return Vector2(this->x - other.x, this->y - other.y); }
	inline Vector2 operator*(const f32 scale) { return Vector2(this->x * scale, this->y * scale); }
	inline Vector2 operator/(const f32 scale) { return Vector2(this->x / scale, this->y / scale); }
};

typedef Vector3 Vertex;

class Quaternion {
  public:
	Quaternion(f32 x, f32 y, f32 z, f32 w);
	Quaternion(Vector3 rotation);
	Quaternion(void);
	Qtrn native(void) const;

  private:
	f32 x;
	f32 y;
	f32 z;
	f32 w;
};

struct UV {
	f32 u;
	f32 v;
};

struct VertexSkin {
	f32 weights[3];
	u8 joints[4];
};

class Mesh {
  public:
	Mesh(const File& file);
	Mesh(const char* filename);
	Mesh(void* buffer);
	size_t getNumJoints(void);
	size_t getNumIndices(void);
	size_t getNumVertices(void);
	void flush(void) const;

	u16* indices;
	Vector3* normals;
	Vertex* pos;
	UV* uvs;
	VertexSkin* skin;

  private:
	void init(const u8* buffer);

	u8 numJoints;
	size_t numIndices;
	size_t numVertices;
};
} // namespace Geo

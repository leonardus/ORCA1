#include <dolphin.h>
#include "render.h"

static Render3D::CameraState g_Camera;

void Render3D::init(void) {
	Render3D::resetCamera();
	Render3D::resetProjection();

	GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
	GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
	GXSetNumTexGens(1);
	GXSetNumChans(1);
	GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
	GXSetColorUpdate(GX_TRUE);
	GXSetAlphaUpdate(GX_TRUE);
	GXSetChanAmbColor(GX_COLOR0A0, (const GXColor){96, 96, 96, 255});
	GXSetChanMatColor(GX_COLOR0A0, Render::Colors::white);
}

void Render3D::beginFrame(void) {
	GXSetCurrentMtx(GX_PNMTX0);
	GXSetProjection(g_Camera.projMtx3D, GX_PERSPECTIVE);
}

Render3D::CameraState Render3D::getCameraState(void) { return g_Camera; }

void Render3D::aimCamera(Point3d* camPos, Vec* up, Point3d* target) {
	MTXLookAt(g_Camera.v3D, camPos, up, target);
	memcpy(&g_Camera.position, camPos, sizeof(Point3d));
	memcpy(&g_Camera.up, up, sizeof(Vec));
	memcpy(&g_Camera.target, target, sizeof(Point3d));
}

void Render3D::resetCamera(void) { Render3D::aimCamera(&(Point3d){0, 0, 0}, &(Vec){0, 1, 0}, &(Point3d){0, 0, -1}); }

void Render3D::setProjection(f32 fov, f32 aspectRatio, f32 clipNear, f32 clipFar) {
	MTXPerspective(g_Camera.projMtx3D, fov, aspectRatio, clipNear, clipFar);
	g_Camera.fov = fov;
	g_Camera.aspectRatio = aspectRatio;
	g_Camera.clipNear = clipNear;
	g_Camera.clipFar = clipFar;
}

void Render3D::resetProjection(void) {
	Render3D::setProjection(70.0F, (f32)Render::getFbWidth() / (f32)Render::getEfbHeight(), 1.0F, 2000.0F);
}

void Render3D::draw(Model& model) {
	Mtx mod;
	MTXConcat(model.getRotMtx(), model.getScaleMtx(), mod);
	MTXConcat(model.getPosMtx(), mod, mod);

	Geo::Mesh* mesh = model.mesh;

	GXClearVtxDesc();
	GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
	GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
	GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
	GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);

	Geo::Vertex* posArr = model.animationPlayer == NULL ? mesh->pos : model.animationPlayer->getXfPos();
	GXSetArray(GX_VA_POS, posArr, sizeof(f32) * 3);
	GXSetArray(GX_VA_NRM, mesh->normals, sizeof(f32) * 3);
	GXSetArray(GX_VA_TEX0, mesh->uvs, sizeof(f32) * 2);

	Mtx mv;
	MTXConcat(g_Camera.v3D, mod, mv);

	// normal matrix must be inverse transpose of modelview matrix
	Mtx mIT;
	MTXCopy(mv, mIT);
	MTXInverse(mIT, mIT);
	MTXTranspose(mIT, mIT);

	GXLoadPosMtxImm(mv, GX_PNMTX0);
	GXLoadNrmMtxImm(mIT, GX_PNMTX0);
	GXLoadTexObj((model.texture)->getTexObj(), GX_TEXMAP0);

	GXBegin(GX_TRIANGLES, GX_VTXFMT0, mesh->getNumIndices());
	for (size_t i = 0; i < mesh->getNumIndices(); i++) {
		GXPosition1x16(mesh->indices[i]);
		GXNormal1x16(mesh->indices[i]);
		GXColor4u8(255, 255, 255, 255);
		GXTexCoord1x16(mesh->indices[i]);
	}
	GXEnd();
}

#include <cstddef>
#include "anim.h"
#include "render.h"
#include "geometry.h"
#include "mem.h"

static const std::size_t FIFO_SIZE_KB = 128; // TODO detect FIFO overflow
static void* g_XFB1;
static void* g_XFB2;
static GXRenderModeObj rmode = GXNtsc480Int;

u16 Render::getFbWidth(void) { return rmode.fbWidth; }
u16 Render::getEfbHeight(void) { return rmode.efbHeight; }
u16 Render::getXfbHeight(void) { return rmode.xfbHeight; }

void Render::init(void) {
	void* FIFOBase = Mem::arenaAlloc(1024 * FIFO_SIZE_KB);
	GXInit(FIFOBase, 1024 * FIFO_SIZE_KB);

	VIInit();
	rmode.viWidth = 704;
	VIConfigure(&rmode);
	GXSetViewport(0.0F, 0.0F, rmode.fbWidth, rmode.efbHeight, 0.0F, 1.0F);
	std::size_t szXFB = 2 * VIPadFrameBufferWidth((rmode.fbWidth)) * (rmode.xfbHeight);
	g_XFB1 = Mem::arenaAlloc(szXFB);
	g_XFB2 = Mem::arenaAlloc(szXFB);
	VISetNextFrameBuffer(g_XFB1);
	VIFlush();

	f32 yScale = GXGetYScaleFactor(rmode.efbHeight, rmode.xfbHeight);
	GXSetDispCopyYScale(yScale);
	GXSetDispCopySrc(0, 0, rmode.fbWidth, rmode.xfbHeight);
	GXSetDispCopyDst(rmode.fbWidth, rmode.xfbHeight);

	GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);

	// 3D objects
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

	// 2D images
	GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
	GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
	GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

	// basic 2D shapes
	GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
	GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);

	GXSetCopyClear(Render::Colors::black, 0x00FFFFFF);
	Render::resetTEV();
	Render3D::init();
	Render2D::init();
}

void Render::resetTEV(void) {
	GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
	GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
}

void Render::beginFrame(void) {
	GXInvalidateVtxCache();
	GXInvalidateTexAll();
}

void Render::endFrame(void) {
	void* backBuffer = VIGetNextFrameBuffer() == g_XFB1 ? g_XFB2 : g_XFB1;
	GXCopyDisp(backBuffer, GX_TRUE);
	GXDrawDone();
	VISetNextFrameBuffer(backBuffer);
	VISetBlack(FALSE);
	VIFlush();
}

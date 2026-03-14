#include "render.h"
#include "mem.h"

static Mtx44 ortho;
static OSFontHeader* fontData;

void Render2D::init(void) {
	Mtx identity;
	MTXIdentity(identity);
	GXLoadPosMtxImm(identity, GX_PNMTX1);

	fontData = (OSFontHeader*)Mem::arenaAlloc(OS_FONT_SIZE_ANSI);
	OSInitFont(fontData);

	MTXOrtho(ortho,
	         0.0F,                        // f32 t (top)
	         (f32)Render::getEfbHeight(), // f32 b (bottom)
	         0.0F,                        // f32 l (left)
	         (f32)Render::getFbWidth(),   // f32 r (right)
	         0.0F,                        // f32 n (near clipping plane)
	         1.0F                         // f32 f (far clipping plane)
	);
}

void Render2D::beginFrame(void) {
	GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
	GXSetProjection(ortho, GX_ORTHOGRAPHIC);
	GXSetCurrentMtx(GX_PNMTX1);
}

void Render2D::drawRect(f32 x, f32 y, f32 width, f32 height, u8 r, u8 g, u8 b, u8 a) {
	GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);

	GXClearVtxDesc();
	GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
	GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);

	GXBegin(GX_QUADS, GX_VTXFMT2, 4);
	GXPosition3f32(x, y, 0);
	GXColor4u8(r, g, b, a);

	GXPosition3f32(x + width, y, 0);
	GXColor4u8(r, g, b, a);

	GXPosition3f32(x + width, y + height, 0);
	GXColor4u8(r, g, b, a);

	GXPosition3f32(x, y + height, 0);
	GXColor4u8(r, g, b, a);
	GXEnd();

	Render::resetTEV();
}

void Render2D::draw(const UIElem& elem) {
	GXLoadTexObj(elem.texture->getTexObj(), GX_TEXMAP0);
	GXClearVtxDesc();
	GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
	GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
	GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);

	GXBegin(GX_QUADS, GX_VTXFMT1, 4);

	GXPosition3f32(elem.position.x, elem.position.y, 0.0F);
	GXColor4u8(255, 255, 255, 255);
	GXTexCoord2f32(0.0F, 0.0F);

	GXPosition3f32(elem.position.x + elem.size.x, elem.position.y, 0.0F);
	GXColor4u8(255, 255, 255, 255);
	GXTexCoord2f32(1.0F, 0.0F);

	GXPosition3f32(elem.position.x + elem.size.x, elem.position.y + elem.size.y, 0.0F);
	GXColor4u8(255, 255, 255, 255);
	GXTexCoord2f32(1.0F, 1.0F);

	GXPosition3f32(elem.position.x, elem.position.y + elem.size.y, 0.0F);
	GXColor4u8(255, 255, 255, 255);
	GXTexCoord2f32(0.0F, 1.0F);

	GXEnd();
}

void Render2D::drawText(const char* text, f32 pos_x, f32 pos_y, f32 scale) {
	void* fontImage;
	s32 x, y;
	s32 width;
	u16 height = fontData->cellHeight;
	GXTexObj texObj;
	OSGetFontTexture(text, &fontImage, &x, &y, &width);
	GXInitTexObj(&texObj,
	             fontImage,             // void* start of texture data
	             fontData->sheetWidth,  // u16 width
	             fontData->sheetHeight, // u16 height
	             GX_TF_I4, GX_REPEAT, GX_REPEAT, GX_FALSE);
	GXLoadTexObj(&texObj, GX_TEXMAP0);

	GXClearVtxDesc();
	GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
	GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
	GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);

	f32 x_init = pos_x;
	for (size_t i = 0; i < strlen(text); i++) {
		if (text[i] == '\n') {
			pos_y += height * scale;
			pos_x = x_init;
			continue;
		}

		OSGetFontTexture(text + i, &fontImage, &x, &y, &width);

		GXBegin(GX_QUADS, GX_VTXFMT1, 4);
		GXPosition3f32(pos_x, pos_y, 0.0F);
		GXColor4u8(255, 255, 255, 255);
		GXTexCoord2f32((f32)x / (f32)fontData->sheetWidth, (f32)y / (f32)fontData->sheetHeight);

		GXPosition3f32(pos_x + width * scale, pos_y, 0.0F);
		GXColor4u8(255, 255, 255, 255);
		GXTexCoord2f32(((f32)x + (f32)width) / (f32)fontData->sheetWidth, (f32)y / (f32)fontData->sheetHeight);

		GXPosition3f32(pos_x + width * scale, pos_y + height * scale, 0.0F);
		GXColor4u8(255, 255, 255, 255);
		GXTexCoord2f32(((f32)x + (f32)width) / (f32)fontData->sheetWidth,
		               ((f32)y + (f32)height) / (f32)fontData->sheetHeight);

		GXPosition3f32(pos_x, pos_y + height * scale, 0.0F);
		GXColor4u8(255, 255, 255, 255);
		GXTexCoord2f32((f32)x / (f32)fontData->sheetWidth, ((f32)y + (f32)height) / (f32)fontData->sheetHeight);
		GXEnd();

		pos_x += width * scale;
	}
}

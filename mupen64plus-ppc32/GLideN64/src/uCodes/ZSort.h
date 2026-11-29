#ifndef ZSORT_H
#define ZSORT_H

// Overlaid on DMEM, see N64_WORD* in Types.h
struct zSortVDest{
	N64_WORD2(s16 sy, s16 sx);
	s32 invw;
	N64_WORD2(s16 yi, s16 xi);
	N64_WORD3(s16 wi, u8 fog, u8 cc);
};

typedef f32 M44[4][4];

void ZSort_Init();
void ZSort_RDPCMD( u32, u32 _w1 );
int Calc_invw( int _w );

#endif // ZSORT_H

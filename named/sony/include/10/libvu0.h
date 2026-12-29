#ifndef LIBVU0_H
#define LIBVU0_H
typedef float sceVu0FVECTOR[4];
typedef float sceVu0FMATRIX[4][4];
void sceVu0ScaleVector(sceVu0FVECTOR dst, sceVu0FVECTOR src, float scale);
void sceVu0Normalize(sceVu0FVECTOR dst, sceVu0FVECTOR src);
void sceVu0TransposeMatrix(sceVu0FMATRIX dst, sceVu0FMATRIX src);
#endif

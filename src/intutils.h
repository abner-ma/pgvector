#ifndef INTUTILS_H
#define INTUTILS_H

#include <math.h>

#include "intvec.h"

extern float (*IntvecL2SquaredDistance) (int dim, int8 * ax, int8 * bx);
extern float (*IntvecInnerProduct) (int dim, int8 * ax, int8 * bx);
extern double (*IntvecCosineSimilarity) (int dim, int8 * ax, int8 * bx);
extern float (*IntvecL1Distance) (int dim, int8 * ax, int8 * bx);

void		IntvecInit(void);

#endif

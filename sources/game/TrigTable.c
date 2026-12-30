/* sine, cosine and arc tangent from tables, in degrees */
#include <Types.h>
#include <math.h>
#if EV_VER <= 100
#include <stdlib.h>
#endif

#include "ev.h"

#define kAtanTableSize 1024

long double sinTable[kFullCircle];
long double cosTable[kFullCircle];
long double tanTable[kFullCircle];
long double trigResult;
short atanTable[kAtanTableSize];

// FUNCTION: EV 0x10060390
void BuildTrigTable(void)
{
#if EV_VER <= 100
    short i;
#else
    long i;
#endif
    double rad;
    double x;
    double deg;
#if EV_VER <= 100
    double unused, unused2;
#else
    double unused;
#endif

    for (i = 0; i <= kFullCircle - 1; i++) {
        rad = 0.01745329 * i;
        sinTable[i] = (long double)sin(rad);
        cosTable[i] = (long double)cos(rad);
        tanTable[i] = (long double)tan(rad);
    }

    for (i = 0; i <= kAtanTableSize - 1; i++) {
        x = 0.01 * i;
        deg = atan(x);
        deg *= 57.2957795;
        atanTable[i] = deg;
    }
}

// FUNCTION: EV 0x100604B4
void TableSin(short angle)
{
    while (angle < 0)
        angle += kFullCircle;
    while (angle >= kFullCircle)
        angle -= kFullCircle;
    trigResult = sinTable[angle];
}

// FUNCTION: EV 0x100604F4
void TableCos(short angle)
{
    while (angle < 0)
        angle += kFullCircle;
    while (angle >= kFullCircle)
        angle -= kFullCircle;
    trigResult = cosTable[angle];
}

// FUNCTION: EV 0x10060534
#if EV_VER <= 100
short TableArcTan(short x, short y)
{
    short ang;
    long double ratio, dx, dy;
    short unused[7];

    dx = x;
    dy = y;
    if (abs(x) < abs(y))
        ratio = LongDoubleAbs(dx / dy);
    else
        ratio = LongDoubleAbs(dy / dx);
    ang = abs(atanTable[(short)(100 * ratio)]); /* BUG: no bound; a steep angle reads past the table */
    if (abs(x) < abs(y))
        ang = 90 - ang;
    if (x >= 0 && y >= 0)
        ang = ang;
    if (x < 0 && y >= 0)
        ang = kHalfCircle - ang;
    if (x < 0 && y < 0)
        ang += kHalfCircle;
    if (x >= 0 && y < 0)
        ang = -ang;
    ang -= 90;
    while (ang >= kFullCircle)
        ang -= kFullCircle;
    while (ang < 0)
        ang += kFullCircle;
    return ang;
}
#else
short TableArcTan(long double x, long double y)
{
    long double ratio;
    short idx;
    short ang;
    long double unused;

    if (LongDoubleAbs(x) < LongDoubleAbs(y))
        ratio = LongDoubleAbs(x / y);
    else
        ratio = LongDoubleAbs(y / x);
    idx = 100 * ratio;
    if (idx < 0)
        idx = 0;
    if (idx > kAtanTableSize - 1)
        idx = kAtanTableSize - 1;
    ang = atanTable[idx];
    if (ang < 0)
        ang = -ang;
    if (LongDoubleAbs(x) < LongDoubleAbs(y))
        ang = 90 - ang;
    if (x >= 0.0f && y >= 0.0f)
        ang = ang;
    if (x < 0.0f && y >= 0.0f)
        ang = kHalfCircle - ang;
    if (x < 0.0f && y < 0.0f)
        ang += kHalfCircle;
    if (x >= 0.0f && y < 0.0f)
        ang = -ang;
    ang -= 90;
    if (ang < 0)
        ang += kFullCircle;
    if (ang >= kFullCircle)
        ang -= kFullCircle;
    return ang;
}
#endif

// The unit vectors along the axes. Working names.
#ifndef GAME_UNIT_AXES_H
#define GAME_UNIT_AXES_H

#include <ni/NiPoint3.h>

extern const NiPoint3 g_kUnitX;         // 0x007de690: (1, 0, 0)
extern const NiPoint3 g_kHeadingAxis;   // 0x007de6a4: (0, 1, 0), the direction of heading 0
extern const NiPoint3 g_kVfxUpAxis;     // 0x007de6c0: (0, 0, 1)
extern const NiPoint3 g_kUnitAll;       // 0x007de6e0: (1, 1, 1)

#endif // GAME_UNIT_AXES_H

#pragma once

#include <math.h>

inline int32 Rat32_Round_Int32(rat32 Rat32) {
	int32 Round = (int32)(Rat32 + 0.5f);
	return Round;
}

inline int32 Rat32_Round_Nat32(rat32 Rat32) {
	nat32 Round = (nat32)(Rat32 + 0.5f);
	return Round;
}
// TODO: Implement math functions without <math.h>.
inline int32 Rat32_Floor_Int32(rat32 Rat32) {
	int32 Floor = (int32)(floorf(Rat32));
	return Floor;
}

inline rat32 Sin(rat32 T) {
	rat32 Sin = sinf(T); 
	return Sin;
}

inline rat32 Cos(rat32 T) {
	rat32 Cos = cosf(T);
	return Cos;
}

inline rat32 Tan(rat32 T) {
	rat32 Tan = tanf(T);
	return Tan;
}

inline rat32 ATan(rat32 T) {
	rat32 ATan = atanf(T);
	return ATan;
}

inline rat32 ATan2(rat32 Y, rat32 X) {
	rat32 ATan2 = atan2f(Y, X);
	return Atan2;
}

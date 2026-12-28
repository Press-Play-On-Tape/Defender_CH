#pragma once

#include <stdint.h>

// -----------------------------------------------------------------------------
//  The part of the Arduboy's FixedPoints library the game uses: SQ15x16, a
//  number with 16 bits after the point. Written with constants (0.94, 0.5f) it
//  is worked out by the compiler, so no floating point is left in the game.
// -----------------------------------------------------------------------------

class SQ15x16 {

    private:

        int32_t value = 0;

        struct Raw {};
        constexpr SQ15x16(Raw, int32_t v) : value(v) {}

    public:

        constexpr SQ15x16() {}
        constexpr SQ15x16(int v) : value(static_cast<int32_t>(v) * 65536) {}
        constexpr SQ15x16(double v) : value(static_cast<int32_t>(v * 65536.0)) {}

        constexpr int16_t getInteger() const                { return static_cast<int16_t>(value >> 16); }      // rounds down

        friend constexpr SQ15x16 operator+(SQ15x16 a, SQ15x16 b)    { return SQ15x16(Raw(), a.value + b.value); }
        friend constexpr SQ15x16 operator-(SQ15x16 a, SQ15x16 b)    { return SQ15x16(Raw(), a.value - b.value); }
        friend constexpr SQ15x16 operator*(SQ15x16 a, SQ15x16 b)    { return SQ15x16(Raw(), static_cast<int32_t>((static_cast<int64_t>(a.value) * b.value) >> 16)); }
        constexpr SQ15x16 operator-() const                         { return SQ15x16(Raw(), -value); }

        constexpr SQ15x16 over(int d) const                         { return SQ15x16(Raw(), value / d); }       // a / d, d a whole number

        SQ15x16 &operator+=(SQ15x16 b)                              { value += b.value; return *this; }
        SQ15x16 &operator-=(SQ15x16 b)                              { value -= b.value; return *this; }

        friend constexpr bool operator<(SQ15x16 a, SQ15x16 b)       { return a.value < b.value; }
        friend constexpr bool operator>(SQ15x16 a, SQ15x16 b)       { return a.value > b.value; }
        friend constexpr bool operator<=(SQ15x16 a, SQ15x16 b)      { return a.value <= b.value; }
        friend constexpr bool operator>=(SQ15x16 a, SQ15x16 b)      { return a.value >= b.value; }

};

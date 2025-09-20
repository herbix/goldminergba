#ifndef _INFRA_MATH_H_
#define _INFRA_MATH_H_

#include <tonc.h>

class Fixed {
    public:
        Fixed() : value(0) {}
        Fixed(const s32 value) : value(int2fx(value)) {}
        Fixed(const float value) : value(float2fx(value)) {}
        static Fixed from_FIXED(const FIXED value) { return Fixed(value, true); }
        operator float() const { return fx2float(value); }
        operator s32() const { return fx2int(value); }

        Fixed operator+(const Fixed other) const { return Fixed(fxadd(value, other.value), true); }
        Fixed operator+(const s32 other) const { return Fixed(fxadd(value, int2fx(other)), true); }
        Fixed operator+(const float other) const { return Fixed(fxadd(value, float2fx(other)), true); }
        friend Fixed operator+(const s32 other, const Fixed self) { return Fixed(fxadd(int2fx(other), self.value), true); }
        friend Fixed operator+(const float other, const Fixed self) { return Fixed(fxadd(float2fx(other), self.value), true); }

        Fixed operator-(const Fixed other) const { return Fixed(fxsub(value, other.value), true); }
        Fixed operator-(const s32 other) const { return Fixed(fxsub(value, int2fx(other)), true); }
        Fixed operator-(const float other) const { return Fixed(fxsub(value, float2fx(other)), true); }
        friend Fixed operator-(const s32 other, const Fixed self) { return Fixed(fxsub(int2fx(other), self.value), true); }
        friend Fixed operator-(const float other, const Fixed self) { return Fixed(fxsub(float2fx(other), self.value), true); }

        Fixed operator*(const Fixed other) const { return Fixed(fxmul(value, other.value), true); }
        Fixed operator*(const s32 other) const { return Fixed(fxmul(value, int2fx(other)), true); }
        Fixed operator*(const float other) const { return Fixed(fxmul(value, float2fx(other)), true); }
        friend Fixed operator*(const s32 other, const Fixed self) { return Fixed(fxmul(int2fx(other), self.value), true); }
        friend Fixed operator*(const float other, const Fixed self) { return Fixed(fxmul(float2fx(other), self.value), true); }

        Fixed operator/(const Fixed other) const { return Fixed(fxdiv(value, other.value), true); }
        Fixed operator/(const s32 other) const { return Fixed(fxdiv(value, int2fx(other)), true); }
        Fixed operator/(const float other) const { return Fixed(fxdiv(value, float2fx(other)), true); }
        friend Fixed operator/(const s32 other, const Fixed self) { return Fixed(fxdiv(int2fx(other), self.value), true); }
        friend Fixed operator/(const float other, const Fixed self) { return Fixed(fxdiv(float2fx(other), self.value), true); }

        Fixed operator+=(const Fixed other) { value = fxadd(value, other.value); return *this; }
        Fixed operator+=(const s32 other) { value = fxadd(value, int2fx(other)); return *this; }
        Fixed operator+=(const float other) { value = fxadd(value, float2fx(other)); return *this; }

        Fixed operator-=(const Fixed other) { value = fxsub(value, other.value); return *this; }
        Fixed operator-=(const s32 other) { value = fxsub(value, int2fx(other)); return *this; }
        Fixed operator-=(const float other) { value = fxsub(value, float2fx(other)); return *this; }

        Fixed operator*=(const Fixed other) { value = fxmul(value, other.value); return *this; }
        Fixed operator*=(const s32 other) { value = fxmul(value, int2fx(other)); return *this; }
        Fixed operator*=(const float other) { value = fxmul(value, float2fx(other)); return *this; }

        Fixed operator/=(const Fixed other) { value = fxdiv(value, other.value); return *this; }
        Fixed operator/=(const s32 other) { value = fxdiv(value, int2fx(other)); return *this; }
        Fixed operator/=(const float other) { value = fxdiv(value, float2fx(other)); return *this; }

        Fixed operator-() const { return Fixed(-value, true); }

        bool operator==(const Fixed other) const { return value == other.value; }
        bool operator!=(const Fixed other) const { return value != other.value; }
        bool operator<(const Fixed other) const { return value < other.value; }
        bool operator<=(const Fixed other) const { return value <= other.value; }
        bool operator>(const Fixed other) const { return value > other.value; }
        bool operator>=(const Fixed other) const { return value >= other.value; }

        Fixed mul64(const Fixed other) const { return Fixed(fxmul64(value, other.value), true); }
        Fixed div64(const Fixed other) const { return Fixed(fxdiv64(value, other.value), true); }
        Fixed sin() const { return Fixed(lu_sin(value * 256 / 360) >> 4, true); }
        Fixed cos() const { return Fixed(lu_cos(value * 256 / 360) >> 4, true); }
        FIXED get_value() const { return value; }

    private:
        Fixed(const FIXED value, bool from_fixed) : value(value) {}
        FIXED value;
};

class Vector2 {
    public:
        Vector2(): x(0), y(0) {}
        Vector2(Fixed x, Fixed y): x(x), y(y) {}
        Vector2 operator+(const Vector2 &other) const { return Vector2(x + other.x, y + other.y); }
        Vector2 operator-(const Vector2 &other) const { return Vector2(x - other.x, y - other.y); }
        Vector2 operator*(const Fixed scalar) const { return Vector2(x * scalar, y * scalar); }
        Vector2 operator/(const Fixed scalar) const { return Vector2(x / scalar, y / scalar); }
        Vector2& operator+=(const Vector2 &other) { x += other.x; y += other.y; return *this; }
        Vector2& operator-=(const Vector2 &other) { x -= other.x; y -= other.y; return *this; }
        Vector2& operator*=(const Fixed scalar) { x *= scalar; y *= scalar; return *this; }
        Vector2& operator/=(const Fixed scalar) { x /= scalar; y /= scalar; return *this; }
        bool operator==(const Vector2 &other) const { return x == other.x && y == other.y; }
        bool operator!=(const Vector2 &other) const { return x != other.x || y != other.y; }
        Fixed dot(const Vector2 &other) const { return x * other.x + y * other.y; }
        Fixed x, y;
};

class Matrix22 {
    public:
        Matrix22(): pa(1), pb(0), pc(0), pd(1) {}
        Matrix22(Fixed pa, Fixed pb, Fixed pc, Fixed pd): pa(pa), pb(pb), pc(pc), pd(pd) {}
        void reset();
        void scale(Fixed x, Fixed y);
        void rotate(Fixed angle);
        Vector2 operator*(const Vector2 &v) const {
            return Vector2(
                pa * v.x + pb * v.y,
                pc * v.x + pd * v.y
            );
        }
        Fixed pa, pb, pc, pd;
};

#endif
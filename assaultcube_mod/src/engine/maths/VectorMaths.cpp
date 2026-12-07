#include "VectorMaths.h"
#include "CubeMaths.h"
#include <math.h>
#include <cmath>

/*
* ==========
* Vector FLOAT 2
* ==========
*/
Vector2::Vector2(float _x, float _y)
    : x(_x), y(_y) 
{

}

Vector2::Vector2(float _v)
    : x(_v), y(_v) 
{

}

vec2_t Vector2::operator*(float _v)
{
    x *= _v;
    y *= _v;
    return *this;
}

vec2_t Vector2::operator/(float _v)
{
    x /= _v;
    y /= _v;
    return *this;
}

vec2_t Vector2::operator*(const vec2_t &_v)
{
    x *= _v.x;
    y *= _v.y;
    return *this;
}

vec2_t Vector2::operator/(const vec2_t &_v)
{
    x /= _v.x;
    y /= _v.y;
    return *this;
}

/*
* ==========
* Vector FLOAT 3
* ==========
*/
Vector3::Vector3(float a, float b, float c)
    : x(a), y(b), z(c)
{

}

Vector3::Vector3(float *v)
    : x(v[0]), y(v[1]), z(v[2])
{

}

Vector3::Vector3(const Vector2 &_v2, float _z)
    : x(_v2.x), y(_v2.y), z(_z)
{

}

bool Vector3::iszero() const
{
    return (
        x == 0.0f &&
        y == 0.0f &&
        z == 0.0f
    );
}

Vector3& Vector3::mul(float f)
{
    x *= f;
    y *= f;
    z *= f;
    return *this;
}

Vector3& Vector3::div(float f)
{
    x /= f;
    y /= f;
    z /= f;
    return *this;
}

Vector3& Vector3::add(float f)
{
    x += f;
    y += f;
    z += f;
    return *this;
}

Vector3& Vector3::sub(float f)
{
    x -= f;
    y -= f;
    z -= f;
    return *this;
}

Vector3& Vector3::add(const Vector3& o)
{
    x += o.x;
    y += o.y;
    z += o.z;
    return *this;
}

Vector3& Vector3::sub(const Vector3& o)
{
    x -= o.x;
    y -= o.y;
    z -= o.z;
    return *this;
}

float Vector3::Length(const Vector3& _target)
{
    return sqrtf(
        _target.x * _target.x + 
        _target.y * _target.y + 
        _target.z * _target.z
    );
}

float Vector3::Distance(const Vector3& _v, const Vector3& _target)
{
    const float dx = _target.x - _v.x;
    const float dy = _target.y - _v.y;
    const float dz = _target.z - _v.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

Vector3 Vector3::Normalize(const Vector3& _v) 
{
    Vector3 retValue = Vector3(0.0f, 0.0f, 0.0f);
    float len = Vector3::Length(_v);
    if (len != 0.0f) {
        float inv = 1.0f / len;
        retValue.x = _v.x * inv; 
        retValue.y = _v.y * inv;
        retValue.z = _v.z * inv;
    }
    return retValue;
}

float Vector3::Dot(const Vector3& _v, const Vector3& _v2)
{
    return _v.x * _v2.x + _v.y * _v2.y + _v.z * _v2.z;
}

Vector3 Vector3::Cross(const Vector3& _v, const Vector3& _target)
{
    return {
        _v.y * _target.z - _v.z * _target.y,
        _v.z * _target.x - _v.x * _target.z,
        _v.x * _target.y - _v.y * _target.x
    };
}

/*
* ==========
* these are to be slowly removed and replaced with the newer static versions 
* ==========
*/
Vector3& Vector3::normalize()
{
    div(magnitude());
    return *this;
}

Vector3 Vector3::cross(const Vector3& a, const Vector3& b)
{
    return (a - b);
}

float Vector3::squaredlen() const
{
    return (
        x * x +
        y * y +
        z * z
    );
}

float Vector3::sqrxy() const
{
    return (x * x + y * y);
}

float Vector3::dot(const Vector3& _target) const
{
    return Vector3::Dot(*this, _target);
}

float Vector3::dotxy(const Vector3& _target) const
{
    // Vector3 result = Vector3::Dot(*this, _target);
    return (x * _target.x + y * _target.y);
}

float Vector3::magnitude() const
{
    return sqrtf(squaredlen());
}

float Vector3::length() const 
{
    return Vector3::Length(*this);
}

float Vector3::cxy(const Vector3& _target) const
{
    return x * _target.y - y * _target.x;
}

float Vector3::dist(const Vector3& start, Vector3& stop) const
{
    stop = (*this - start);
    return sqrtf((
        stop.x * stop.x +
        stop.y * stop.y +
        stop.z * stop.z
    ));
}

float Vector3::dist(const Vector3& _target) const
{
    Vector3 t = (*this - _target);
    return sqrtf((
        t.x * t.x +
        t.y * t.y +
        t.z * t.z
    ));
}

float Vector3::distxy(const Vector3& e) const
{
    float dx = e.x - x, dy = e.y - y;
    return sqrtf(dx * dx + dy * dy);
}

float Vector3::magnitudexy() const
{
    return sqrtf(x * x + y * y);
}

bool Vector3::reject(const Vector3& o, float max) const
{
    return (
        x > o.x + max ||
        x < o.x - max ||
        y > o.y + max ||
        y < o.y - max
    );
}

void Vector3::orthogonal(const Vector3& d)
{
    int i = fabs(d.x) > fabs(d.y) ? (fabs(d.x) > fabs(d.z) ? 0 : 2) : (fabs(d.y) > fabs(d.z) ? 1 : 2);
    this[i] = d[(i + 1) % 3];
    this[(i + 1) % 3] = -d[i];
    this[(i + 2) % 3] = 0.0f;
}

void Vector3::rotate_around_z(float angle)
{
    *this = Vector3(cosf(angle) * x - sinf(angle) * y, cosf(angle) * y + sinf(angle) * x, z);
}

void Vector3::rotate_around_x(float angle)
{
    *this = Vector3(x, cosf(angle) * y - sinf(angle) * z, cosf(angle) * z + sinf(angle) * y);
}

void Vector3::rotate_around_y(float angle)
{
    *this = Vector3(cosf(angle) * x - sinf(angle) * z, y, cosf(angle) * z + sinf(angle) * x);
}

Vector3 &Vector3::rotate(float angle, const Vector3& d)
{
    float c = cosf(angle), s = sinf(angle);
    return rotate(c, s, d);
}

Vector3 &Vector3::rotate(float c, float s, const Vector3& d)
{
    this->x = x * (d.x * d.x * (1 - c) + c) + y * (d.x * d.y * (1 - c) - d.z * s) + z * (d.x * d.z * (1 - c) + d.y * s);
    this->y = x * (d.y * d.x * (1 - c) + d.z * s) + y * (d.y * d.y * (1 - c) + c) + z * (d.y * d.z * (1 - c) - d.x * s);
    this->z = x * (d.x * d.z * (1 - c) - d.y * s) + y * (d.y * d.z * (1 - c) + d.x * s) + z * (d.z * d.z * (1 - c) + c);
    return *this;
}

// operators
Vector3 Vector3::operator+(const Vector3& _v) const
{
    return Vector3(
        x + _v.x,
        y + _v.y,
        z + _v.z
    );
}

Vector3 Vector3::operator-(const Vector3& _v) const
{
    return Vector3(
        this->x - _v.x,
        this->y - _v.y,
        this->z - _v.z
    );
}

Vector3 Vector3::operator-() const
{
    return Vector3(-x, -y, -z);
}

Vector3 Vector3::operator-=(const Vector3& _v)
{
    this->x -= _v.x;
    this->y -= _v.y;
    this->z -= _v.z;
    return *this;
}

float &Vector3::operator[](int index)
{
    switch (index) {
    case 0: { return x; }
    case 1: { return y; }
    case 2: { return z; }
    default: { break; }
    }
    return x;
}

float Vector3::operator[](int index) const
{
    switch (index) {
    case 0: { return x; }
    case 1: { return y; }
    case 2: { return z; }
    default: { break; }
    }
    return x;
}

bool Vector3::operator==(const Vector3& o) const
{
    return (
        x == o.x &&
        y == o.y &&
        z == o.z
    );
}

bool Vector3::operator!=(const Vector3& o) const
{
    return (
        x != o.x ||
        y != o.y ||
        z != o.z
    );
}

bool htcmp(const Vector3& x, const Vector3& y)
{
    return x == y;
}

void vecfromyawpitch(float yaw, float pitch, int move, int strafe, Vector3& m)
{
    if(move) {
        m.x = move*-sinf(RAD*yaw);
        m.y = move*cosf(RAD*yaw);
    }
    else {
        m.x = m.y = 0;
    }
    if(pitch) {
        m.x *= cosf(RAD*pitch);
        m.y *= cosf(RAD*pitch);
        m.z = move*sinf(RAD*pitch);
    }
    else {
        m.z = 0;
    }
    if(strafe) {
        m.x += strafe*cosf(RAD*yaw);
        m.y += strafe*sinf(RAD*yaw);
    }
}

void vectoyawpitch(const Vector3& v, float &yaw, float &pitch)
{
    yaw = -atan2(v.x, v.y)/RAD;
    pitch = asin(v.z/v.magnitude())/RAD;
}

/*
* ==========
* Vector FLOAT 4
* ==========
*/
Vector4::Vector4(float _x, float _y, float _z, float _w)
    : x(_x), y(_y), z(_z), w(_w) 
{

}
 
Vector4::Vector4(float* _v) 
    : x(_v[0]), y(_v[1]), z(_v[2]), w(_v[3]) 
{ 
    
}

Vector4::Vector4(const Vector3& _v, float _a)
    : x(_v.x), y(_v.y), z(_v.z), w(_a) 
{
    
}

vec4_t Vector4::operator*(float _v)
{
    x *= _v;
    y *= _v;
    z *= _v;
    w *= _v;
    return *this;
}

vec4_t Vector4::operator/(float _v)
{
    x /= _v;
    y /= _v;
    z /= _v;
    w /= _v;
    return *this;
}

vec4_t Vector4::operator*(const vec4_t &_v)
{
    x *= _v.x;
    y *= _v.y;
    z *= _v.z;
    w *= _v.w;
    return *this;
}

vec4_t Vector4::operator/(const vec4_t &_v)
{
    x /= _v.x;
    y /= _v.y;
    z /= _v.z;
    w /= _v.w;
    return *this;
}

/*
 * ==========
 * vector of INT X,Y,Z
 * ==========
 */
ivec3::ivec3(int _x, int _y, int _z)
    : x(_x), y(_y), z(_z)
{

}
 
ivec3::ivec3(const Vector3& v)
    : x(int(v.x)), y(int(v.y)), z(int(v.z))
{

}

ivec3::~ivec3()
{

}

Vector3 ivec3::tovec() const
{
    return Vector3((float)x, (float)y, (float)z);
}

int &ivec3::operator[](int i)
{
    return v[i];
}

int ivec3::operator[](int i) const
{
    return v[i];
}

bool ivec3::operator==(const ivec3_t &v) const
{
    return x == v.x && y == v.y && z == v.z;
}

bool ivec3::operator!=(const ivec3_t &v) const
{
    return x != v.x || y != v.y || z != v.z;
}

ivec3_t &ivec3::mul(int n)
{
    x *= n;
    y *= n;
    z *= n;
    return *this;
}

ivec3_t &ivec3::div(int n)
{
    x /= n;
    y /= n;
    z /= n;
    return *this;
}

ivec3_t &ivec3::add(int n)
{
    x += n;
    y += n;
    z += n;
    return *this;
}

ivec3_t &ivec3::sub(int n)
{
    x -= n;
    y -= n;
    z -= n;
    return *this;
}

ivec3_t &ivec3::add(const ivec3_t &v)
{
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
}

ivec3_t &ivec3::sub(const ivec3_t &v)
{
    x -= v.x;
    y -= v.y;
    z -= v.z;
    return *this;
}

ivec3_t &ivec3::mask(int n)
{
    x &= n;
    y &= n;
    z &= n;
    return *this;
}

ivec3_t &ivec3::cross(const ivec3_t &a, const ivec3_t &b)
{
    x = a.y * b.z - a.z * b.y;
    y = a.z * b.x - a.x * b.z;
    z = a.x * b.y - a.y * b.x;
    return *this;
}

int ivec3::dot(const ivec3_t &o) const
{
    return x * o.x + y * o.y + z * o.z;
}

bool htcmp(const ivec3_t &x, const ivec3_t &y)
{
    return x == y;
}

uint hthash(const ivec3_t &k)
{
    return k.x ^ k.y ^ k.z;
}

/*
 * ==========
 * vector of BYTE X,Y,Z
 * ==========
 */
bvec3::bvec3(uchar x, uchar y, uchar z)
    : x(x), y(y), z(z)
{

}

bvec3::bvec3(const Vector3& v)
    : x((uchar)((v.x + 1) * 255 / 2)), y((uchar)((v.y + 1) * 255 / 2)), z((uchar)((v.z + 1) * 255 / 2))
{

}

bvec3::~bvec3()
{

}

uchar &bvec3::operator[](int i)
{
    return v[i];
}

uchar bvec3::operator[](int i) const
{
    return v[i];
}

bool bvec3::operator==(const bvec3_t &v) const
{
    return x == v.x && y == v.y && z == v.z;
}

bool bvec3::operator!=(const bvec3_t &v) const
{
    return x != v.x || y != v.y || z != v.z;
}

bool bvec3::iszero() const
{
    return x == 0 && y == 0 && z == 0;
}

Vector3 bvec3::tovec() const
{
    return Vector3(
        x * (2.0f / 255.0f) - 1.0f, 
        y * (2.0f / 255.0f) - 1.0f, 
        z * (2.0f / 255.0f) - 1.0f
    );
}
#include "matrix_maths.h"
#include "maths_func.h"
#include <cmath>
#include <memory.h>

/*
* ==========
* Matrix 3x3
* ==========
*/
Matrix3::Matrix3()
{
    
}

Matrix3::~Matrix3()
{
    
}

Mat3 Matrix3::Identity()
{
    Mat3 mat;
    float m[9] = {
        1, 0, 0,
        0, 1, 0,
        0, 0, 1,
    };
    memcpy(mat.v, m, sizeof(m));
    return mat;
}

/*
* ==========
* Matrix 4x4
* ==========
*/
Matrix4::Matrix4()
{
    for (int i = 0; i < 16; i++) {
        v[i] = 0.0f;
    }
}

Matrix4::~Matrix4()
{
    
}

#define ROTVEC(A, B) { \
    float a = A, b = B; \
    A = a*c + b*s; \
    B = b*c - a*s; \
}

void Matrix4::rotate_around_x(float angle)
{
    float c = cosf(angle), s = sinf(angle);
    ROTVEC(v[4], v[8]);
    ROTVEC(v[5], v[9]);
    ROTVEC(v[6], v[10]);
}

void Matrix4::rotate_around_y(float angle)
{
    float c = cosf(angle), s = sinf(angle);
    ROTVEC(v[8], v[0]);
    ROTVEC(v[9], v[1]);
    ROTVEC(v[10], v[2]);
}

void Matrix4::rotate_around_z(float angle)
{
    float c = cosf(angle), s = sinf(angle);
    ROTVEC(v[0], v[4]);
    ROTVEC(v[1], v[5]);
    ROTVEC(v[2], v[6]);
}

#undef ROTVEC

void Matrix4::mul(const Matrix4 &x, const Matrix4 &y)
{
    mul(x.v, y.v);
}

void Matrix4::translate(float x, float y, float z)
{
    v[12] += x;
    v[13] += y;
    v[14] += z;
}

void Matrix4::translate(const vec3_t &o)
{
    translate(o.x, o.y, o.z);
}

void Matrix4::scale(float x, float y, float z)
{
    v[0] *= x; v[1] *= x; v[2] *= x; v[3] *= x;
    v[4] *= y; v[5] *= y; v[6] *= y; v[7] *= y;
    v[8] *= z; v[9] *= z; v[10] *= z; v[11] *= z;
}

void Matrix4::projective()
{
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 4; j++) {
            v[i + j*4] = 0.5f*(v[i + j*4] + v[3 + j*4]);
        }
    }
}

void Matrix4::invertnormal(vec3_t& dir) const
{
    vec3_t n(dir);
    dir.x = n.x*v[0] + n.y*v[1] + n.z*v[2];
    dir.y = n.x*v[4] + n.y*v[5] + n.z*v[6];
    dir.z = n.x*v[8] + n.y*v[9] + n.z*v[10];
}

void Matrix4::invertvertex(vec3_t& pos) const
{
    vec3_t p(pos);
    p.x -= v[12];
    p.y -= v[13];
    p.z -= v[14];
    pos.x = p.x*v[0] + p.y*v[1] + p.z*v[2];
    pos.y = p.x*v[4] + p.y*v[5] + p.z*v[6];
    pos.z = p.x*v[8] + p.y*v[9] + p.z*v[10];
}

float Matrix4::transformx(const vec3_t& p) const
{
    return (
        p.x * v[0] + 
        p.y * v[4] + 
        p.z * v[8] + 
        v[12]
    );
}

float Matrix4::transformy(const vec3_t& p) const
{
    return (
        p.x * v[1] + 
        p.y * v[5] + 
        p.z * v[9] + 
        v[13]
    );
}

float Matrix4::transformz(const vec3_t& p) const
{
    return (
        p.x * v[2] + 
        p.y * v[6] + 
        p.z * v[10] + 
        v[14]
    );
}

float Matrix4::transformw(const vec3_t& p) const
{
    return (
        p.x * v[3] + 
        p.y * v[7] + 
        p.z * v[11] + 
        v[15]
    );
}

void Matrix4::transform(const vec3_t& in, vec4 &out) const
{
    out.x = transformx(in);
    out.y = transformy(in);
    out.z = transformz(in);
    out.w = transformw(in);
}

vec3_t Matrix4::gettranslation() const
{
    return vec(v[12], v[13], v[14]);
}

float Matrix4::determinant() const
{
    float a1 = v[0], a2 = v[1], a3 = v[2], a4 = v[3],
          b1 = v[4], b2 = v[5], b3 = v[6], b4 = v[7],
          c1 = v[8], c2 = v[9], c3 = v[10], c4 = v[11],
          d1 = v[12], d2 = v[13], d3 = v[14], d4 = v[15];

    return a1 * Maths::det3x3(b2, b3, b4, c2, c3, c4, d2, d3, d4)
         - b1 * Maths::det3x3(a2, a3, a4, c2, c3, c4, d2, d3, d4)
         + c1 * Maths::det3x3(a2, a3, a4, b2, b3, b4, d2, d3, d4)
         - d1 * Maths::det3x3(a2, a3, a4, b2, b3, b4, c2, c3, c4);
}

void Matrix4::adjoint(const Matrix4 &m)
{
    float a1 = m.v[0], a2 = m.v[1], a3 = m.v[2], a4 = m.v[3],
          b1 = m.v[4], b2 = m.v[5], b3 = m.v[6], b4 = m.v[7],
          c1 = m.v[8], c2 = m.v[9], c3 = m.v[10], c4 = m.v[11],
          d1 = m.v[12], d2 = m.v[13], d3 = m.v[14], d4 = m.v[15];

    v[0]  =  Maths::det3x3(b2, b3, b4, c2, c3, c4, d2, d3, d4);
    v[1]  = -Maths::det3x3(a2, a3, a4, c2, c3, c4, d2, d3, d4);
    v[2]  =  Maths::det3x3(a2, a3, a4, b2, b3, b4, d2, d3, d4);
    v[3]  = -Maths::det3x3(a2, a3, a4, b2, b3, b4, c2, c3, c4);

    v[4]  = -Maths::det3x3(b1, b3, b4, c1, c3, c4, d1, d3, d4);
    v[5]  =  Maths::det3x3(a1, a3, a4, c1, c3, c4, d1, d3, d4);
    v[6]  = -Maths::det3x3(a1, a3, a4, b1, b3, b4, d1, d3, d4);
    v[7]  =  Maths::det3x3(a1, a3, a4, b1, b3, b4, c1, c3, c4);

    v[8]  =  Maths::det3x3(b1, b2, b4, c1, c2, c4, d1, d2, d4);
    v[9]  = -Maths::det3x3(a1, a2, a4, c1, c2, c4, d1, d2, d4);
    v[10] =  Maths::det3x3(a1, a2, a4, b1, b2, b4, d1, d2, d4);
    v[11] = -Maths::det3x3(a1, a2, a4, b1, b2, b4, c1, c2, c4);

    v[12] = -Maths::det3x3(b1, b2, b3, c1, c2, c3, d1, d2, d3);
    v[13] =  Maths::det3x3(a1, a2, a3, c1, c2, c3, d1, d2, d3);
    v[14] = -Maths::det3x3(a1, a2, a3, b1, b2, b3, d1, d2, d3);
    v[15] =  Maths::det3x3(a1, a2, a3, b1, b2, b3, c1, c2, c3);
}

bool Matrix4::invert(const Matrix4 &m, float mindet)
{
    float a1 = m.v[0], 
        b1 = m.v[4], 
        c1 = m.v[8], 
        d1 = m.v[12];
    
    adjoint(m);
    
    float det = (
        a1 * v[0] + 
        b1 * v[1] + 
        c1 * v[2] + 
        d1 * v[3]
    ); // float det = m.determinant();
    
    if(fabs(det) < mindet) {
        return false;
    }
    
    float invdet = 1/det;
    for (int i = 0; i < 16; i++) {
        v[i] *= invdet;
    }
    return true;
}

// operators
float Matrix4::operator[](int index) const 
{
    if (index < 0) {
        return v[0];
    }
    else if (index >= 16) {
        return v[15];
    }
    return v[index]; 
}

float& Matrix4::operator[](int index) 
{
    if (index < 0) {
        return v[0];
    }
    else if (index >= 16) {
        return v[15];
    }
    return v[index]; 
}

Matrix4 operator*(Matrix4 left, const Matrix4& right)
{
    Matrix4 result = Matrix4::Identity();
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            result.v[row + col * 4] =
                left.v[row + 0 * 4] * right.v[0 + col * 4] +
                left.v[row + 1 * 4] * right.v[1 + col * 4] +
                left.v[row + 2 * 4] * right.v[2 + col * 4] +
                left.v[row + 3 * 4] * right.v[3 + col * 4];
        }
    }
    return result;
}

Matrix4 Matrix4::operator*=(const Matrix4& _m)
{
    for (size_t i = 0; i < 16; i++) {
        v[i] = v[i] * _m.v[i];
    }
    return *this;
}

/*
* ==========
* STATICS : use these if possible
* ==========
*/
Matrix4 Matrix4::Identity()
{
    Matrix4 mat;
    float m[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };
    memcpy(mat.v, m, sizeof(m));
    return mat;
}

Matrix4 Matrix4::Ortho(float left, float right, float bottom, float top, float near, float far)
{
    Matrix4 r;
    r.v[0]  = 2.0f / (right - left);
    r.v[5]  = 2.0f / (top - bottom);
    r.v[10] = -2.0f / (far - near);

    r.v[12] = -(right + left) / (right - left);
    r.v[13] = -(top + bottom) / (top - bottom);
    r.v[14] = -(far + near) / (far - near);

    r.v[15] = 1.0f;
    return r;
}

Matrix4 Matrix4::LookAt(const Matrix4& _m, const Vector3& eye, const Vector3& target, const Vector3& up)
{
    Vector3 z = eye - target;
    z.normalize();
    Vector3 x = Vector3::Cross(up,z);
    Vector3 y = Vector3::Cross(z,x);
    Matrix4 r = _m;
    r.v[0] *= x.x; 
    r.v[1] *= y.x; 
    r.v[2] *= z.x;
    r.v[4] *= x.y; 
    r.v[5] *= y.y; 
    r.v[6] *= z.y;
    r.v[8] *= x.z; 
    r.v[9] *= y.z; 
    r.v[10] = z.z;
    r.v[12] *= -Vector3::Dot(x, eye);
    r.v[13] *= -Vector3::Dot(y, eye);
    r.v[14] *= -Vector3::Dot(z, eye);
    return r;
}

Matrix4 Matrix4::Perspective(float fov, float aspect, float near, float far)
{
    Matrix4 r = Identity();
    float t = tanf(fov * 0.5f);
    r.v[0] = 1 / (aspect * t);
    r.v[5] = 1 / t;
    r.v[10] = -(far + near) / (far - near);
    r.v[11] = -1;
    r.v[14] = -(2 * far * near) / (far - near);
    return r;
}

Matrix4 Matrix4::Translation(const Matrix4& _m, const Vector3& trans)
{
    Matrix4 translationMat = Matrix4::Identity();
    translationMat.v[0 + 3 * 4] = trans.x;
    translationMat.v[1 + 3 * 4] = trans.y;
    translationMat.v[2 + 3 * 4] = trans.z;
    return (_m * translationMat);
}

Matrix4 Matrix4::Rotate(Matrix4& _m, float angle, const Vector3& axis)
{
    float r = ToRadians(angle);
    float c = cos(r);
    float s = sin(r);
    float omc = 1.0f - c;

    float x = axis.x;
    float y = axis.y;
    float z = axis.z;

    Matrix4 rot;

    rot.v[0]  = x * x * omc + c;
    rot.v[1]  = y * x * omc + z * s;
    rot.v[2]  = x * z * omc - y * s;
    rot.v[3]  = 0;

    rot.v[4]  = x * y * omc - z * s;
    rot.v[5]  = y * y * omc + c;
    rot.v[6]  = y * z * omc + x * s;
    rot.v[7]  = 0;

    rot.v[8]  = x * z * omc + y * s;
    rot.v[9]  = y * z * omc - x * s;
    rot.v[10] = z * z * omc + c;
    rot.v[11] = 0;

    rot.v[12] = 0;
    rot.v[13] = 0;
    rot.v[14] = 0;
    rot.v[15] = 1;

    return (_m * rot);
}

Matrix4 Matrix4::Scale(const Matrix4& _m, const Vector3& scale)
{
    Matrix4 scaleMat = Matrix4::Identity();
    scaleMat.v[0 + 0 * 4] = scale.x;
    scaleMat.v[1 + 1 * 4] = scale.y;
    scaleMat.v[2 + 2 * 4] = scale.z;
    return (_m * scaleMat);
}

/*
    MMaths: Functions
*/
static quat_t ToQuat(const vec3_t& _v)
{
    quat_t q;
    float cx = cosf(_v.x*0.5f);
    float sx = sinf(_v.x*0.5f);
    float cy = cosf(_v.y*0.5f);
    float sy = sinf(_v.y*0.5f);
    float cz = cosf(_v.z*0.5f);
    float sz = sinf(_v.z*0.5f);
    q.w = cx * cy * cz + sx * sy * sz;
    q.x = sx * cy * cz - cx * sy * sz;
    q.y = cx * sy * cz + sx * cy * sz;
    q.z = cx * cy * sz - sx * sy * cz;
    return q;
}


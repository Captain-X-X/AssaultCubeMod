#ifndef MATRIXMATHS_H
#define MATRIXMATHS_H
#include "VectorMaths.h"

/*
* ==========
* Matrix 3x3
* ==========
*/
class Matrix3 
{
public:
    float v[9];

public:
    Matrix3();
    ~Matrix3();

    static Matrix3 Identity();

    // getters
    float* getValue() { return v; }
};
typedef Matrix3 Mat3;
typedef Matrix3 mat3;
typedef Matrix3 mat3_t;
typedef Matrix3 glmatrix3f;

/*
* ==========
* Matrix 4x4
* ==========
*/
extern Vector3 RotateX3;
extern Vector3 RotateY3;
extern Vector3 RotateZ3;

class Matrix4
{
public:
    float v[16];

public:
    Matrix4();
    ~Matrix4();

    void projective();

    void invertnormal(Vector3& dir) const;
    void invertvertex(Vector3& pos) const;

    float transformx(const Vector3& p) const;
    float transformy(const Vector3& p) const;
    float transformz(const Vector3& p) const;
    float transformw(const Vector3& p) const;
    void transform(const Vector3& in, Vector4 &out) const;
    
    float determinant() const;
    void adjoint(const Matrix4 &m);
    bool invert(const Matrix4 &m, float mindet = 1.0e-10f);
    
    // operators
    float           operator[](int index) const;
    float&          operator[](int index);
    friend Matrix4  operator*(Matrix4 left, const Matrix4& right);
    Matrix4         operator*=(const Matrix4& _m); // this.v[X] * _m.v[X]

    /*
    * ==========
    * use these if possible
    * ==========
    */
    static Matrix4 Identity();
    static Matrix4 Ortho(float left, float right, float bottom, float top, float near, float far);
    static Matrix4 LookAt(const Matrix4& _m,const Vector3& eye, const Vector3& target, const Vector3& up);
    static Matrix4 Perspective(float fov, float aspect_ratio, float near, float far);
    static Matrix4 Translation(const Matrix4& _m, const Vector3& trans);
    static Vector3 Translation(const Matrix4& _m); // GET... maybe change name??
    static Matrix4 Rotate(Matrix4& _m, float angle, const Vector3& axis);
    static Matrix4 Scale(const Matrix4& _m, const Vector3& scale);
};
typedef Matrix4 Mat4;
typedef Matrix4 mat4;
typedef Matrix4 mat4_t;
typedef Matrix4 glmatrixf;

/*
* ==========
* 
* ==========
*/
class Quaternion 
{
public:
    float x, y, z, w;
public:

};
typedef Quaternion quaternion, quaternion_t, quat_t;

#endif
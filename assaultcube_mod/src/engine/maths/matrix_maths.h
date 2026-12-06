#ifndef MATRIXMATHS_H
#define MATRIXMATHS_H
#include "vector_maths.h"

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
class Matrix4
{
public:
    float v[16];

public:
    Matrix4();
    ~Matrix4();

    #define ROTVEC(A, B) { \
        float a = A, b = B; \
        A = a*c + b*s; \
        B = b*c - a*s; \
    }
    void rotate_around_x(float angle);
    void rotate_around_y(float angle);
    void rotate_around_z(float angle);
    #undef ROTVEC

    #define MULMAT(row, col) v[col + row] = x[row]*y[col] + x[row + 4]*y[col + 1] + x[row + 8]*y[col + 2] + x[row + 12]*y[col + 3];
    template<class XT, class YT>
    void mul(const XT x[16], const YT y[16]) {
        MULMAT(0, 0); MULMAT(1, 0); MULMAT(2, 0); MULMAT(3, 0);
        MULMAT(0, 4); MULMAT(1, 4); MULMAT(2, 4); MULMAT(3, 4);
        MULMAT(0, 8); MULMAT(1, 8); MULMAT(2, 8); MULMAT(3, 8);
        MULMAT(0, 12); MULMAT(1, 12); MULMAT(2, 12); MULMAT(3, 12);
    }
    #undef MULMAT

    void mul(const Matrix4 &x, const Matrix4 &y);
    void translate(float x, float y, float z);
    void translate(const vec3 &o);
    void scale(float x, float y, float z);
    void projective();
    void invertnormal(vec3& dir) const;
    void invertvertex(vec3& pos) const;
    float transformx(const vec3& p) const;
    float transformy(const vec3& p) const;
    float transformz(const vec3& p) const;
    float transformw(const vec3& p) const;
    void transform(const vec3& in, vec4 &out) const;
    vec3 gettranslation() const;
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
    static Matrix4 LookAt(const Matrix4& _m,const vec3& eye, const vec3& target, const vec3& up);
    static Matrix4 Perspective(float fov, float aspect_ratio, float near, float far);
    static Matrix4 Translation(const Matrix4& _m, const Vector3& trans);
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
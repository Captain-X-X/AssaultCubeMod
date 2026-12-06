#ifndef CAMERA_H
#define CAMERA_H
#include "maths/vector_maths.h"
#include "maths/matrix_maths.h"
#include "../types/Viewport.h"

class Camera3D
{
private:
    Vector3 m_viewAngles;
    Vector3 m_up;
    Vector3 m_right;
    Vector3 m_forward;
    Vector3 m_origin;
    Matrix4 m_viewMatrix;

    void clampRotationVector(Vector3& rot);

public:
    Camera3D();
    ~Camera3D();

    void create(const Vector3& default_angles = Vector3(0.0f, 0.0f, 0.0f));
    void setViewAngles(const Vector3& newAngles);
    void followPosition(const Vector3& pos);
    Matrix4& getViewMatrix() ; // calculate and then return view matrix
    float* getViewMatrixRaw();

    Vector3& getViewAngles();
    Vector3& getOrigin();
    Vector3& getUp();
    Vector3& getRight();
    Vector3& getForward();
    Vector3& getDirection();
};

#endif
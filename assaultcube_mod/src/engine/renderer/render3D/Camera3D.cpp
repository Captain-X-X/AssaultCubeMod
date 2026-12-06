#include "pch.h"
#include "Camera3D.h"
#include "client/Client.h"

void Camera3D::clampRotationVector(Vector3& rot) 
{
    if (rot.x >= 89.0f) {
        rot.x = 89.0f;
    }
    if (rot.x <= -89.0f) {
        rot.x = -89.0f;
    }
    if (rot.y > 360.0f) {
        rot.y -= 360.0f;
    }
    if (rot.y < 0.0f) {
        rot.y += 360.0f;
    }
}

Camera3D::Camera3D()
    : m_viewAngles(Vector3(0.0f, 0.0f, 0.0f))
{
    m_viewMatrix = Matrix4::Identity();
    m_up = Vector3(0.0f, 1.0f, 0.0f);
    m_right = Vector3(-1.0f, 0.0f, 0.0f);
    m_forward = Vector3(0.0f, 0.0f, 1.0f);

    // m_right.rotate_around_x(ToRadians(-90.0f));
}

Camera3D::~Camera3D()
{
}

void Camera3D::create(const Vector3& default_angles)
{
    m_viewAngles = default_angles;
}

void Camera3D::setViewAngles(const Vector3& newAngles)
{
    m_viewAngles = newAngles;
    clampRotationVector(m_viewAngles);
}

void Camera3D::followPosition(const Vector3& pos)
{
    m_origin = pos;
}

Matrix4& Camera3D::getViewMatrix()
{
    m_viewMatrix = Matrix4::Identity();

    m_viewMatrix = Matrix4::Rotate(m_viewMatrix, m_viewAngles.z, Vector3(0, 0, 1));

    m_viewMatrix = Matrix4::Rotate(m_viewMatrix, m_viewAngles.x, Vector3(-1, 0, 0));

    m_viewMatrix = Matrix4::Rotate(m_viewMatrix, m_viewAngles.y, Vector3(0, 1, 0));

    // Z-up world to camera coordinate system
    m_viewMatrix = Matrix4::Rotate(m_viewMatrix, -90.0f, Vector3(1, 0, 0));
    m_viewMatrix = Matrix4::Scale(m_viewMatrix, Vector3(1, -1, 1));
    m_viewMatrix = Matrix4::Translation(m_viewMatrix, Vector3(-m_origin.x, -m_origin.y, -m_origin.z));

    return m_viewMatrix;
}

float* Camera3D::getViewMatrixRaw()
{
    m_viewMatrix = getViewMatrix();
    return &m_viewMatrix.v[0];
}

Vector3& Camera3D::getViewAngles()
{
    return m_viewAngles;
}

Vector3& Camera3D::getOrigin()
{
    return m_origin;
}

Vector3& Camera3D::getUp() 
{
    return m_up;
}

Vector3& Camera3D::getRight()
{
    return m_right;
}

Vector3& Camera3D::getForward()
{
    return m_forward;
}

Vector3& Camera3D::getDirection()
{
    return m_forward;
}

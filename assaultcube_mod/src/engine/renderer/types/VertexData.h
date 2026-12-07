#ifndef RVERTEXDATA_H
#define RVERTEXDATA_H
#include "pch.h"
#include "maths/VectorMaths.h"
#include "maths/MatrixMaths.h"

struct VertexData2D
{
    Vector3 position;
    Vector4 colour;
    Vector2 uv;
};

struct VertexData3D
{
    Vector3 position;
    Vector3 normal;
    Vector4 colour;
    Vector2 uv;
};

/*
* ==========
* 
* ==========
*/
struct LightVertex 
{ 
    unsigned char r, g, b, a; 
};

#endif
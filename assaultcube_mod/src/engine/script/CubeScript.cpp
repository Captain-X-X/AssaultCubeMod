#include "pch.h"
#include "cube.h"
#include "CubeScript.h"

#include "renderer/api/gl/glutil.h"

/*
* ==========
* RENDERER SCRIPT EXPORT
* ==========
*/
// bool hasext(const char *exts, const char *ext);
void glext(char *ext) 
{
    const char *exts = (const char *)glGetString(GL_EXTENSIONS);
    intret(GL_HasExtension(exts, ext) ? 1 : 0);
}
COMMAND(glext, "s");

// void fovcompat(int *oldfov);
// COMMAND(fovcompat, "i");
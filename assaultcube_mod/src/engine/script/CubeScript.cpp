#include "pch.h"
#include "cube.h"
#include "CubeScript.h"

#include "renderer/api/gl/glutil.h"
#include "resource/ResourceManager.h"

/*
* ==========
* NEW CUBE SCRIPT EXEC
*  this needs some work as it sees blank parts of a file as errors.
* ==========
*/
bool ExecCubeScriptFile(const std::string& file)
{
    std::vector<char> scriptData;
    if (g_ResourceMgr.getFileData(file, scriptData)) {
        printf("script exec: %s\n", file.c_str());
        setcontext("file", file.c_str());
        const char* scriptDataExec = (const char*)scriptData.data();
        if (execute(scriptDataExec)) {
        }
        resetcontext();
        printf("end:\n");
        printf("script: %s\n", scriptData.data());
        return true;
    }
    return false;
}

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
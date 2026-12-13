#include "pch.h"
#include "ModelLoader.h"

void ModelLoader::loadModel(const std::string& modelPath, Model* pModel)
{
    if (modelPath.empty()) {
        return;
    }

    if (!pModel) {
        return;
    }

    
}
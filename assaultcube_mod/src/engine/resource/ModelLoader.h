/*
* ==========
* an interface between "mymodel.someextension" and an actual loader
* ==========
*/
#ifndef MODELLOADER_H
#define MODELLOADER_H
#include "pch.h"

/*
* ==========
* 
* ==========
*/
class Model;
class ModelLoader
{
private:

public:
    void loadModel(const std::string& modelPath, Model* pModel);
};

#endif
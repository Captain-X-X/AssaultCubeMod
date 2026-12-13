#ifndef MD3MDL_H
#define MD3MDL_H
// #include "Model.h"

/*
* ==========
* predef
* ==========
*/
class Model;

/*
* ==========
* MD3 model loader
* ==========
*/
class ModelMD3 : public Model
{
public:
    ModelMD3(const char *name);
    ~ModelMD3();
    
    bool load();
};

#endif
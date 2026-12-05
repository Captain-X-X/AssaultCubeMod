#ifndef MD2MDL_H
#define MD2MDL_H
#include "Model.h"

/*
* ==========
* MD2 model loader
* ==========
*/
class ModelMD2 : public Model 
{
public:
    ModelMD2(const char *name);
    ~ModelMD2();

    bool load();
    bool isValidModel() const;
};

#endif
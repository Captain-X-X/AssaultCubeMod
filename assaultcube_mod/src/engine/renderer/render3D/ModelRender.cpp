#include "cube.h"
#include "ModelRender.h"
#include "client/Client.h"
#include "../world_ocull.h"
#include "physics.h"

VARP(dynshadow, 0, 40, 100);
VARP(dynshadowdecay, 0, 1000, 3000);

ModelRender g_ModelRender;
void ModelRender::startModelBatches()
{
    m_numBatches = 0;
    m_modelattached.clear();
}

BatchedModel& ModelRender::addBatchedModel(Model* m)
{
    ModelBatch *b = NULL;
    if(m->batch >= 0 && m->batch<m_numBatches && m_batches[m->batch]->m == m) {
        b = m_batches[m->batch];
    }
    else {
        if (m_numBatches < m_batches.size()) {
            b = m_batches[m_numBatches];
            b->batched.setsize(0);
        }
        else {
            b = new ModelBatch(); // mem leakKKK?!?!?!?!?!
            m_batches.push_back(b);
            // printf("new mdl batch!\n");
        }
        b->m = m;
        m->batch = m_numBatches++;
    }
    return b->batched.add();
}

void ModelRender::renderBatchedModel(Model* m, BatchedModel &b)
{
    modelattach *a = NULL;
    if(b.attached>=0) {
        a = &m_modelattached[b.attached];
    }

    if(stenciling) {
        renderModel(m, b.anim|ANIM_NOSKIN, b.varseed, b.speed, b.basetime, b.o, b.yaw, b.pitch, b.d, a, b.scale);
        return;
    }

    int x = (int)b.o.x, y = (int)b.o.y;
    if(!OUTBORD(x, y)) {
        sqr *s = S(x, y);
        glColor3ub(s->r, s->g, s->b);
    }
    else {
        glColor3f(1, 1, 1);
    }

    m->setskin(b.tex);

    if(b.anim&ANIM_TRANSLUCENT) {
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        renderModel(m, b.anim|ANIM_NOSKIN, b.varseed, b.speed, b.basetime, b.o, b.yaw, b.pitch, b.d, a, b.scale);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        glDepthFunc(GL_LEQUAL);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        GLfloat color[4];
        glGetFloatv(GL_CURRENT_COLOR, color);
        glColor4f(color[0], color[1], color[2], m->translucency);
    }

    renderModel(m, b.anim, b.varseed, b.speed, b.basetime, b.o, b.yaw, b.pitch, b.d, a, b.scale);

    if(b.anim&ANIM_TRANSLUCENT) {
        glDepthFunc(GL_LESS);
        glDisable(GL_BLEND);
    }
}

void ModelRender::renderBatchedModelShadow(Model* m, BatchedModel &b)
{
    int x = (int)b.o.x, y = (int)b.o.y;
    if(OUTBORD(x, y)) {
        return;
    }
    sqr *s = S(x, y);
    vec center(b.o.x, b.o.y, s->floor);
    if (s->type==FHF) {
        center.z -= s->vdelta/4.0f;
    }
    if (dynshadowquad && center.z-0.1f>b.o.z) {
        return;
    }
    center.z += 0.1f;
    modelattach *a = NULL;
    if (b.attached>=0) {
        a = &m_modelattached[b.attached];
    }

    float intensity = dynshadow/100.0f;
    if(dynshadowdecay) {
        switch(b.anim&ANIM_INDEX) {
        case ANIM_DECAY:
        case ANIM_LYING_DEAD:
            intensity *= max(1.0f - float(lastmillis - b.basetime)/dynshadowdecay, 0.0f);
            break;
        }
    }
    glColor4f(0, 0, 0, intensity);
    m->rendershadow(b.anim, b.varseed, b.speed, b.basetime, dynshadowquad ? center : b.o, b.yaw, a);
}

static int sortbatchedmodels(const BatchedModel *x, const BatchedModel *y)
{
    if(x->tex < y->tex) return -1;
    if(x->tex > y->tex) return 1;
    return 0;
}

static int sorttranslucentmodels(const TranslucentModel *x, const TranslucentModel *y)
{
    if(x->dist > y->dist) return -1;
    if(x->dist < y->dist) return 1;
    return 0;
}

void ModelRender::clearModelBatches()
{
    m_numBatches = -1;
}

void ModelRender::endModelBatches(bool flush)
{
    vector<TranslucentModel> translucent;
    for (int i = 0; i < m_numBatches; i++) {
        ModelBatch &b = *m_batches[i];
        if(b.batched.empty()) {
            continue;
        }
        
        loopvj(b.batched) {
            if(b.batched[j].tex) {
                b.batched.sort(sortbatchedmodels); 
                break; 
            }
        }

        b.m->startrender();
        loopvj(b.batched) {
            BatchedModel &bm = b.batched[j];
            if(bm.anim&ANIM_TRANSLUCENT) {
                TranslucentModel &tm = translucent.add();
                tm.m = b.m;
                tm.batched = &bm;
                tm.dist = camera1->origin.dist(bm.o);
                continue;
            }
            renderBatchedModel(b.m, bm);
        }
        if(dynshadow && b.m->hasshadows() && (!reflecting || refracting) && (!stencilshadow || !hasstencil || stencilbits < 8)) {
            loopvj(b.batched) {
                BatchedModel &bm = b.batched[j];
                if (bm.anim & ANIM_TRANSLUCENT) {
                    continue;
                }
                renderBatchedModelShadow(b.m, bm);
            }
        }
        b.m->endrender();
    }
    if(translucent.length()) {
        translucent.sort(sorttranslucentmodels);
        Model* lastmodel = NULL;
        loopv(translucent) {
            TranslucentModel &tm = translucent[i];
            if(lastmodel!=tm.m) {
                if(lastmodel) lastmodel->endrender();
                (lastmodel = tm.m)->startrender();
            }
            renderBatchedModel(tm.m, *tm.batched);
        }
        if(lastmodel) lastmodel->endrender();
    }
    if(flush) clearModelBatches();
}

void ModelRender::renderModel(const char *mdl, int anim, int tex, float rad, const Vector3& o, float yaw, float pitch, float speed, int basetime, playerent *d, modelattach *a, float scale)
{
    if(popdeadplayers && d && a) {
        int acv = anim&ANIM_INDEX;
        if( acv == ANIM_DECAY || acv == ANIM_LYING_DEAD || acv == ANIM_CROUCH_DEATH || acv == ANIM_DEATH ) return;
    }
    Model* m = LoadModel(mdl);
    if(!m || (stenciling && (m->shadowdist <= 0 || anim&ANIM_TRANSLUCENT))) {
        return;
    }

    if(rad >= 0) {
        if(!rad) rad = m->radius;
        if(isoccluded(camera1->origin.x, camera1->origin.y, o.x-rad, o.y-rad, rad*2)) return;
    }

    if(stenciling && d && !raycubelos(camera1->origin, o, d->radius)) {
        vec target(o);
        target.z += d->eyeheight;
        if(!raycubelos(camera1->origin, target, d->radius)) return;
    }

    int varseed = 0;
    if(d) {
        switch(anim&ANIM_INDEX) {
        case ANIM_DEATH:
        case ANIM_LYING_DEAD: varseed = (int)(size_t)d + d->lastpain; break;
        default: varseed = (int)(size_t)d + d->lastaction; break;
        }
    }

    if(a) {
        for(int i = 0; a[i].tag; i++) {
            if(a[i].name) a[i].pModel = LoadModel(a[i].name);
            //if(a[i].m && a[i].m->type()!=m->type()) a[i].m = NULL;
        }
    }

    if(m_numBatches>=0 && !dbgmbatch) {
        BatchedModel &b = addBatchedModel(m);
        b.o = o;
        b.anim = anim;
        b.varseed = varseed;
        b.tex = tex;
        b.yaw = yaw;
        b.pitch = pitch;
        b.speed = speed;
        b.basetime = basetime;
        b.d = d;
        b.attached = a ? m_modelattached.size() : -1;
        if(a) {
            for(int i = 0;; i++) {
                m_modelattached.push_back(a[i]);
                if(!a[i].tag) {
                    break;
                }
            } 
        }
        b.scale = scale;
        return;
    }

    if (stenciling) {
        m->startrender();
        renderModel(m, anim|ANIM_NOSKIN, varseed, speed, basetime, o, yaw, pitch, d, a, scale);
        m->endrender();
        return;
    }

    m->startrender();

    int x = (int)o.x, y = (int)o.y;
    if(!OUTBORD(x, y)) {
        sqr *s = S(x, y);
        if(!(anim&ANIM_TRANSLUCENT) && dynshadow && m->hasshadows() && (!reflecting || refracting) && (!stencilshadow || !hasstencil || stencilbits < 8)) {
            vec center(o.x, o.y, s->floor);
            if(s->type==FHF) center.z -= s->vdelta/4.0f;
            if(!dynshadowquad || center.z-0.1f<=o.z) {
                center.z += 0.1f;
                float intensity = dynshadow/100.0f;
                if(dynshadowdecay) {
                    switch(anim&ANIM_INDEX) {
                    case ANIM_DECAY:
                    case ANIM_LYING_DEAD:
                        intensity *= max(1.0f - float(lastmillis - basetime)/dynshadowdecay, 0.0f);
                        break;
                    }
                }
                glColor4f(0, 0, 0, intensity);
                m->rendershadow(anim, varseed, speed, basetime, dynshadowquad ? center : o, yaw, a);
            }
        }
        glColor3ub(s->r, s->g, s->b);
    }
    else glColor3f(1, 1, 1);

    m->setskin(tex);

    if(anim&ANIM_TRANSLUCENT) {
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        renderModel(m, anim|ANIM_NOSKIN, varseed, speed, basetime, o, yaw, pitch, d, a, scale);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        glDepthFunc(GL_LEQUAL);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        GLfloat color[4];
        glGetFloatv(GL_CURRENT_COLOR, color);
        glColor4f(color[0], color[1], color[2], m->translucency);
    }

    renderModel(m, anim, varseed, speed, basetime, o, yaw, pitch, d, a, scale);

    if(anim&ANIM_TRANSLUCENT) {
        glDepthFunc(GL_LESS);
        glDisable(GL_BLEND);
    }

    m->endrender();
}

void ModelRender::renderModel(Model* pModel, int anim, int varseed, float speed, int basetime, const Vector3& o, float yaw, float pitch, dynent* d, modelattach* a, float scale)
{
    if (!pModel) {
        return;
    }
    if(pModel->getType() == ModelTypes_t::NONE || !pModel->isLoaded()) {
        return;
    }

    const bool md2 = pModel->getType() == ModelTypes_t::MDL_MD2;
    const bool mirror = anim & ANIM_MIRROR;

    // handle attachments before rendering.
    if(a) {
        for(int i = 0; a[i].tag; i++) {
            Model* m = (Model*)a[i].pModel;

            if (md2) {
                if(a[i].pos) {
                    pModel->link(NULL, a[i].tag, a[i].pos);
                }
            }
            else {
                for (size_t j = 0; j < m->getMeshes().size(); j++) {
                    Mesh* p = m ? m->m_meshes[j] : NULL;
                    if (pModel->link(p, a[i].tag, a[i].pos) && p) {
                        p->index = pModel->m_meshes.size() + i;
                    }
                }
            }
        }
    }

    // rendering state.
    if(!pModel->cullface) {
        glDisable(GL_CULL_FACE);
    }
    else if(mirror) {
        glCullFace(GL_BACK);
    }

    // shadow positioning.
    if(stenciling && (md2 ? !pModel->m_meshes[0]->index : true)) {
        shadowdir = Vector3(0, 1/SQRT2, -1/SQRT2);
        shadowdir.rotate_around_z((-shadowyaw-yaw-180.0f)*RAD);
        shadowdir.rotate_around_y(-pitch*RAD);
        (shadowpos = shadowdir).mul(pModel->shadowdist);
    }

    // Model transform.
    modelpos = o;
    modelyaw = yaw;
    modelpitch = pitch;

    Model::matrixpos = 0;
    Model::matrixstack[0] = Matrix4::Identity();
    Model::matrixstack[0] = Matrix4::Translation(Model::matrixstack[0], o);
    Model::matrixstack[0] = Matrix4::Rotate(Model::matrixstack[0], (yaw+180), Vector3(0.0f, 0.0f, 1.0f));
    Model::matrixstack[0] = Matrix4::Rotate(Model::matrixstack[0], (-pitch), Vector3(0.0f, 1.0f, 0.0f));

    if(mirror || scale != 1) {
        Model::matrixstack[0] = Matrix4::Scale(Model::matrixstack[0], Vector3(scale, mirror ? -scale : scale, scale));
    }

    for (size_t i = 0; i < pModel->m_meshes.size(); i++) {
        pModel->m_meshes[i]->render(anim, varseed, speed, basetime, d);
    }

    // restore rendering state.
    if(!pModel->cullface) glEnable(GL_CULL_FACE);
    else if(mirror) glCullFace(GL_FRONT);

    // handle attachments after rendering.
    if(a) {
        for(int i = 0; a[i].tag; i++) {
            if(md2) {
                if(a[i].pos) {
                    pModel->link(NULL, a[i].tag, NULL);
                }

                Model *m = a[i].pModel;
                if(!m) {
                    continue;
                }

                m->m_meshes[0]->index = pModel->m_meshes.size() + i;
                m->setskin();
                renderModel(
                    m,
                    anim, varseed, speed, basetime,
                    o, yaw, pitch, d, NULL, scale
                );
            }
            else {
                pModel->link(NULL, a[i].tag);
            }
        }
    }

    if(d) {
        d->lastrendered = lastmillis;
    }
}

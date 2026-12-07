#include "cube.h"
#include "Mesh3D.h"
#include "maths/CubeMaths.h"
#include "../render3D/Model.h"
#include "../world_light.h"
#include "../render3D/ShadowRender.h"
#include "../render_particles.h"
#include "client/Client.h"

extern int dynshadowsize;
extern int aadynshadow;
extern int saveshadows;
extern int dynshadowquad;
extern int shadowyaw;
extern vec3_t shadowdir;
extern vec3_t shadowpos;
extern int dbgstenc;
extern int dbgvlight;
extern int mdldlist;
extern vec3_t modelpos;
extern float modelyaw;
extern float modelpitch;
extern int animationinterpolationtime;

Mesh::Mesh() 
    : owner(0), skin(notexture), tex(0), statlist(0)
{
    numtags = 0;
}

Mesh::~Mesh()
{
    // DELETEA(name);
    if(statlist) {
        glDeleteLists(statlist, 1);
    }
}

void Mesh::genstrips()
{
    tristrip ts;
    ts.addtriangles(m_tris.data(), numtris);
    vector<ushort> idxs;
    vector<drawcall> draws;
    ts.buildstrips(idxs, draws);

    m_dynidx.resize(idxs.length());
    memcpy(m_dynidx.data(), idxs.getbuf(), idxs.length()*sizeof(ushort));
    // dynlen = idxs.length();
    m_dyndraws.resize(draws.length());
    memcpy(m_dyndraws.data(), draws.getbuf(), draws.length()*sizeof(drawcall));
    // numdyndraws = draws.length();
}

dyncacheentry* Mesh::gendynverts(animstate &as, anpos &cur, anpos *prev, float ai_t)
{
    dyncacheentry *d = dyncache.start();
    int cachelen = 0;
    for(; d != dyncache.end(); d = d->next, cachelen++)
    {
        if(d->cur != cur) continue;
        if(prev)
        {
            if(d->prev == *prev && d->t == ai_t) return d;
        }
        else if(d->prev.fr1 < 0) return d;
    }

    d = Model::dynalloc.allocate<dyncacheentry>((numverts + 1)*sizeof(vec3_t));
    if(!d) return NULL;

    if(cachelen >= owner->cachelimit) dyncache.removelast();
    dyncache.addfirst(d);
    vec3_t *buf = d->verts(),
        *vert1 = &m_verts[cur.fr1 * numverts],
        *vert2 = &m_verts[cur.fr2 * numverts],
        *pvert1 = NULL, *pvert2 = NULL;
    d->cur = cur;
    d->t = ai_t;
    if(prev)
    {
        d->prev = *prev;
        pvert1 = &m_verts[prev->fr1 * numverts];
        pvert2 = &m_verts[prev->fr2 * numverts];
    }
    else d->prev.fr1 = -1;

    #define iploop(body) \
        loopi(numverts) \
        { \
            vec3_t &v = buf[i]; \
            body; \
        }
    #define ip(p1, p2, t) (p1+t*(p2-p1))
    #define ip_v(p, c, t) ip(p##1[i].c, p##2[i].c, t)
    #define ip_v_ai(c) ip(ip_v(pvert, c, prev->t), ip_v(vert, c, cur.t), ai_t)
    if(prev) iploop(v = vec3_t(ip_v_ai(x), ip_v_ai(y), ip_v_ai(z)))
    else iploop(v = vec3_t(ip_v(vert, x, cur.t), ip_v(vert, y, cur.t), ip_v(vert, z, cur.t)))
    #undef ip
    #undef ip_v
    #undef ip_v_ai

    if(d->verts() == Model::lastvertexarray) Model::lastvertexarray = (void *)-1;

    return d;
}

void Mesh::weldverts()
{
    hashtable<vec3_t, int> idxs;
    m_shareverts.resize(numverts);
    loopi(numverts) m_shareverts[i] = (ushort)idxs.access(m_verts[i], i);
    for(int i = 1; i < numframes; i++)
    {
        const vec3_t *frame = &m_verts[i*numverts];
        loopj(numverts)
        {
            if(frame[j] != frame[m_shareverts[j]]) m_shareverts[j] = (ushort)j;
        }
    }
}

void Mesh::findneighbors()
{
    hashtable<uint, uint> edges;
    loopi(numtris)
    {
        const tri& t = m_tris[i];
        loopj(3)
        {
            uint e1 = m_shareverts[t.vert[j]], e2 = m_shareverts[t.vert[(j+1)%3]], shift = 0;
            if(e1 > e2) { swap(e1, e2); shift = 16; }
            uint &edge = edges.access(e1 | (e2<<16), ~0U);
            if(((edge>>shift)&0xFFFF) != 0xFFFF) edge = 0;
            else
            {
                edge &= 0xFFFF<<(16-shift);
                edge |= i<<shift;
            }
        }
    }
    loopi(numtris)
    {
        tri& t = m_tris[i];
        loopj(3)
        {
            uint e1 = m_shareverts[t.vert[j]], e2 = m_shareverts[t.vert[(j+1)%3]], shift = 0;
            if(e1 > e2) { swap(e1, e2); shift = 16; }
            uint edge = edges[e1 | (e2<<16)];
            if(!edge || int((edge>>shift)&0xFFFF)!=i) t.neighbor[j] = 0xFFFF;
            else t.neighbor[j] = (edge>>(16-shift))&0xFFFF;
        }
    }
}

void Mesh::cleanup()
{
    if(statlist) {
        glDeleteLists(1, statlist);
        statlist = 0;
    }

    if (!m_shadows.empty()) {
        glDeleteTextures(numframes, &m_shadows[0]);
        std::vector<GLuint> shads;
        m_shadows.swap(shads);
    }
}

shadowcacheentry* Mesh::genshadowvolume(animstate &as, anpos &cur, anpos *prev, float ai_t, vec3_t *buf)
{
    if(m_shareverts.empty()) {
        return NULL;
    }

    shadowcacheentry* d = shadowcache.start();
    int cachelen = 0;
    for(; d != shadowcache.end(); d = d->next, cachelen++) {
        if(d->dir != shadowpos || d->cur != cur) {
            continue;
        }
        if(prev) {
            if(d->prev == *prev && d->t == ai_t) {
                return d;
            }
        }
        else if(d->prev.fr1 < 0) {
            return d;
        }
    }

    d = (numframes > 1 || as.anim&ANIM_DYNALLOC ? Model::dynalloc : Model::statalloc).allocate<shadowcacheentry>(9*numtris*sizeof(ushort));
    if(!d) {
        return NULL;
    }

    if(cachelen >= owner->cachelimit) {
        shadowcache.removelast();
    }
    shadowcache.addfirst(d);
    d->dir = shadowpos;
    d->cur = cur;
    d->t = ai_t;
    if(prev) d->prev = *prev;
    else d->prev.fr1 = -1;

    static vector<uchar> side;
    side.setsize(0);

    loopi(numtris)
    {
        const tri& t = m_tris[i];
        const vec3_t &a = buf[t.vert[0]], &b = buf[t.vert[1]], &c = buf[t.vert[2]];
        side.add(vec3_t::cross((b - a), (c - a)).dot(shadowdir) <= 0 ? 1 : 0);
    }

    ushort *idx = d->idxs();
    loopi(numtris) if(side[i])
    {
        const tri& t = m_tris[i];
        loopj(3)
        {
            ushort n = t.neighbor[j];
            if(n==0xFFFF || !side[n]) {
                ushort e1 = m_shareverts[t.vert[j]], e2 = m_shareverts[t.vert[(j+1)%3]];
                *idx++ = e2;
                *idx++ = e1;
                *idx++ = numverts;
            }
        }
    }

    if(dbgstenc >= (numframes > 1 || as.anim&ANIM_DYNALLOC ? 2 : 1)) conoutf("%s: %d tris", m_name.c_str(), (idx - d->idxs())/3);

    d->size = (uchar *)idx - (uchar *)d;
    return d;
}

lightcacheentry* Mesh::lightvertexes(animstate &as, anpos &cur, anpos *prev, float ai_t, vec3_t *buf)
{
    if(dbgvlight) return NULL;

    lightcacheentry *d = lightcache.start();
    int cachelen = 0;
    for(; d != lightcache.end(); d = d->next, cachelen++)
    {
        if(d->lastcalclight != lastcalclight || d->pos != modelpos || d->yaw != modelyaw || d->pitch != modelpitch || d->cur != cur) continue;
        if(prev)
        {
            if(d->prev == *prev && d->t == ai_t) return d;
        }
        else if(d->prev.fr1 < 0) return d;
    }

    aabb_s curbb;
    getcurbb(curbb, as, cur, prev, ai_t);
    float dist = Maths::max(curbb.min.magnitude(), curbb.max.magnitude());
    if(OUTBORDRAD(modelpos.x, modelpos.y, dist)) return NULL;

    d = (numframes > 1 || as.anim&ANIM_DYNALLOC ? Model::dynalloc : Model::statalloc).allocate<lightcacheentry>(numverts*sizeof(LightVertex));
    if(!d) return NULL;

    if(cachelen >= owner->cachelimit) lightcache.removelast();
    lightcache.addfirst(d);
    d->lastcalclight = lastcalclight;
    d->pos = modelpos;
    d->yaw = modelyaw;
    d->pitch = modelpitch;
    d->cur = cur;
    d->t = ai_t;
    if(prev) d->prev = *prev;
    else d->prev.fr1 = -1;

    const mat4_t& m = Model::matrixstack[Model::matrixpos];
    LightVertex* v = d->verts();
    loopi(numverts)
    {
        int x = (int)m.transformx(*buf), y = (int)m.transformy(*buf);
        const sqr *s = S(x, y);
        v->r = s->r;
        v->g = s->g;
        v->b = s->b;
        v->a = 255;
        v++;
        buf++;
    }
    if(d->verts() == Model::lastcolorarray) Model::lastcolorarray = (void *)-1;
    return d;
}

void Mesh::getcurbb(aabb_s& b, animstate &as, anpos &cur, anpos *prev, float ai_t)
{
    b = m_aabbs[cur.fr1];
    b.add(m_aabbs[cur.fr2]);

    if(prev) {
        b.add(m_aabbs[prev->fr1]);
        b.add(m_aabbs[prev->fr2]);
    }
}

void Mesh::render(animstate &as, anpos &cur, anpos *prev, float ai_t)
{
    if(!(as.anim&ANIM_NOSKIN))
    {
        if (!skin) {
            skin = notexture;
        }
        GLuint id = tex < 0 ? -tex : skin->getId();
        if(tex > 0) {
            Texture* pTexture = g_TextureMgr.get(tex);
            if (pTexture) {
                id = pTexture->getId();
            }
            else {
                id = notexture->getId();
            }
        }
        if(id != Model::lasttex)
        {
            glBindTexture(GL_TEXTURE_2D, id);
            Model::lasttex = id;
        }
        if(Model::enablealphablend) { glDisable(GL_BLEND); Model::enablealphablend = false; }
        if(skin->getBytesPerPixle() == 32 && owner->alphatest > 0)
        {
            if(!Model::enablealphatest) { glEnable(GL_ALPHA_TEST); Model::enablealphatest = true; }
            if(Model::lastalphatest != owner->alphatest)
            {
                glAlphaFunc(GL_GREATER, owner->alphatest);
                Model::lastalphatest = owner->alphatest;
            }
        }
        else if(Model::enablealphatest) { glDisable(GL_ALPHA_TEST); Model::enablealphatest = false; }
        if(!Model::enabledepthmask) { glDepthMask(GL_TRUE); Model::enabledepthmask = true; }
    }

    if(Model::enableoffset)
    {
        disablepolygonoffset(GL_POLYGON_OFFSET_FILL);
        Model::enableoffset = false;
    }

    bool isstat = as.frame==0 && as.range==1;
    if(isstat && statlist && !stenciling)
    {
        glCallList(statlist);
        xtraverts += statlen;
        return;
    }
    else if(stenciling==1)
    {
        aabb_s curbb;
        getcurbb(curbb, as, cur, prev, ai_t);
        glmatrixf mat;
        mat = (mvpmatrix * Model::matrixstack[Model::matrixpos]);
        if(!addshadowbox(curbb.min, curbb.max, shadowpos, mat)) return;
    }

    vec3_t *buf = m_verts.data();
    dyncacheentry *d = NULL;
    if(!isstat)
    {
        d = gendynverts(as, cur, prev, ai_t);
        if(!d) return;
        buf = d->verts();
    }
    if(Model::lastvertexarray != buf)
    {
        if(!Model::lastvertexarray) glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(3, GL_FLOAT, sizeof(vec3_t), buf);
        Model::lastvertexarray = buf;
    }
    LightVertex* vlight = NULL;
    if(as.anim&ANIM_NOSKIN && (!isstat || stenciling))
    {
        if(Model::lasttexcoordarray)
        {
            glDisableClientState(GL_TEXTURE_COORD_ARRAY);
            Model::lasttexcoordarray = NULL;
        }
    }
    else
    {
        if(Model::lasttexcoordarray != m_uvs.data())
        {
            if(!Model::lasttexcoordarray) glEnableClientState(GL_TEXTURE_COORD_ARRAY);
            glTexCoordPointer(2, GL_FLOAT, sizeof(Vector2), m_uvs.data());
            Model::lasttexcoordarray = m_uvs.data();
        }
        if(owner->vertexlight)
        {
            if(d) d->locked = true;
            lightcacheentry *l = lightvertexes(as, cur, isstat ? NULL : prev, ai_t, buf);
            if(d) d->locked = false;
            if(l) vlight = l->verts();
        }
    }
    if(Model::lastcolorarray != vlight)
    {
        if(vlight)
        {
            if(!Model::lastcolorarray) glEnableClientState(GL_COLOR_ARRAY);
            glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(LightVertex), vlight);
        }
        else glDisableClientState(GL_COLOR_ARRAY);
        Model::lastcolorarray = vlight;
    }
    if(stenciling)
    {
        if(d) d->locked = true;
        shadowcacheentry *s = genshadowvolume(as, cur, isstat ? NULL : prev, ai_t, buf);
        if(d) d->locked = false;
        if(!s) return;
        buf[numverts] = s->dir;
        glDrawElements(GL_TRIANGLES, s->numidxs(), GL_UNSIGNED_SHORT, s->idxs());
        xtraverts += s->numidxs();
        return;
    }

    bool builddlist = isstat && !owner->vertexlight && mdldlist;
    if(builddlist) glNewList(statlist = glGenLists(1), GL_COMPILE);
    for (size_t i = 0; i < m_dyndraws.size(); i++) {
        const drawcall& d = m_dyndraws[i];
        if(hasDRE && !builddlist) glDrawRangeElements(d.type, d.minvert, d.maxvert, d.count, GL_UNSIGNED_SHORT, &m_dynidx[d.start]);
        else glDrawElements(d.type, d.count, GL_UNSIGNED_SHORT, &m_dynidx[d.start]);
    }
    if(builddlist)
    {
        glEndList();
        glCallList(statlist);
        statlen = static_cast<int>(m_dynidx.size());
    }
    xtraverts += static_cast<int>(m_dynidx.size());
}

int Mesh::findvert(int axis, int dir)
{
    if(axis<0 || axis>2) return -1;
    int vert = -1;
    float bestval = -1e16f;
    loopi(numverts)
    {
        float val = m_verts[i][axis]*dir;
        if(val > bestval)
        {
            vert = i;
            bestval = val;
        }
    }
    return vert;
}

float Mesh::calcradius()
{
    float rad = 0;
    loopi(numverts) rad = Maths::max(rad, m_verts[i].magnitudexy());
    return rad;
}

void Mesh::calcneighbors()
{
    if(m_shareverts.empty()) {
        weldverts();
        findneighbors();
    }
}

void Mesh::calcbbs()
{
    if(!m_aabbs.empty()) {
        return;
    }
    m_aabbs.resize(numframes);
    for (int i = 0; i < numframes; i++) {
        aabb_s& b = m_aabbs[i];
        b.min = vec3_t(1e16f, 1e16f, 1e16f);
        b.max = vec3_t(-1e16f, -1e16f, -1e16f);
        const vec3_t *frame = &m_verts[numverts*i];
        loopj(numverts) b.add(frame[j]);
    }
}

/*
* ==========
* model part mrg
* ==========
*/
bool Mesh::link(Mesh* pLink, const char *tag, Vector3* pos)
{
    for (int i = 0; i < numtags; i++) {
        if (!strcmp(m_tags[i].name, tag)) {
            m_links[i].p = pLink;
            m_links[i].pos = pos;
            return true;
        }
    }
    return false;
}

bool Mesh::gentag(const char *name, int *verts, int numverts, Mesh* m)
{
    if (!m) {
        // if (m_meshes.empty()) {
        //     return false;
        // }
        m = this;
    }
    if (numverts < 1) {
        return false;
    }
    for (int i = 0; i < numverts; i++) {
        if (verts[i] < 0 || verts[i] > m->numverts) {
            return false;
        }
    }

    m_tags.resize((numtags + 1) * numframes);
    m_tags[numtags].name = newstring(name);
    for (int i = 0; i < numframes; i++) {
        tag* t = &m_tags[(numtags + 1) * i + numtags];
        t->pos = m->m_verts[m->numverts * i + verts[0]];
        if (numverts > 1) {
            for (int j = 1; j < numverts; j++) {
                t->pos.add(m->m_verts[m->numverts * i + verts[j]]);
            }
            t->pos.div(numverts);
        }
        t->identity();
    }
    for (int i = 0; i < numtags; i++) {
        m_tags[i].name = NULL;
    }
    numtags++;

    m_links.resize(numtags);
    return true;
}

bool Mesh::addemitter(const char *tag, int type, int arg1, int arg2)
{
    for (int i = 0; i < numtags; i++) {
        if (!strcmp(m_tags[i].name, tag)) {
            if (!m_links[i].emitter) {
                m_links[i].emitter = new particleemitter;
            }
            particleemitter &p = *m_links[i].emitter;
            p.type = type;
            p.args[0] = arg1;
            p.args[1] = arg2;
            return true;
        }
    }
    return false;
}

void Mesh::scaleverts(const float scale, const Vector3& translate)
{
    loopj(numframes * numverts)
    {
        Vector3& v = m_verts[j];
        if (!index)
            v.add(translate);
        v.mul(scale);
    }
    for (int i = 0; i < (numframes * numtags); i++) {
        Vector3& v = m_tags[i].pos;
        if (!index)
            v.add(translate);
        v.mul(scale);
    }
}

void Mesh::getdefaultanim(animstate &as, int anim, int varseed)
{
    //                      0   1   2   3   4   5   6   7   8   9  10  11  12   13  14  15  16  17 18  19  20   21  21  23  24
    //                      I   R   A   P   P   P   J   L   F   S   T   W   P   CI  CW  CA  CP  CD  D   D   D   LD  LD  LD   F
    static int frame[] =  { 0,  40, 46, 54, 58, 62, 66, 69, 72, 84, 95, 112,123,135,154,160,169,173,178,184,190,183,189,197, 0 };
    static int range[] =  { 40, 6,  8,  4,  4,  4,  3,  3,  12, 11, 17, 11, 12, 19, 6,  9,  4,  5,  6,  6,  8,  1,  1,  1,   7 };
    static int animfr[] = { 0,  1,  2,  3,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 21, 24 };

    if((size_t)anim >= sizeof(animfr)/sizeof(animfr[0])) {
        as.frame = 0;
        as.range = 1;
        return;
    }
    int n = animfr[anim];
    if(anim==ANIM_PAIN || anim==ANIM_DEATH || anim==ANIM_LYING_DEAD) n += uint(varseed)%3;
    as.frame = frame[n];
    as.range = range[n];
}

void Mesh::gentagmatrix(anpos &cur, anpos *prev, float ai_t, int i, GLfloat *matrix)
{
    tag *tag1 = &m_tags[cur.fr1 * numtags + i];
    tag *tag2 = &m_tags[cur.fr2 * numtags + i];
#define ip(p1, p2, t) (p1 + t * (p2 - p1))
#define ip_ai_tag(c) ip(ip(tag1p->c, tag2p->c, prev->t), ip(tag1->c, tag2->c, cur.t), ai_t)
    if (prev)
    {
        tag *tag1p = &m_tags[prev->fr1 * numtags + i];
        tag *tag2p = &m_tags[prev->fr2 * numtags + i];
        loopj(3) matrix[j] = ip_ai_tag(transform[0][j]); // transform
        loopj(3) matrix[4 + j] = ip_ai_tag(transform[1][j]);
        loopj(3) matrix[8 + j] = ip_ai_tag(transform[2][j]);
        loopj(3) matrix[12 + j] = ip_ai_tag(pos[j]); // position
    }
    else
    {
        loopj(3) matrix[j] = ip(tag1->transform[0][j], tag2->transform[0][j], cur.t); // transform
        loopj(3) matrix[4 + j] = ip(tag1->transform[1][j], tag2->transform[1][j], cur.t);
        loopj(3) matrix[8 + j] = ip(tag1->transform[2][j], tag2->transform[2][j], cur.t);
        loopj(3) matrix[12 + j] = ip(tag1->pos[j], tag2->pos[j], cur.t); // position
    }
#undef ip_ai_tag
#undef ip
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

bool Mesh::calcanimstate(int anim, int varseed, float speed, int basetime, dynent *d, animstate &as)
{
    as.anim = anim;
    as.speed = speed <= 0 ? 100.0f : speed;
    as.basetime = basetime;
    if ((anim & ANIM_INDEX) == ANIM_ALL)
    {
        as.frame = 0;
        as.range = numframes;
    }
    else if (!m_anims.empty()) {
        std::vector<animinfo>& ais = m_anims[anim & ANIM_INDEX];
        if (ais.size()) {
            animinfo& ai = ais[uint(varseed) % ais.size()];
            as.frame = ai.frame;
            as.range = ai.range;
            if (ai.speed > 0)
                as.speed = 1000.0f / ai.speed;
        }
        else
            getdefaultanim(as, anim & ANIM_INDEX, varseed);
    }
    else
        getdefaultanim(as, anim & ANIM_INDEX, varseed);
    if (anim & (ANIM_START | ANIM_END))
    {
        if (anim & ANIM_END)
            as.frame += as.range - 1;
        as.range = 1;
    }

    if (as.frame + as.range > numframes)
    {
        if (as.frame >= numframes)
            return false;
        as.range = numframes - as.frame;
    }

    if (d && index < 2)
    {
        if (d->lastmodel[index] != this || d->lastanimswitchtime[index] == -1 || lastmillis - d->lastrendered > animationinterpolationtime)
        {
            d->current[index] = as;
            d->lastanimswitchtime[index] = lastmillis - animationinterpolationtime * 2;
        }
        else if (d->current[index] != as)
        {
            if (lastmillis - d->lastanimswitchtime[index] > animationinterpolationtime / 2)
                d->prev[index] = d->current[index];
            d->current[index] = as;
            d->lastanimswitchtime[index] = lastmillis;
        }
        d->lastmodel[index] = this;
    }
    return true;
}

void Mesh::render(int anim, int varseed, float speed, int basetime, dynent *d)
{
    animstate as;
    if (!calcanimstate(anim, varseed, speed, basetime, d, as))
        return;

    if (m_dynidx.empty())
        genstrips();

    anpos prev, cur;
    cur.setframes(d && index < 2 ? d->current[index] : as);

    float ai_t = 0;
    bool doai = !(anim & ANIM_NOINTERP) && d && index < 2 && lastmillis - d->lastanimswitchtime[index] < animationinterpolationtime && d->prev[index].range > 0;
    if (doai)
    {
        prev.setframes(d->prev[index]);
        ai_t = (lastmillis - d->lastanimswitchtime[index]) / (float)animationinterpolationtime;
    }

    glPushMatrix();
    glMultMatrixf(Model::matrixstack[Model::matrixpos].v);
    render(as, cur, doai ? &prev : NULL, ai_t);
    glPopMatrix();

    for (int i = 0; i < numtags; i++) {
        linkedpart& link = m_links[i];
        if (!(link.p || link.pos || (anim & ANIM_PARTICLE && link.emitter)))
            continue;

        // render the linked models - interpolate rotation and position of the 'link-tags'
        mat4_t linkmat;
        gentagmatrix(cur, doai ? &prev : NULL, ai_t, i, linkmat.v);

        Model::matrixpos++;
        Model::matrixstack[Model::matrixpos] = (Model::matrixstack[Model::matrixpos - 1] * linkmat);

        if (link.pos)
            *link.pos = Matrix4::Translation(Model::matrixstack[Model::matrixpos]);

        if (link.p) {
            Vector3 oldshadowdir, oldshadowpos;

            if (stenciling) {
                oldshadowdir = shadowdir;
                oldshadowpos = shadowpos;
                linkmat.invertnormal(shadowdir);
                linkmat.invertvertex(shadowpos);
            }

            link.p->render(anim, varseed, speed, basetime, d);
            // printf("mesh: %s render link = %s\n", name, link.p->name);

            if (stenciling)
            {
                shadowdir = oldshadowdir;
                shadowpos = oldshadowpos;
            }
        }

        if (anim & ANIM_PARTICLE && link.emitter)
        {
            particleemitter &p = *link.emitter;

            if (p.lastemit != basetime)
            {
                p.seed = rnd(0x1000000);
                p.lastemit = basetime;
            }

            particle_emit(p.type, p.args, basetime, p.seed, Matrix4::Translation(Model::matrixstack[Model::matrixpos]));
        }

        Model::matrixpos--;
    }
}

void Mesh::setanim(int num, int frame, int range, float speed)
{
    if (frame < 0 || frame >= numframes || range <= 0 || frame + range > numframes) {
        conoutf("invalid frame %d, range %d in model %s", frame, range, owner->getName().c_str());
        return;
    }
    if (m_anims.empty()) {
        // anims = new vector<animinfo>[NUMANIMS];
        m_anims.resize(NUMANIMS);
    }
    animinfo ai;// = m_anims[num].add();
    ai.frame = frame;
    ai.range = range;
    ai.speed = speed;
    m_anims[num].push_back(ai);
}

void Mesh::begingenshadow()
{
    Model::matrixpos = 0;
    Model::matrixstack[0] = Matrix4::Identity();
    Model::matrixstack[0] = Matrix4::Rotate(Model::matrixstack[0], 180, Vector3(0.0f, 0.0f, 1.0f));
}

void Mesh::endgenshadow()
{
}

void Mesh::blurshadow(const uchar *in, uchar *out, uint size)
{
    static const uint filter3x3[9] =
        {
            1, 2, 1,
            2, 4, 2,
            1, 2, 1};
    static const uint filter3x3sum = 16;
    const uchar *src = in, *prev = in - size, *next = in + size;
    uchar *dst = out;

#define FILTER(c0, c1, c2, c3, c4, c5, c6, c7, c8)                                    \
    {                                                                                 \
        uint c = *src,                                                                \
             val = (filter3x3[0] * (c0) + filter3x3[1] * (c1) + filter3x3[2] * (c2) + \
                    filter3x3[3] * (c3) + filter3x3[4] * (c4) + filter3x3[5] * (c5) + \
                    filter3x3[6] * (c6) + filter3x3[7] * (c7) + filter3x3[8] * (c8)); \
        *dst++ = val / filter3x3sum;                                                  \
        src++;                                                                        \
        prev++;                                                                       \
        next++;                                                                       \
    }

    FILTER(c, c, c, c, c, src[1], c, next[0], next[1]);
    for (uint x = 1; x < size - 1; x++)
        FILTER(c, c, c, src[-1], c, src[1], next[-1], next[0], next[1]);
    FILTER(c, c, c, src[-1], c, c, next[-1], next[0], c);

    for (uint y = 1; y < size - 1; y++)
    {
        FILTER(c, prev[0], prev[1], c, c, src[1], c, next[0], next[1]);
        for (uint x = 1; x < size - 1; x++)
            FILTER(prev[-1], prev[0], prev[1], src[-1], c, src[1], next[-1], next[0], next[1]);
        FILTER(prev[-1], prev[0], c, src[-1], c, c, next[-1], next[0], c);
    }

    FILTER(c, prev[0], prev[1], c, c, src[1], c, c, c);
    for (uint x = 1; x < size - 1; x++)
        FILTER(prev[-1], prev[0], prev[1], src[-1], c, src[1], c, c, c);
    FILTER(prev[-1], prev[0], c, src[-1], c, c, c, c, c);

#undef FILTER
}

void Mesh::genshadow(int aasize, int frame, stream *f)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    owner->startrender();
    render(ANIM_ALL | ANIM_NOINTERP | ANIM_NOSKIN, 0, 1, lastmillis - frame, NULL);
    owner->endrender();

    // uchar *pixels = new uchar[2 * aasize * aasize];
    // memset(pixels, 0, (2 * aasize * aasize));
    std::vector<unsigned char> pixels;
    pixels.resize(2 * aasize * aasize);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, aasize, aasize, GL_RED, GL_UNSIGNED_BYTE, pixels.data());

    if (aasize > 1 << dynshadowsize)
        scaletexture(pixels.data(), aasize, aasize, 1, pixels.data(), 1 << dynshadowsize, 1 << dynshadowsize);

    int texsize = Maths::min(aasize, 1 << dynshadowsize);
    blurshadow(pixels.data(), &pixels[texsize * texsize], texsize);
    if (f)
        f->write(&pixels[texsize * texsize], texsize * texsize);
    createtexture(m_shadows[frame], texsize, texsize, &pixels[texsize * texsize], 3, true, false, GL_ALPHA);

    // delete[] pixels;
}

void Mesh::genshadows(float height, float rad)
{
    if (!m_shadows.empty()) {
        return;
    }

    char *filename = shadowfile();
    if (filename && loadshadows(filename))
        return;

    shadowrad = rad;
            
    m_shadows.resize(numframes);
    glGenTextures(numframes, &m_shadows[0]);

    // SDL_Window* pScreen = g_client.window.getSDLSurface();
    const windowInfo_s& winfo = g_client.window.getWinInfo();

    int aasize = 1 << (dynshadowsize + aadynshadow);
    while (aasize > winfo.iWidth || aasize > winfo.iHeight) {
        aasize /= 2;
    }

    stream *f = filename ? opengzfile(filename, "wb") : NULL;
    if (f) {
        ShadowHeader hdr;
        hdr.size = Maths::min(aasize, 1 << dynshadowsize);
        hdr.frames = numframes;
        hdr.height = height;
        hdr.rad = rad;
        f->putlil(hdr.size);
        f->putlil(hdr.frames);
        f->putlil(hdr.height);
        f->putlil(hdr.rad);
    }

    glViewport(0, 0, aasize, aasize);
    glClearColor(0, 0, 0, 1);
    glDisable(GL_FOG);
    glColor3f(1, 1, 1);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-rad, rad, -rad, rad, 0.15f, height);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glScalef(1, -1, 1);

    glTranslatef(0, 0, -height);
    begingenshadow();
    loopi(numframes) genshadow(aasize, i, f);
    endgenshadow();

    glEnable(GL_FOG);
    glViewport(0, 0, winfo.iWidth, winfo.iHeight);

    if (f)
        delete f;
}

bool Mesh::loadshadows(const char *filename)
{
    stream *f = opengzfile(filename, "rb");
    if (!f)
        return false;
    ShadowHeader hdr;
    if (f->read(&hdr, sizeof(ShadowHeader)) != sizeof(ShadowHeader)) {
        delete f;
        return false;
    }
    lilswap(&hdr.size, 1);
    lilswap(&hdr.frames, 1);
    if (hdr.size != (1 << dynshadowsize) || hdr.frames != numframes)
    {
        delete f;
        return false;
    }
    lilswap(&hdr.height, 1);
    lilswap(&hdr.rad, 1);

    uchar *buf = new uchar[hdr.size * hdr.size * hdr.frames];
    if (f->read(buf, hdr.size * hdr.size * hdr.frames) != hdr.size * hdr.size * hdr.frames)
    {
        delete f;
        delete[] buf;
        return false;
    }

    shadowrad = hdr.rad;
    m_shadows.resize(hdr.frames);
    glGenTextures(hdr.frames, &m_shadows[0]);

    loopi(hdr.frames) createtexture(m_shadows[i], hdr.size, hdr.size, &buf[i * hdr.size * hdr.size], 3, true, false, GL_ALPHA);

    delete[] buf;
    delete f;

    return true;
}

void Mesh::rendershadow(int anim, int varseed, float speed, int basetime, const Vector3& o, float yaw)
{
    if (m_shadows.empty()) {
        return;
    }
    animstate as;
    if (!calcanimstate(anim, varseed, speed, basetime, NULL, as))
        return;
    anpos cur;
    cur.setframes(as);

    GLuint id = m_shadows[cur.fr1];
    if (id != Model::lasttex)
    {
        glBindTexture(GL_TEXTURE_2D, id);
        Model::lasttex = id;
    }

    if (Model::enabledepthmask)
    {
        glDepthMask(GL_FALSE);
        Model::enabledepthmask = false;
    }
    if (Model::enablealphatest)
    {
        glDisable(GL_ALPHA_TEST);
        Model::enablealphatest = false;
    }
    if (!Model::enablealphablend)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        Model::enablealphablend = true;
    }

    yaw *= RAD;
    float c = cosf(yaw), s = sinf(yaw);
    float x1 = -shadowrad, x2 = shadowrad;
    float y1 = -shadowrad, y2 = shadowrad;

    if (dynshadowquad)
    {
        glBegin(GL_QUADS);
        glTexCoord2f(0, 1);
        glVertex3f(x1 * c - y1 * s + o.x, y1 * c + x1 * s + o.y, o.z);
        glTexCoord2f(1, 1);
        glVertex3f(x2 * c - y1 * s + o.x, y1 * c + x2 * s + o.y, o.z);
        glTexCoord2f(1, 0);
        glVertex3f(x2 * c - y2 * s + o.x, y2 * c + x2 * s + o.y, o.z);
        glTexCoord2f(0, 0);
        glVertex3f(x1 * c - y2 * s + o.x, y2 * c + x1 * s + o.y, o.z);
        glEnd();
        xtraverts += 4;
        return;
    }

    if (!Model::enableoffset)
    {
        enablepolygonoffset(GL_POLYGON_OFFSET_FILL);
        Model::enableoffset = true;
    }
    if (Model::lastvertexarray)
    {
        glDisableClientState(GL_VERTEX_ARRAY);
        Model::lastvertexarray = NULL;
    }
    if (Model::lasttexcoordarray)
    {
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        Model::lasttexcoordarray = NULL;
    }

    Vector3 texgenS, texgenT;
    texgenS.x = c / (2 * shadowrad);
    texgenS.y = s / (2 * shadowrad);
    texgenS.z = -(x1 * c - y2 * s + o.x) * texgenS.x - (y2 * c + x1 * s + o.y) * texgenS.y;

    texgenT.x = s / (2 * shadowrad);
    texgenT.y = -c / (2 * shadowrad);
    texgenT.z = -(x1 * c - y2 * s + o.x) * texgenT.x - (y2 * c + x1 * s + o.y) * texgenT.y;

    ::rendershadow(int(floor(o.x - shadowrad)), int(floor(o.y - shadowrad)), int(ceil(o.x + shadowrad)), int(ceil(o.y + shadowrad)), texgenS, texgenT);
}

char *Mesh::shadowfile()
{
    // if (!saveshadows || m_name.empty())
    //     return NULL;

    // static string s;
    // char* dir = strrchr(m_name.data(), PATHDIV);
    // if (!dir)
    //     s[0] = '\0';
    // else
    //     copystring(s, filename, dir - filename + 2);
    // concatstring(s, "shadows.dat");
    // return s;
    return 0;
}

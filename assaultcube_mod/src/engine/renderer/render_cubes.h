#ifndef RENDERCUBES_H
#define RENDERCUBES_H
#include "cube.h"

struct strips
{ 
    vector<int> first; 
    vector<int> count; 
};

struct stripbatch
{
    int tex;
    strips tris, tristrips, quads;
};

/*
* ==========
* 
* ==========
*/
enum {
    STRIP_FLOOR = 1,
    STRIP_DELTA,
    STRIP_WALL
};

extern stripbatch skystrips;
extern stripbatch stripbatches[256];
extern uchar renderedtex[256];
extern int renderedtexs;
extern int striptype, striptex, oh, oy, ox, odir;                         // the o* vars are used by the stripification
extern int ol1r, ol1g, ol1b, ol2r, ol2g, ol2b;
extern float ofloor, oceil;
extern bool ohf;
extern int firstindex;
extern bool showm;
extern int ati_mda_bug;
extern int mergestrips;

#define RENDERSTRIPS(strips, type) \
    if(strips.first.length()) \
    { \
        if(hasMDA && !ati_mda_bug) glMultiDrawArrays(type, strips.first.getbuf(), strips.count.getbuf(), strips.first.length()); \
        else loopv(strips.first) glDrawArrays(type, strips.first[i], strips.count[i]); \
        strips.first.setsize(0); \
        strips.count.setsize(0); \
    }

#define stripend(verts) \
    if(striptype) { \
        int type = GL_TRIANGLE_STRIP, len = verts.length()-firstindex; \
        if(mergestrips) switch(len) { \
        case 3: type = GL_TRIANGLES; break; \
        case 4: type = GL_QUADS; swap(verts.last(), verts[verts.length()-2]); break; \
        } \
        addstrip(type, striptex, firstindex, len); \
        striptype = 0; \
    }

/*
* ==========
* 
* ==========
*/
void mipstats(int a, int b, int c);
void render_flat(int tex, int x, int y, int size, int h, sqr *l1, sqr *l2, sqr *l3, sqr *l4, bool isceil);
void render_flatdelta(int wtex, int x, int y, int size, float h1, float h2, float h3, float h4, sqr *l1, sqr *l2, sqr *l3, sqr *l4, bool isceil);
void render_square(int wtex, float floor1, float floor2, float ceil1, float ceil2, int x1, int y1, int x2, int y2, int size, sqr *l1, sqr *l2, bool topleft, int dir);
void render_tris(int x, int y, int size, bool topleft, sqr *h1, sqr *h2, sqr *s, sqr *t, sqr *u, sqr *v);
void resetcubes();
void setupstrips();
void addstrip(int type, int tex, int start, int n);
void renderstripssky();
void renderstrips();
// void rendershadow(int x, int y, int xs, int ys, const Vector3& texgenS, const Vector3& texgenT);

#endif
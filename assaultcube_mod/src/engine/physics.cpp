// physics.cpp: no physics books were hurt nor consulted in the construction of this code.
// All physics computations and constants were invented on the fly and simply tweaked until
// they "felt right", and have no basis in reality. Collision detection is simplistic but
// very robust (uses discrete steps at fixed fps).

#include "cube.h"
#include "physics.h"
#include "menus.h"
#include "renderer/render3D/ModelRender.h"
#include "renderer/render_hud.h"
#include "renderer/render_text.h"

#include "renderer/render3D/Camera3D.h"

#include "client/Client.h"
#include "client/clientgame.h"

#include "world/World.h"
#include "world/WorldIO.h"
#include "world/WorldEditing.h"

#include "bot/bot.h"

// sound
#include "sound/Sound.h"

/*
* ==========
* 
* ==========
*/
sgray sgr[SGRAYS*3];
sgray pat[SGRAYS*3]; // DEBUG 2011may27

/*
* ==========
* 
* ==========
*/
float raycube(const Vector3& o, const Vector3& ray, Vector3& surface)
{
    surface = Vector3(0, 0, 0);

    if(ray.iszero()) return -1;

    Vector3 v = o;
    float dist = 0, dx = 0, dy = 0, dz = 0;

    int nr;
    for(nr=0;nr<512;nr++) // sam's suggestion :: I found no map which got nr > 350
    {
        int x = int(v.x), y = int(v.y);
        if(x < 0 || y < 0 || x >= ssize || y >= ssize) return -1;
        sqr *s = S(x, y);
        float floor = s->floor, ceil = s->ceil;
        if(s->type==FHF) floor -= s->vdelta/4.0f;
        if(s->type==CHF) ceil += s->vdelta/4.0f;
        if(SOLID(s) || v.z < floor || v.z > ceil)
        {
            if((!dx && !dy) || s->wtex==DEFAULT_SKY || (!SOLID(s) && v.z > ceil && s->ctex==DEFAULT_SKY)) return -1;
            if(s->type!=CORNER)// && s->type!=FHF && s->type!=CHF)
            {
                if(dx<dy) surface.x = ray.x>0 ? -1 : 1;
                else surface.y = ray.y>0 ? -1 : 1;
                sqr *n = S(x+(int)surface.x, y+(int)surface.y);
                if(SOLID(n) || (v.z < floor && v.z < n->floor) || (v.z > ceil && v.z > n->ceil))
                {
                    surface = dx<dy ? Vector3(0, ray.y>0 ? -1 : 1, 0) : Vector3(ray.x>0 ? -1 : 1, 0, 0);
                    n = S(x+(int)surface.x, y+(int)surface.y);
                    if(SOLID(n) || (v.z < floor && v.z < n->floor) || (v.z > ceil && v.z > n->ceil))
                        surface = Vector3(0, 0, ray.z>0 ? -1 : 1);
                }
            }
            dist = max(dist-0.1f, 0.0f);
            break;
        }
        dx = ray.x ? (x + (ray.x > 0 ? 1 : 0) - v.x)/ray.x : 1e16f;
        dy = ray.y ? (y + (ray.y > 0 ? 1 : 0) - v.y)/ray.y : 1e16f;
        dz = ray.z ? ((ray.z > 0 ? ceil : floor) - v.z)/ray.z : 1e16f;
        if(dz < dx && dz < dy)
        {
            if(ray.z>0 && s->ctex==DEFAULT_SKY) return -1;
            if(s->type!=FHF && s->type!=CHF) surface.z = ray.z>0 ? -1 : 1;
            dist += dz;
            break;
        }
        float disttonext = 0.1f + min(dx, dy);
        v.add(Vector3(ray).mul(disttonext));
        dist += disttonext;
    }
    if (nr == 512) return -1;
    return dist;
}

bool raycubelos(const Vector3& from, const Vector3& to, float margin)
{
    Vector3 dir(to);
    dir.sub(from);
    float limit = dir.magnitude();
    dir.mul(1.0f/limit);
    Vector3 surface;
    float dist = raycube(from, dir, surface);
    return dist > max(limit - margin, 0.0f);
}

bool intersectbox(const Vector3& o, const Vector3& rad, const Vector3& from, const Vector3& to, Vector3* end) // if lineseg hits entity bounding box
{
    const Vector3* p;
    Vector3 v = to, w = o;
    v.sub(from);
    w.sub(from);
    float c1 = w.dot(v);

    if(c1<=0) p = &from;
    else
    {
        float c2 = v.squaredlen();
        if(c2<=c1) p = &to;
        else
        {
            float f = c1/c2;
            v.mul(f).add(from);
            p = &v;
        }
    }

    if(p->x <= o.x+rad.x
       && p->x >= o.x-rad.x
       && p->y <= o.y+rad.y
       && p->y >= o.y-rad.y
       && p->z <= o.z+rad.z
       && p->z >= o.z-rad.z)
    {
        if(end) *end = *p;
        return true;
    }
    return false;
}

bool intersectsphere(const Vector3& from, const Vector3& to, Vector3 center, float radius, float &dist)
{
    Vector3 ray(to);
    ray.sub(from);
    center.sub(from);
    float v = center.dot(ray),
          inside = radius*radius - center.squaredlen();
    if(inside < 0 && v < 0) return false;
    float raysq = ray.squaredlen(), d = inside*raysq + v*v;
    if(d < 0) return false;
    dist = (v - sqrtf(d)) / raysq;
    return dist >= 0 && dist <= 1;
}

bool intersectcylinder(const Vector3& from, const Vector3& to, const Vector3& start, const Vector3& end, float radius, float &dist)
{
    Vector3 d(end), m(from), n(to);
    d.sub(start);
    m.sub(start);
    n.sub(from);
    float md = m.dot(d),
          nd = n.dot(d),
          dd = d.squaredlen();
    if(md < 0 && md + nd < 0) return false;
    if(md > dd && md + nd > dd) return false;
    float nn = n.squaredlen(),
          mn = m.dot(n),
          a = dd*nn - nd*nd,
          k = m.squaredlen() - radius*radius,
          c = dd*k - md*md;
    if(fabs(a) < 0.005f)
    {
        if(c > 0) return false;
        if(md < 0) dist = -mn / nn;
        else if(md > dd) dist = (nd - mn) / nn;
        else dist = 0;
        return true;
    }
    else if(c > 0)
    {
        float b = dd*mn - nd*md,
              discrim = b*b - a*c;
        if(discrim < 0) return false;
        dist = (-b - sqrtf(discrim)) / a;
    }
    else dist = 0;
    float offset = md + dist*nd;
    if(offset < 0)
    {
        if(nd <= 0) return false;
        dist = -md / nd;
        if(k + dist*(2*mn + dist*nn) > 0) return false;
    }
    else if(offset > dd)
    {
        if(nd >= 0) return false;
        dist = (dd - md) / nd;
        if(k + dd - 2*md + dist*(2*(mn-nd) + dist*nn) > 0) return false;
    }
    return dist >= 0 && dist <= 1;
}

void createrays(Vector3& from, Vector3& to) // create random spread of rays for the shotgun
{
    // 2011jan17:ft: once this basic approach has been agreed upon this function should be optimized
    // 2011may27:ft: indeed
    Vector3 dir = Vector3(from).sub(to);
    float f = dir.magnitude() / 10.0f;
    dir.normalize();
    Vector3 spoke;
    spoke.orthogonal(dir);
    spoke.normalize();
    spoke.mul(f);
    loopk(3)
    {
        float rnddir = rndscale(2*M_PI);
        loopi(SGRAYS)
        {
            int j = k * SGRAYS;
            sgr[j+i].ds = k; //2011jun18 - damage-independent-section-indicator .. not: k==0 ? SGSEGDMG_O : (k==1? SGSEGDMG_M: SGSEGDMG_C);
            Vector3 p(spoke);
            float base = 0.0f;
            int wrange = 50;
            switch(sgr[j+i].ds)
            {
                case 0:/* SGSEGDMG_O:*/  base = SGCObase/100.0f; wrange = SGCOrange; break;
                case 1:/* SGSEGDMG_M:*/  base = SGCMbase/100.0f; wrange = SGCMrange; break;
                case 2:/* SGSEGDMG_C:*/
                default:          base = SGCCbase/100.0f; wrange = SGCCrange; break;
            }
            int rndmul = rnd(wrange);
            float veclen = base + rndmul/100.0f;
            p.mul( veclen );
        
            p.rotate( 2*M_PI/SGRAYS * i + rnddir , dir );
            Vector3 rray = Vector3(to);
            float nvl = veclen / ( ( SGCObase / 100.0f ) + ( SGCOrange / 100.0f ) );
            Vector3 pbv = Vector3( nvl, 0, 0);
            pbv.rotate( 2*M_PI/SGRAYS * i + rnddir, Vector3( 0, 0, 1) );
            pat[j+i].ds = int(veclen*100);
            pat[j+i].rv = pbv;
            rray.add(p);
            sgr[j+i].rv = rray;
        }
    }
}

/*
* ==========
* 
* ==========
*/
physent *hitplayer = NULL;

float GetCubeFloor(int x, int y)
{
    sqr *s = S(x, y);
    float floor = s->floor;
    if (s->type == FHF)
        floor -= (s->vdelta+S(x+1,y)->vdelta+S(x,y+1)->vdelta+S(x+1,y+1)->vdelta)/16.0f;
    return floor;
}

float GetCubeHeight(int x, int y)
{
    sqr *s = S(x, y);
    float ceil = s->ceil;
    if(s->type == CHF)
        ceil += (s->vdelta+S(x+1,y)->vdelta+S(x,y+1)->vdelta+S(x+1,y+1)->vdelta)/16.0f;
    return ceil;
}

void TraceLine(Vector3 from, Vector3 to, dynent *pTracer, bool CheckPlayers, traceresult_s *tr, bool SkipTags)
{
    tr->end = from;
    tr->collided = false;
    
    static float flNearestDist, flDist;
    static Vector3 v;
    static bool solid;

    flNearestDist = 9999.0f;
    
    if(OUTBORD((int)from.x, (int)from.y)) return;

    // Check if the 'line' collides with entities like mapmodels
    loopv(ents)
    {
        entity &e = ents[i];
        if(e.type!=MAPMODEL) continue; // Only check map models for now
            
        MapModelInfo_S* mmi = GetMapModelInfo(e.attr2);
        if (mmi == nullptr) {
            continue;;
        }
        if(!mmi->h) {
            continue;
        }

        float lo = (float)(S(e.x, e.y)->floor+mmi->zoff+e.attr3);
        float hi = lo+mmi->h;
        float z = (fabs(from.z-lo) < fabs(from.z-hi)) ? lo : hi;           
        // makevec(&v, e.x, e.y, z);
        v.x = e.x;   
        v.y = e.y;   
        v.z = z;   
        flDist = GetDistance(from, v); 
            
        if ((flDist < flNearestDist) && (intersect(&e, from, to, &tr->end)))
        {
            flNearestDist = GetDistance(from, tr->end);
            tr->collided = true;
        }
    }

    if (CheckPlayers)
    {
        // Check if the 'line' collides with players
        loopv(players)
        {
            playerent *d = players[i];
            if(!d || (d==pTracer) || (d->state != CS_ALIVE)) continue; // Only check valid players
                
            flDist = GetDistance(from, d->origin); 
            
            if ((flDist < flNearestDist) && (intersect(d, from, to, &tr->end)))
            {
                flNearestDist = flDist;
                tr->collided = true;
            }
        }

        // Check if the 'line' collides with the local player(player1)
        playerent *d = player1; // Shortcut
        if (d && (d!=pTracer) && !BotManager.m_pBotToView && (d->state == CS_ALIVE))
        {
            flDist = GetDistance(from, d->origin); 
            
            if ((flDist < flNearestDist) && (intersect(d, from, to, &tr->end)))
            {
                flNearestDist = flDist;
                tr->collided = true;
            }
        }          
    }


    float dx = to.x-from.x;
    float dy = to.y-from.y; 
    int steps = (int)(sqrt(dx*dx+dy*dy)/0.9);
    if(!steps) // If from and to are on the same cube...
    {
        if (GetDistance(from, to) < flNearestDist)         
        {
            tr->end = to;
            sqr *s = S(int(from.x), int(from.y));
            float flr = GetCubeFloor(int(from.x), int(from.y));
            solid = ((!SkipTags || !s->tag) && SOLID(s));
            if (solid || (to.z < flr) || (to.z > s->ceil))
            {
                tr->collided = true;
                tr->end.z = (fabs(to.z-s->ceil) < fabs(to.z-flr)) ? s->ceil : flr;
            }
        }
        return;
    }
    
    float x = from.x;
    float y = from.y;
    int i = 0;
    Vector3 endcube = from;
    
    // Now check if the 'line' is hit by a cube
    while(i<steps)
    {
        if(OUTBORD((int)x, (int)y)) break;
        if (GetDistance(from, endcube) >= flNearestDist) break;
        sqr *s = S(int(x), int(y));
        solid = ((!SkipTags || !s->tag) && SOLID(s));
        if(solid) break;
        float floor = s->floor;
        if(s->type==FHF) floor -= s->vdelta/4.0f;
        float ceil = s->ceil;
        if(s->type==CHF) ceil += s->vdelta/4.0f;
        float rz = from.z-((from.z-to.z)*(i/(float)steps));
        if(rz<floor || rz>ceil) break;
    
        endcube.x = x;
        endcube.y = y;
        endcube.z = rz;
        x += dx/(float)steps;
        y += dy/(float)steps;
        i++;
    }

    if ((i>=steps) && !tr->collided)
    {
        tr->end = to;
    }
    else
    {
        tr->collided = true;
        if (GetDistance(from, endcube) < flNearestDist)
            tr->end = endcube;
    }

    return;
}

bool plcollide(physent *d, physent *o, float &headspace, float &hi, float &lo)          // collide with physent
{
    if(o->state!=CS_ALIVE || !o->cancollide) return false;
    const float r = o->radius+d->radius;
    const Vector3 dr = Vector3(o->origin.x-d->origin.x,o->origin.y-d->origin.y,0);
    const float deyeheight = d->eyeheight, oeyeheight = o->eyeheight;
    if((d->type==ENT_PLAYER && o->type==ENT_PLAYER ? dr.sqrxy() < r*r : fabs(dr.x)<r && fabs(dr.y)<r) && dr.dotxy(d->vel) >= 0.0f)
    {
        if(d->origin.z-deyeheight<o->origin.z-oeyeheight) { if(o->origin.z-oeyeheight<hi) hi = o->origin.z-oeyeheight-1; }
        else if(o->origin.z+o->aboveeye>lo) lo = o->origin.z+o->aboveeye+1;

        if(fabs(o->origin.z-d->origin.z)<o->aboveeye+deyeheight) { hitplayer = o; return true; }
        headspace = d->origin.z-o->origin.z-o->aboveeye-deyeheight;
        if(headspace<0) headspace = 10;
    }
    return false;
}

bool cornertest(int mip, int x, int y, int dx, int dy, int &bx, int &by, int &bs)    // recursively collide with a mipmapped corner cube
{
    sqr *w = wmip[mip];
    int mfactor = sfactor - mip;
    bool stest = SOLID(SWS(w, x+dx, y, mfactor)) && SOLID(SWS(w, x, y+dy, mfactor));
    mip++;
    x /= 2;
    y /= 2;
    if(SWS(wmip[mip], x, y, mfactor-1)->type==CORNER)
    {
        bx = x<<mip;
        by = y<<mip;
        bs = 1<<mip;
        return cornertest(mip, x, y, dx, dy, bx, by, bs);
    }
    return stest;
}

bool mmcollide(physent *d, float &hi, float &lo)           // collide with a mapmodel
{
    const float eyeheight = d->eyeheight;
    const float playerheight = eyeheight + d->aboveeye;
    loopv(ents)
    {
        entity &e = ents[i];
        // if(e.type==CLIP || (e.type == PLCLIP && d->type == ENT_PLAYER))
        if (e.type==CLIP || (e.type == PLCLIP && (d->type == ENT_BOT || d->type == ENT_PLAYER || (d->type == ENT_BOUNCE && ((bounceent *)d)->plclipped)))) // don't allow bots to hack themselves into plclips - Bukz 2011/04/14
        {
            if(fabs(e.x-d->origin.x) < e.attr2 + d->radius && fabs(e.y-d->origin.y) < e.attr3 + d->radius)
            {
                const float cz = float(S(e.x, e.y)->floor+e.attr1), ch = float(e.attr4);
                const float dz = d->origin.z-d->eyeheight;
                if(dz < cz - 0.001) { if(cz<hi) hi = cz; }
                else if(cz+ch>lo) lo = cz+ch;
                if(hi-lo < playerheight) return true;
            }
        }
        else if(e.type==MAPMODEL)
        {
            MapModelInfo_S* mmi = GetMapModelInfo(e.attr2);
            if(mmi == nullptr || !mmi->h) continue;
            const float r = mmi->rad+d->radius;
            if(fabs(e.x-d->origin.x)<r && fabs(e.y-d->origin.y)<r)
            {
                const float mmz = float(S(e.x, e.y)->floor+mmi->zoff+e.attr3);
                const float dz = d->origin.z-eyeheight;
                if(dz<mmz) { if(mmz<hi) hi = mmz; }
                else if(mmz+mmi->h>lo) lo = mmz+mmi->h;
                if(hi-lo < playerheight) return true;
            }
        }
    }
    return false;
}

bool objcollide(physent *d, const Vector3& objpos, float objrad, float objheight) // collide with custom/typeless objects
{
    const float r = d->radius+objrad;
    if(fabs(objpos.x-d->origin.x)<r && fabs(objpos.y-d->origin.y)<r)
    {
        const float maxdist = (d->eyeheight+d->aboveeye+objheight)/2.0f;
        const float dz = d->origin.z+(-d->eyeheight+d->aboveeye)/2.0f;
        const float objz = objpos.z+objheight/2.0f;
        return dz-objz <= maxdist && dz-objz >= -maxdist;
    }
    return false;
}

// all collision happens here
// spawn is a dirty side effect used in spawning
// drop & rise are supplied by the physics below to indicate gravity/push for current mini-timestep
static int cornersurface = 0;

bool collide(physent *d, bool spawn, float drop, float rise, int level) // levels 1 = map, 2 = players, 4 = models, default: 1+2+4
{
    cornersurface = 0;
    const float fx1 = d->origin.x-d->radius;     // figure out integer cube rectangle this entity covers in map
    const float fy1 = d->origin.y-d->radius;
    const float fx2 = d->origin.x+d->radius;
    const float fy2 = d->origin.y+d->radius;
    const int x1 = int(fx1);
    const int y1 = int(fy1);
    const int x2 = int(fx2);
    const int y2 = int(fy2);
    float hi = 127, lo = -128;
    const float eyeheight = d->eyeheight;
    const float playerheight = eyeheight + d->aboveeye;

    if(level&1) for(int y = y1; y<=y2; y++) for(int x = x1; x<=x2; x++)     // collide with map
    {
        if(OUTBORD(x,y)) return true;
        sqr *s = S(x,y);
        float ceil = s->ceil;
        float floor = s->floor;
        switch(s->type)
        {
            case SOLID:
                return true;

            case CORNER:
            {
                int bx = x, by = y, bs = 1;
                cornersurface = 1;
                if((x==x1 && y==y2 && cornertest(0, x, y, -1,  1, bx, by, bs) && fx1-bx<=fy2-by)
                || (x==x2 && y==y1 && cornertest(0, x, y,  1, -1, bx, by, bs) && fx2-bx>=fy1-by) || !(++cornersurface)
                || (x==x1 && y==y1 && cornertest(0, x, y, -1, -1, bx, by, bs) && fx1-bx+fy1-by<=bs)
                || (x==x2 && y==y2 && cornertest(0, x, y,  1,  1, bx, by, bs) && fx2-bx+fy2-by>=bs))
                    return true;
                cornersurface = 0;
                break;
            }

            case FHF:       // FIXME: too simplistic collision with slopes, makes it feels like tiny stairs
                floor -= (s->vdelta+S(x+1,y)->vdelta+S(x,y+1)->vdelta+S(x+1,y+1)->vdelta)/16.0f;
                break;

            case CHF:
                ceil += (s->vdelta+S(x+1,y)->vdelta+S(x,y+1)->vdelta+S(x+1,y+1)->vdelta)/16.0f;

        }
        if(ceil<hi) hi = ceil;
        if(floor>lo) lo = floor;
    }

    if(level&1 && hi-lo < playerheight) return true;

    float headspace = 10.0f;

    if( level&2 && d->type!=ENT_CAMERA)
    {
        loopv(players)       // collide with other players
        {
            playerent *o = players[i];
            if(!o || o==d || (o==player1 && d->type==ENT_CAMERA)) continue;
            if(plcollide(d, o, headspace, hi, lo)) return true;
        }
        if(d!=player1) if(plcollide(d, player1, headspace, hi, lo)) return true;
    }

    headspace -= 0.01f;
    if( level&4 && mmcollide(d, hi, lo)) return true;    // collide with map models

    if(spawn)
    {
        d->origin.z = lo+eyeheight;       // just drop to floor (sideeffect)
        d->onfloor = true;
    }
    else
    {
        const float spacelo = d->origin.z-eyeheight-lo;
        if(spacelo<0)
        {
            if(spacelo>-0.01)
            {
                d->origin.z = lo+eyeheight;   // stick on step
            }
            else if(spacelo>-1.26f && d->type!=ENT_BOUNCE) d->origin.z += rise;       // rise thru stair
            else return true;
        }
        else
        {
            d->origin.z -= min(min(drop, spacelo), headspace);       // gravity
        }

        const float spacehi = hi-(d->origin.z+d->aboveeye);
        if(spacehi<0)
        {
            if(spacehi<-0.1) return true;     // hack alert!
            if(spacelo>0.1f) d->origin.z = hi-d->aboveeye; // glue to ceiling if in midair
            d->vel.z = 0;                     // cancel out jumping velocity
        }

        const float floorclamp = d->crouching ? 0.1f : 0.01f;
        d->onfloor = d->origin.z-eyeheight-lo < floorclamp;
    }
    return false;
}

int intersect(playerent *d, const Vector3& from, const Vector3& to, Vector3* end)
{
    float dist;
    if(d->head.x >= 0)
    {
        if(intersectsphere(from, to, d->head, HEADSIZE, dist))
        {
            if(end) (*end = to).sub(from).mul(dist).add(from);
            return 2;
        }
    }
    float y = d->viewAngles.y*RAD, p = (d->viewAngles.x/4+90)*RAD, c = cosf(p);
    Vector3 bottom(d->origin), top(sinf(y)*c, -cosf(y)*c, sinf(p))/*, mid(top)*/;
    bottom.z -= d->eyeheight;
    float h = d->eyeheight /*+ d->aboveeye*/; // this mod makes the shots pass over the shoulders
//     mid.mul(h*0.5).add(bottom);            // this mod divides the hitbox in 2
    top.mul(h).add(bottom);
    if( intersectcylinder(from, to, bottom, top, d->radius, dist) ) // FIXME if using 2 hitboxes
    {
        if(end) (*end = to).sub(from).mul(dist).add(from);
        return 1;
    }
    return 0;

#if 0
    const float eyeheight = d->eyeheight;
    Vector3 o(d->origin);
    o.z += (d->aboveeye - eyeheight)/2;
    return intersectbox(o, Vector3(d->radius, d->radius, (d->aboveeye + eyeheight)/2), from, to, end) ? 1 : 0;
#endif
}

bool intersect(entity *e, const Vector3& from, const Vector3& to, Vector3* end)
{
    MapModelInfo_S* mmi = GetMapModelInfo(e->attr2);
    if(mmi == nullptr || !mmi->h) return false;

    float lo = float(S(e->x, e->y)->floor+mmi->zoff+e->attr3);
    return intersectbox(Vector3(e->x, e->y, lo+mmi->h/2.0f), Vector3(mmi->rad, mmi->rad, mmi->h/2.0f), from, to, end);
}

playerent *intersectclosest(const Vector3& from, const Vector3& to, playerent *at, float &bestdist, int &hitzone, bool aiming)
{
    playerent *best = NULL;
    bestdist = 1e16f;
    int zone;
    if(at!=player1 && player1->state==CS_ALIVE && (zone = intersect(player1, from, to)))
    {
        best = player1;
        bestdist = at->origin.dist(player1->origin);
        hitzone = zone;
    }
    loopv(players)
    {
        playerent *o = players[i];
        if(!o || o==at || (o->state!=CS_ALIVE && (aiming || (o->state!=CS_EDITING && o->state!=CS_LAGGED)))) continue;
        float dist = at->origin.dist(o->origin);
        if(dist < bestdist && (zone = intersect(o, from, to)))
        {
            best = o;
            bestdist = dist;
            hitzone = zone;
        }
    }
    return best;
}

playerent *playerincrosshair()
{
    if(camera1->type == ENT_PLAYER || (camera1->type == ENT_CAMERA && player1->spectatemode == SM_DEATHCAM))
    {
        float dist;
        int hitzone;
        return intersectclosest(camera1->origin, worldpos, (playerent *)camera1, dist, hitzone, false);
    }
    else return NULL;
}

/*
* ==========
*
* ==========
*/
VARP(maxroll, 0, 0, 20); // note: when changing max value, fix network transmission
//VAR(recoilbackfade, 0, 100, 1000);

void resizephysent(physent *pl, int moveres, int curtime, float min, float max)
{
    if(pl->eyeheightvel==0.0f) return;

    const bool water = hdr.waterlevel>pl->origin.z;
    const float speed = curtime*pl->maxspeed/(water ? 2000.0f : 1000.0f);
    float h = pl->eyeheightvel * speed / moveres;

    loopi(moveres)
    {
        pl->eyeheight += h;
        pl->origin.z += h;
        if(collide(pl))
        {
            pl->eyeheight -= h; // collided, revert mini-step
            pl->origin.z -= h;
            break;
        }
        if(pl->eyeheight<min) // clamp to min
        {
            pl->origin.z += min - pl->eyeheight;
            pl->eyeheight = min;
            pl->eyeheightvel = 0.0f;
            break;
        }
        if(pl->eyeheight>max)
        {
            pl->origin.z -= pl->eyeheight - max;
            pl->eyeheight = max;
            pl->eyeheightvel = 0.0f;
            break;
        }
    }
}

// main physics routine, moves a player/monster for a curtime step
// moveres indicated the physics precision (which is lower for monsters and multiplayer prediction)
// local is false for multiplayer prediction

void clamproll(physent *pl)
{
    if(pl->viewAngles.z > maxroll) pl->viewAngles.z = maxroll;
    else if(pl->viewAngles.z < -maxroll) pl->viewAngles.z = -maxroll;
}

float var_f = 0;
int var_i = 0;
bool var_b = true;

FVARP(flyspeed, 1.0, 2.0, 5.0);

void moveplayer(physent *pl, int moveres, bool local, int curtime)
{
    bool water = false;
    const bool editfly = pl->state==CS_EDITING;
    const bool specfly = pl->type==ENT_PLAYER && ((playerent *)pl)->spectatemode==SM_FLY;
    const bool isfly = editfly || specfly;

    Vector3 d;      // vector of direction we ideally want to move in

    float drop = 0, rise = 0;

    if(pl->type==ENT_BOUNCE)
    {
        bounceent* bounce = (bounceent *) pl;
        water = hdr.waterlevel>pl->origin.z;

        const float speed = curtime*pl->maxspeed/(water ? 2000.0f : 1000.0f);
        const float friction = water ? 20.0f : (pl->onfloor || isfly ? 6.0f : 30.0f);
        const float fpsfric = max(friction*20.0f/curtime, 1.0f);

        if(pl->onfloor) // apply friction
        {
            pl->vel.mul(fpsfric-1);
        pl->vel.div(fpsfric);
        }
        else // apply gravity
        {
            const float CUBES_PER_METER = 4; // assumes 4 cubes make up 1 meter
            const float BOUNCE_MASS = 0.5f; // sane default mass of 0.5 kg
            const float GRAVITY = BOUNCE_MASS*9.81f/CUBES_PER_METER/1000.0f;
            bounce->vel.z -= GRAVITY*curtime;
        }

        d = bounce->vel;
        d.mul(speed);
        if(water) d.div(6.0f); // incorrect

        // rotate
        float rotspeed = bounce->rotspeed*d.magnitude();
        pl->viewAngles.x = fmod(pl->viewAngles.x+rotspeed, 360.0f);
        pl->viewAngles.y = fmod(pl->viewAngles.y+rotspeed, 360.0f);
    }
    else // fake physics for player ents to create _the_ cube movement (tm)
    {
        const int timeinair = pl->timeinair;
        int move = pl->onladder && !pl->onfloor && pl->move == -1 ? 0 : pl->move; // movement on ladder
        water = hdr.waterlevel>pl->origin.z-0.5f;

        float chspeed = 0.4f;
        if(!(pl->onfloor || pl->onladder)) chspeed = 1.0f;

        const bool crouching = pl->crouching || pl->eyeheight < pl->maxeyeheight;
        const float speed = curtime/(water ? 2000.0f : 1000.0f)*pl->maxspeed*(crouching && pl->state != CS_EDITING ? chspeed : 1.0f)*(pl==player1 && isfly ? flyspeed : 1.0f);
        const float friction = water ? 20.0f : (pl->onfloor || isfly ? 6.0f : (pl->onladder ? 1.5f : 30.0f));
        const float fpsfric = max(friction/curtime*20.0f, 1.0f);

        d.x = (float)(move*cosf(RAD*(pl->viewAngles.y-90)));
        d.y = (float)(move*sinf(RAD*(pl->viewAngles.y-90)));
        d.z = 0.0f;

        if(isfly || water)
        {
            d.x *= (float)cosf(RAD*(pl->viewAngles.x));
            d.y *= (float)cosf(RAD*(pl->viewAngles.x));
            d.z = (float)(move*sinf(RAD*(pl->viewAngles.x)));
        }

        d.x += (float)(pl->strafe*cosf(RAD*(pl->viewAngles.y-180)));
        d.y += (float)(pl->strafe*sinf(RAD*(pl->viewAngles.y-180)));

        pl->vel.mul(fpsfric-1.0f);   // slowly apply friction and direction to velocity, gives a smooth movement
        pl->vel.add(d);
        pl->vel.div(fpsfric);
        d = pl->vel;
        d.mul(speed);

        if(editfly)                // just apply velocity
        {
            pl->origin.add(d);
            if(pl->jumpnext && !pl->trycrouch)
            {
                pl->jumpnext = true; // fly directly upwards while holding jump keybinds
                pl->vel.z = 0.5f;
            }
            else if (pl->trycrouch && !pl->jumpnext)
            {
                pl->vel.z = -0.5f; // fly directly down while holding crouch keybinds
            }
        }
        else if(specfly)
        {
            rise = speed/moveres/1.2f;
            if(pl->jumpnext)
            {
                pl->jumpnext = false;
                pl->vel.z = 2;
            }
        }
        else                        // apply velocity with collisions
        {
            if(pl->type!=ENT_CAMERA)
            {
                if(pl->onladder)
                {
                    const float climbspeed = 1.0f;

                    if(pl->type==ENT_BOT && pl->state == CS_ALIVE) pl->vel.z = climbspeed; // bots climb upwards only
                    else if(pl->type==ENT_PLAYER)
                    {
                        if(((playerent *)pl)->k_up) pl->vel.z = climbspeed;
                        else if(((playerent *)pl)->k_down) pl->vel.z = -climbspeed;
                    }
                    pl->timeinair = 0;
                }
                else
                {
                    if(pl->onfloor || water)
                    {
                        if(pl->jumpnext)
                        {
                            pl->jumpnext = false;
                            bool doublejump = pl->lastjump && lastmillis-pl->lastjump < 250 && pl->strafe != 0 && pl->lastjumpheight != 0 && pl->lastjumpheight != pl->origin.z;
                            pl->lastjumpheight = pl->origin.z;
                            pl->vel.z = 2.0f; // physics impulse upwards
                            if(doublejump) // more velocity on double jump
                            {
                                pl->vel.mul(1.25f);
                            }
                            if(water) // dampen velocity change even harder, gives correct water feel
                            {
                                pl->vel.x /= 8.0f;
                                pl->vel.y /= 8.0f;
                            }
                            else if(pl==player1 || pl->type!=ENT_PLAYER) audiomgr.playsoundc(S_JUMP, pl);
                            pl->lastjump = lastmillis;
                        }
                        pl->timeinair = 0;
                        pl->crouchedinair = false;
                    }
                    else
                    {
                        pl->timeinair += curtime;
                        if (pl->trycrouch && !pl->crouching && !pl->crouchedinair && pl->state!=CS_EDITING) {
                            pl->vel.z += 0.3f;
                            pl->crouchedinair = true;
                        }
                    }
                }

                if(timeinair > 200 && !pl->timeinair)
                {
                    int sound = timeinair > 800 ? S_HARDLAND : S_SOFTLAND;
                    if(pl->state!=CS_DEAD)
                    {
                        if(pl==player1 || pl->type!=ENT_PLAYER) audiomgr.playsoundc(sound, pl);
                    }
                }
            }

            const float gravity = 20.0f;
            float dropf = (gravity-1)+pl->timeinair/15.0f;         // incorrect, but works fine
            if(water) { dropf = 5; pl->timeinair = 0; }            // float slowly down in water
            if(pl->onladder) { dropf = 0; pl->timeinair = 0; }

            drop = dropf*curtime/gravity/100/moveres;              // at high fps, gravity kicks in too fast
            rise = speed/moveres/1.2f;                             // extra smoothness when lifting up stairs
            if(pl->maxspeed-16.0f>0.5f) pl += 0xF0F0;
        }
    }

    bool collided = false;
    Vector3 oldorigin = pl->origin;

    if(!editfly) loopi(moveres)                                // discrete steps collision detection & sliding
    {
        const float f = 1.0f/moveres;

        // try move forward
        pl->origin.x += f*d.x;
        pl->origin.y += f*d.y;
        pl->origin.z += f*d.z;
        hitplayer = NULL;
        if(!collide(pl, false, drop, rise)) continue;
        else collided = true;
        if(pl->type==ENT_BOUNCE && cornersurface)
        { // try corner bounce
            float ct2f = cornersurface == 2 ? -1.0 : 1.0;
            Vector3 oo = pl->origin, xd = d;
            xd.x = d.y * ct2f;
            xd.y = d.x * ct2f;
            pl->origin.x += f * (-d.x + xd.x);
            pl->origin.y += f * (-d.y + xd.y);
            if(!collide(pl, false, drop, rise))
            {
                d = xd;
                float sw = pl->vel.x * ct2f;
                pl->vel.x = pl->vel.y * ct2f;
                pl->vel.y = sw;
                pl->vel.mul(0.7f);
                continue;
            }
            pl->origin = oo;
        }
        if(pl->type==ENT_CAMERA || (pl->type==ENT_PLAYER && pl->state==CS_DEAD && ((playerent *)pl)->spectatemode != SM_FLY))
        {
            pl->origin.x -= f*d.x;
            pl->origin.y -= f*d.y;
            pl->origin.z -= f*d.z;
            break;
        }
        if(pl->type!=ENT_BOUNCE && hitplayer)
        {
            Vector3 dr(hitplayer->origin.x-pl->origin.x,hitplayer->origin.y-pl->origin.y,0);
            float invdist = ufInvSqrt(dr.sqrxy()),
                  push = (invdist < 10.0f ? dr.dotxy(d)*1.1f*invdist : dr.dotxy(d) * 11.0f);

            pl->origin.x -= f*d.x*push;
            pl->origin.y -= f*d.y*push;
            if(i==0 && pl->type==ENT_BOT) pl->viewAngles.y += (dr.cxy(d)>0 ? 2:-2); // force the bots to change direction
            if( !collide(pl, false, drop, rise) ) continue;
            pl->origin.x += f*d.x*push;
            pl->origin.y += f*d.y*push;
        }
        if (cornersurface)
        {
            float ct2f = (cornersurface == 2 ? -1.0 : 1.0);
            float diag = f*d.magnitudexy()*2;
            Vector3 vd = Vector3((d.y*ct2f+d.x >= 0.0f ? diag : -diag), (d.x*ct2f+d.y >= 0.0f ? diag : -diag), 0);
            pl->origin.x -= f*d.x;
            pl->origin.y -= f*d.y;

            pl->origin.x += vd.x;
            pl->origin.y += vd.y;
            if(!collide(pl, false, drop, rise))
            {
                d.x = vd.x; d.y = vd.y;
                continue;
            }
            pl->origin.x -= vd.x;
            pl->origin.y -= vd.y;
        }
        else
        {
#define WALKALONGAXIS(x,y) \
            pl->origin.x -= f*d.x; \
            if(!collide(pl, false, drop, rise)) \
            { \
                d.x = 0; \
                if(pl->type==ENT_BOUNCE) { pl->vel.x = -pl->vel.x; pl->vel.mul(0.7f); } \
                continue; \
            } \
            pl->origin.x += f*d.x;
            // player stuck, try slide along y axis
            WALKALONGAXIS(x,y);
            // still stuck, try x axis
            WALKALONGAXIS(y,x);
        }
//         try just dropping down
        pl->origin.x -= f*d.x;
        pl->origin.y -= f*d.y;
        if(!collide(pl, false, drop, rise))
        {
            d.y = d.x = 0;
            continue;
        }
        pl->origin.z -= f*d.z;
        if(pl->type==ENT_BOUNCE) { pl->vel.z = -pl->vel.z; pl->vel.mul(0.5f); }
        break;
    }

    pl->stuck = (oldorigin==pl->origin);
    if(collided) pl->oncollision();
    else pl->onmoved(oldorigin.sub(pl->origin));

    if(pl->type==ENT_CAMERA) return;

    if(pl->type!=ENT_BOUNCE && pl==player1)
    {
        // automatically apply smooth roll when strafing
        if(pl->strafe==0)
        {
            pl->viewAngles.z = pl->viewAngles.z/(1+(float)sqrt((float)curtime)/25);
        }
        else
        {
            pl->viewAngles.z += pl->strafe*curtime/-30.0f;
            clamproll(pl);
        }

        // smooth pitch
        const float fric = 6.0f/curtime*20.0f;
        pl->viewAngles.x += pl->pitchvel*(curtime/1000.0f)*pl->maxspeed*(pl->crouching ? 0.75f : 1.0f);
        pl->pitchvel *= fric-3;
        pl->pitchvel /= fric;
        /*extern int recoiltest;
        if(recoiltest)
        {
            if(pl->pitchvel < 0.05f && pl->pitchvel > 0.001f) pl->pitchvel -= recoilbackfade/100.0f; // slide back
        }
        else*/ if(pl->pitchvel < 0.05f && pl->pitchvel > 0.001f) pl->pitchvel -= ((playerent *)pl)->weaponsel->m_pInfo->recoilbackfade/100.0f; // slide back
        if(pl->pitchvel) fixcamerarange(pl); // fix pitch if necessary
    }

    // play sounds on water transitions
    if(pl->type!=ENT_CAMERA)
    {
        if(!pl->inwater && water)
        {
            if(!pl->lastsplash || lastmillis-pl->lastsplash>500)
            {
                audiomgr.playsound(S_SPLASH2, pl);
                pl->lastsplash = lastmillis;
            }
            if(pl==player1) pl->vel.z = 0;
        }
        else if(pl->inwater && !water) audiomgr.playsound(S_SPLASH1, &pl->origin);
        pl->inwater = water;
    }

    // store previous locations of all players/bots
    if(pl->type==ENT_PLAYER || pl->type==ENT_BOT)
    {
        ((playerent *)pl)->history.update(pl->origin, lastmillis);
    }

    // apply volume-resize when crouching
    if(pl->type==ENT_PLAYER || pl->type==ENT_BOT)
    {
//         if(pl==player1 && !(intermission || player1->onladder || (pl->trycrouch && !player1->onfloor && player1->timeinair > 50))) updatecrouch(player1, player1->trycrouch);
        if(!intermission) updatecrouch((playerent *)pl, pl->trycrouch);
        const float croucheyeheight = pl->maxeyeheight*3.0f/4.0f;
        resizephysent(pl, moveres, curtime, croucheyeheight, pl->maxeyeheight);
    }
}

const int PHYSFPS = 200;
const int PHYSFRAMETIME = 1000 / PHYSFPS;
int physsteps = 0, physframetime = PHYSFRAMETIME, lastphysframe = 0;

void physicsframe()          // optimally schedule physics frames inside the graphics frames
{
    int diff = lastmillis - lastphysframe;
    if(diff <= 0) physsteps = 0;
    else
    {
        extern int gamespeed;
        physframetime = clamp((PHYSFRAMETIME*gamespeed)/100, 1, PHYSFRAMETIME);
        physsteps = (diff + physframetime - 1)/physframetime;
        lastphysframe += physsteps * physframetime;
    }
}

VAR(physinterp, 0, 1, 1);

void interppos(physent *pl)
{
    pl->origin = pl->newpos;
    pl->origin.z += pl->eyeheight;

    int diff = lastphysframe - lastmillis;
    if(diff <= 0 || !physinterp) return;

    Vector3 deltapos(pl->deltapos);
    deltapos.mul(min(diff, physframetime)/float(physframetime));
    pl->origin.add(deltapos);
}

void moveplayer(physent *pl, int moveres, bool local)
{
    if(physsteps <= 0)
    {
        if(local) interppos(pl);
        return;
    }

    if(local)
    {
        pl->origin = pl->newpos;
        pl->origin.z += pl->eyeheight;
    }
    loopi(physsteps-1) moveplayer(pl, moveres, local, physframetime);
    if(local) pl->deltapos = pl->origin;
    moveplayer(pl, moveres, local, physframetime);
    if(local)
    {
        pl->newpos = pl->origin;
        pl->deltapos.sub(pl->newpos);
        pl->newpos.z -= pl->eyeheight;
        interppos(pl);
    }
}

void movebounceent(bounceent *p, int moveres, bool local)
{
    moveplayer(p, moveres, local);
}

// movement input code

#define dir(name,v,d,s,os) void name(bool isdown) { player1->s = isdown; player1->v = isdown ? d : (player1->os ? -(d) : 0); player1->lastmove = lastmillis; }

dir(backward, move,   -1, k_down,  k_up)
dir(forward,  move,    1, k_up,    k_down)
dir(left,     strafe,  1, k_left,  k_right)
dir(right,    strafe, -1, k_right, k_left)

void attack(bool on)
{
    if(intermission) return;
    if(editmode) editdrag(on);
    else if(player1->state==CS_DEAD)
    {
        if(!on) tryrespawn();
    }
    else player1->attacking = on;
}

void jumpn(bool on)
{
    // if(intermission) return;
    // if(player1->isspectating())
    // {
    //     if(lastmillis - player1->respawnoffset > 1000 && on) togglespect();
    // }
    // else if(player1->crouching) return;
    // else player1->jumpnext = on;
}

void updatecrouch(playerent *p, bool on)
{
    if(p->crouching == on) return;
    if(p->state == CS_EDITING) return; // don't apply regular crouch physics in editfly
    const float crouchspeed = 0.6f;
    p->crouching = on;
    p->eyeheightvel = on ? -crouchspeed : crouchspeed;
    if(p==player1) audiomgr.playsoundc(on ? S_CROUCH : S_UNCROUCH);
}

void crouch(bool on)
{
    // if(player1->isspectating()) return;
    // player1->trycrouch = on;
}

int inWater(int *type)
{
    if(hdr.waterlevel > (*type ? player1->origin.z : (player1->origin.z - player1->eyeheight))) return 1;
    else return 0;
}

COMMAND(backward, "d");
COMMAND(forward, "d");
COMMAND(left, "d");
COMMAND(right, "d");
COMMANDN(jump, jumpn, "d");
COMMAND(attack, "d");
COMMAND(crouch, "d");
COMMAND(inWater, "i");

void fixcamerarange(physent *cam)
{
    const float MAXPITCH = 90.0f;
    if(cam->viewAngles.x>MAXPITCH) cam->viewAngles.x = MAXPITCH;
    if(cam->viewAngles.x<-MAXPITCH) cam->viewAngles.x = -MAXPITCH;
    while(cam->viewAngles.y<0.0f) cam->viewAngles.y += 360.0f;
    while(cam->viewAngles.y>=360.0f) cam->viewAngles.y -= 360.0f;
}

FVARP(sensitivity, 1e-3f, 3.0f, 1000.0f);
FVARP(scopesensscale, 1e-3f, 0.5f, 1000.0f);
FVARP(sensitivityscale, 1e-3f, 1, 1000);
FVARP(scopesens, 0, 0, 1000);
VARP(scopesensfeel, 0, 0, 1);
VARP(invmouse, 0, 0, 1);
FVARP(mouseaccel, 0, 0, 1000);
FVARP(mfilter, 0.0f, 0.0f, 6.0f);
VARP(autoscopesens, 0, 0, 1);

float testsens=0;
bool senst=0;
int tsens(int x)
{
    static bool highlock=0,lowlock=0;
    static bool hightry=0,lowtry=0;
    static float sensn=0,sensl=0,sensh=0;
    static int nstep=1;
    if (x==-2000) {  // RENDERING PART!!!
        if(senst) {
        draw_textf(
        "\fJSensitivity Training (hotkeys):\n\fE1. try High Sens. %s\n2. try Low Sens. %s\n\fJ%s :"
        "\fE\n3. choose: High Sens.\n4. choose: Low Sens.\n\fIrepeat the steps above until the training stops.\n\f35. Stop Training.",
        VIRTW/4  , VIRTH/3,
        hightry?"(TRIED)":"" , lowtry?"(TRIED)":"",
        hightry&&lowtry?"after trying both choose the one you liked most":"now you can choose the sensitivity you preferred");
        glPushMatrix(); glScalef(2,2,2);
        draw_textf("step: \f0%d",VIRTW/2  , VIRTH/3*2,nstep);
        glPopMatrix();
        }
        return 0;
    }
    if (x == SDLK_3 || x == SDLK_4)
    {
        if(!hightry || !lowtry) {
            if(!hightry && !lowtry) {
                conoutf("--- \f3ERROR:\f0before choosing a sensitivity, first try both higher and lower sens.");
            } else {
                conoutf("--- \f3ERROR:\f0try the %s%ser sensitivity too.",hightry?"":"high",lowtry?"":"low");
            }
        } else {
            if (x == SDLK_3) //high sens
            {
                lowlock=1;
                if (highlock)
                {
                    sensl=sensn;
                    sensn=(sensh+sensl)/2.0f;
                }
                else
                {
                    sensl=sensn;
                    sensn=sensh;
                    sensh=sensn*2.0f;
                }
            }
            if (x == SDLK_4) //low sens
            {
                highlock=1;
                if (lowlock)
                {
                    sensh=sensn;
                    sensn=(sensh+sensl)/2.0f;
                }
                else
                {
                    sensh=sensn;
                    sensn=sensl;
                    sensl=sensn/2.0f;
                }
            }
            if(sensh/sensn > 1.04f) {
            conoutf("--- \f0you chose the %ser sensitivity.",x==SDLK_3?"higher":"lower");
            conoutf("--- \f0repeat previous steps by trying both higher and lower sens and then by choosing the one you like most.");
            hudoutf("next step!");
            nstep++;
            }
            testsens=sensn;
            hightry=lowtry=0;
        }

    }
    if (x == SDLK_2)
    {
        testsens=sensl;
        conoutf("--- \f0You are now %strying the lower sensitivity.",lowtry?"re-":""); lowtry=1;
    }
    if (x == SDLK_1)
    {
        testsens=sensh;
        conoutf("--- \f0You are now %strying the higher sensitivity.",hightry?"re-":""); hightry=1;
    }
    if (x==-1000)
    {
        float factor=rnd(800)+600;
        factor/=1000;
        sensh=sensitivity*factor*2.0f;
        sensl=sensitivity*factor/2.0f;
        sensn=sensitivity*factor;
    }
    if (sensh/sensn <= 1.04f || x == SDLK_5)
    {
        senst=0;
        if(sensh/sensn <= 1.04f) {
            conoutf("--- \f0Sensitivity Training Ended. happy fragging.");
            sensitivity=sensn;
        } else {
            conoutf("--- \f0Sensitivity Training Stopped.");
        }
        hightry=lowtry=highlock=lowlock=0;
        sensn=sensl=sensh=0;
        testsens=0;
        nstep=1;
    }
    return 0;
}

void findsens()
{
    if(!watchingdemo) {
        senst=1;
        tsens(-1000);
        testsens=sensitivity;
        conoutf("--- \f0Sensitivity Training Started.");
        return;
    }
}
COMMAND(findsens, "");

inline bool zooming(playerent *plx)
{
    return (plx->weaponsel->type == GUN_SNIPER && ((sniperrifle *)plx->weaponsel)->scoped);
}

void MouseInput(int mdX, int mdY)
{
    static float fdx = 0, fdy = 0;
    if (player1->spectatemode == SM_FOLLOW1ST) {
        return;
    }
    // float dx = odx, dy = ody;
    if (mfilter > 0.0f) {
        float k = mfilter * 0.1f;
        mdX = fdx = mdX * ( 1.0f - k ) + fdx * k;
        mdY = fdy = mdY * ( 1.0f - k ) + fdy * k;
    }
    extern float scopesensfunc;
    float cursens = sensitivity;
    if (senst) {
        cursens = testsens;
    }
    if (mouseaccel && curtime && (mdX || mdY)) {
        cursens += 0.02f * mouseaccel * sqrtf(mdX*mdX + mdY*mdY)/curtime;
    }

    float camYaw = camera1->viewAngles.y;
    float camPitch = camera1->viewAngles.x;
    if(scopesens==0 || !zooming(player1)) {
        if(scopesensfeel) {
            // AC 1.1
            cursens /= 33.0f*sensitivityscale;
            if( zooming(player1) ) { cursens *= autoscopesens ? scopesensfunc : scopesensscale; }
            camYaw += mdX*cursens;
            camPitch -= mdY*cursens*(invmouse ? -1 : 1);
        }
        else {
            // AC 1.0
            if (zooming(player1)) {
                cursens *= autoscopesens ? scopesensfunc : scopesensscale;
            }
            float sensfactor = 33.0f*sensitivityscale;
            camYaw += mdX*cursens/sensfactor;
            camPitch -= mdY*cursens*(invmouse ? -1 : 1)/sensfactor;
        }
    }
    else {
        float sensfactor = 33.0f*sensitivityscale;
        camYaw += mdX*scopesens/sensfactor;
        camPitch -= mdY*scopesens*(invmouse ? -1 : 1)/sensfactor;
    }
    extern Camera3D g_Camera3D;
    g_Camera3D.getViewAngles().y = camYaw;
    g_Camera3D.getViewAngles().x = camPitch;
    g_Camera3D.getViewAngles().z = 0.0f;
    g_Camera3D.followPosition(camera1->origin);
    camera1->viewAngles = g_Camera3D.getViewAngles(); // set clamped angles
    player1->viewAngles = g_Camera3D.getViewAngles();
    
    // fixcamerarange();
    if (camera1 != player1 && player1->spectatemode != SM_DEATHCAM) {
        // player1->viewAngles.y = camYaw;
        // player1->viewAngles.x = camPitch;
        printf("cam update!\n");
    }

}

void entinmap(physent *d)    // brute force but effective way to find a free spawn spot in the map
{
    Vector3 orig(d->origin);
    loopi(100)              // try max 100 times
    {
        float dx = (rnd(21)-10)/10.0f*i;  // increasing distance
        float dy = (rnd(21)-10)/10.0f*i;
        d->origin.x += dx;
        d->origin.y += dy;
        if(!collide(d, true))
        {
            d->resetinterp();
            return;
        }
        d->origin = orig;
    }
    // leave ent at original pos, possibly stuck
    d->resetinterp();
    conoutf(_("can't find entity spawn spot! (%d, %d)"), d->origin.x, d->origin.y);
}

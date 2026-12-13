#include "cube.h"
#include "VertexAnimation.h"

/*
* ==========
* used for animation blending of animated characters
* ==========
*/
animstate::animstate()
{
    reset();
}

animstate::~animstate()
{
    
}

void animstate::reset()
{
    anim = frame = range = basetime = 0;
    speed = 100.0f;
};

bool animstate::operator==(const animstate &o) const
{
    return frame==o.frame && range==o.range && basetime==o.basetime && speed==o.speed;
}

bool animstate::operator!=(const animstate &o) const
{
    return frame!=o.frame || range!=o.range || basetime!=o.basetime || speed!=o.speed;
}

/*
* ==========
* anpos
* ==========
*/
void anpos::setframes(const animstate &as)
{
    int time = lastmillis-as.basetime;
    fr1 = (int)(time/as.speed); // round to full frames
    t = (time-fr1*as.speed)/as.speed; // progress of the frame, value from 0.0f to 1.0f
    // ASSERT(t >= 0.0f);
    if(as.anim&ANIM_LOOP)
    {
        fr1 = fr1%as.range+as.frame;
        fr2 = fr1+1;
        if(fr2>=as.frame+as.range) fr2 = as.frame;
    }
    else
    {
        fr1 = Maths::min(fr1, as.range-1)+as.frame;
        fr2 = Maths::min(fr1+1, as.frame+as.range-1);
    }
    if(as.anim&ANIM_REVERSE)
    {
        fr1 = (as.frame+as.range-1)-(fr1-as.frame);
        fr2 = (as.frame+as.range-1)-(fr2-as.frame);
    }
}

bool anpos::operator==(const anpos &a) const
{
    return fr1==a.fr1 && fr2==a.fr2 && (fr1==fr2 || t==a.t);
}

bool anpos::operator!=(const anpos &a) const
{
    return fr1!=a.fr1 || fr2!=a.fr2 || (fr1!=fr2 && t!=a.t);
}


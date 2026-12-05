#ifndef SOUNDSCHEDULER_H
#define SOUNDSCHEDULER_H

#include "pch.h"
#include "SoundPlayer.h"

/*
* ==========
* this is a SUDO "singleton"
*
*  manages available sources, abstracts audio channels
* ==========
*/
class SourceScheduler
{
private:
    int numsoundchannels;
    vector<source*> sources;

public:
    SourceScheduler();
    static SourceScheduler& instance(); // singleton access

    void init(int numsoundchannels);
    void reset();
    source *newsource(int priority, const Vector3& o);
    void releasesource(source *src);
};


#endif
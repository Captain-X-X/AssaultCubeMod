#ifndef SOUNDPLAYER_H
#define SOUNDPLAYER_H
#include "pch.h"
#include "resource/ResourceManager.h"

/*
* ==========
* owner of an OpenAL source, used as callback interface
* ==========
*/
class sourceowner
{
public:
    virtual ~sourceowner() {}
    virtual void onsourcereassign(class source *s) = 0;
};

/*
* ==========
* sound loader
* ==========
*/
class SoundLoader : sourceowner
{
public:
    string name;
    bool valid;

    // file stream
    OggVorbis_File oggfile;
    bool isopen;
    vorbis_info *info;
    double totalseconds;
    static const int BUFSIZE = 1024 * 512; // 512kb buffer

    // OpenAL resources
    ALuint bufferids[2];
    class source *src;
    ALenum format;

    // settings
    float volume, gain;
    int startmillis, endmillis, startfademillis, endfademillis;
    bool looping;

    SoundLoader();
    ~SoundLoader();

    void reset();
    bool open(const char *f);
    void onsourcereassign(class source *s);
    bool stream(ALuint bufid);
    bool update();
    bool playing();
    void updategain();
    void setgain(float g);
    void setvolume(float v);
    void fadein(int startmillis, int fademillis);
    void fadeout(int endmillis, int fademillis);
    bool playback(bool looping = false);
    void seek(double offset);
};

// represents an OpenAL source, an audio emitter in the 3D world
class source
{
public:
    ALuint id;

    sourceowner *owner;
    bool locked, valid;
    int priority;

public:
    source();
    ~source();

    void lock();
    void unlock();
    void reset();
    void init(sourceowner *o);
    void onreassign();

    bool generate();
    bool delete_();
    bool buffer(ALuint buf_id);
    bool looping(bool enable);
    bool queuebuffers(ALsizei n, const ALuint *buffer_ids);
    bool unqueueallbuffers();
    bool gain(float g);
    bool pitch(float p);
    bool position(const Vector3& pos);
    bool position(float x, float y, float z);
    bool velocity(float x, float y, float z);
    Vector3 position();
    bool sourcerelative(bool enable);
    int state();
    bool secoffset(float secs);
    float secoffset();
    bool playing();
    bool play();
    bool stop();
    bool rewind();

    void printposition();
};

// represents an OpenAL sound buffer
class sbuffer
{
public:
    ALuint id;
    const char *name;

public:
    sbuffer();
    ~sbuffer();

    bool load(bool trydl = false);
    void unload();
};

void alclearerr();
bool alerr(bool msg = true, int line = 0);
#define ALERR alerr(true, __LINE__)

#endif
/*
* ==========
* openal wrapper for playing sounds... needs a better desc and notes
* ==========
*/
#include "pch.h"
#include "SoundPlayer.h"
#include "Sound.h"
#include "SoundScheduler.h"

#define DEBUGCOND (audiodebug==1)

VAR(al_referencedistance, 0, 400, 1000000);
VAR(al_rollofffactor, 0, 100, 1000000);

/*
* ==========
* sound loader
* ==========
*/
// ogg compat
static size_t oggcallbackread(void *ptr, size_t size, size_t nmemb, void *datasource)
{
    ResourceBufferReader* reader = static_cast<ResourceBufferReader*>(datasource);
    if (size == 0 || nmemb == 0) {
        return 0;
    }
    if (nmemb > SIZE_MAX / size) {
        return 0;
    }

    size_t bytes = size * nmemb;
    size_t remaining = reader->size() - reader->getOffset();
    bytes = min(bytes, remaining);
    reader->read(ptr, bytes);

    return bytes / size;
}

static int oggcallbackseek(void *datasource, ogg_int64_t offset, int whence)
{
    ResourceBufferReader* reader = static_cast<ResourceBufferReader*>(datasource);
    ogg_int64_t position;

    switch (whence) {
        case SEEK_SET: {
            position = offset;
            break;
        }
        case SEEK_CUR: {
            position = static_cast<ogg_int64_t>(reader->getOffset()) + offset;
            break;
        }
        case SEEK_END: {
            position = static_cast<ogg_int64_t>(reader->size()) + offset;
            break;
        }
        default: { return -1; }
    }

    if (position < 0 || static_cast<uint64_t>(position) > reader->size()) {
        return -1;
    }

    reader->setOffset(static_cast<size_t>(position));

    return 0;
}

static int oggcallbackclose(void *datasource)
{
    // stream *s = (stream *)datasource;
    // if(!s) return -1;
    // delete s;
    return 0;
}

static long oggcallbacktell(void *datasource)
{
    auto* reader = static_cast<ResourceBufferReader*>(datasource);
    if (reader->getOffset() > LONG_MAX) {
        return -1;
    }
    return static_cast<long>(reader->getOffset());
}

ov_callbacks oggcallbacks = { oggcallbackread, oggcallbackseek, oggcallbackclose, oggcallbacktell }; 

// ogg audio streaming
SoundLoader::SoundLoader() 
    : valid(false), isopen(false), src(NULL)
{ 
    reset();

    // grab a source and keep it during the whole lifetime
    src = SourceScheduler::instance().newsource(SP_HIGHEST, camera1->origin);
    if(src) {
        if(src->valid) {
            src->init(this);
            src->sourcerelative(true);
        }
        else {
            SourceScheduler::instance().releasesource(src);
            src = NULL;
        }
    }
    
    if (!src) {
        return;
    }

    alclearerr();
    alGenBuffers(2, bufferids);
    valid = !ALERR;
}

SoundLoader::~SoundLoader() 
{ 
    reset();

    if(src) {
        SourceScheduler::instance().releasesource(src);
    }

    if (alIsBuffer(bufferids[0]) || alIsBuffer(bufferids[1])) {
        alclearerr();
        alDeleteBuffers(2, bufferids);
        ALERR;
    }
}

void SoundLoader::reset()
{
    name[0] = '\0';

    // stop playing
    if(src) {
        src->stop();
        src->unqueueallbuffers();
        src->buffer(0);
    }
    format = AL_NONE;

    // reset file handler
    if (isopen) {
        isopen = !ov_clear(&oggfile);
    }
    info = NULL;
    totalseconds = 0.0f;
    
    // default settings
    startmillis = endmillis = startfademillis = endfademillis = 0;
    gain = 1.0f; // reset gain but not volume setting
    looping = false;
}

bool SoundLoader::open(const char *f)
{
    // ASSERT(valid);
    if (!f) return false;
    if (playing() || isopen) reset(); 

    const char *exts[] = { "", ".wav", ".ogg" };
    string filepath;

    loopi(sizeof(exts)/sizeof(exts[0])) {
        formatstring(filepath)("packages/audio/soundtracks/%s%s", f, exts[i]);
        ::stream *file = openfile(path(filepath), "rb");
        if (!file) {
            continue;
        }

        isopen = !ov_open_callbacks(file, &oggfile, NULL, 0, oggcallbacks);
        if (!isopen) {
            delete file;
            continue;
        }

        info = ov_info(&oggfile, -1);
        format = info->channels == 2 ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16;
        totalseconds = ov_time_total(&oggfile, -1);
        copystring(name, f);

        return true;
    }
    return false;
}

void SoundLoader::onsourcereassign(source *s)
{
    // should NEVER happen because streams do have the highest priority, see constructor
    // ASSERT(0);
    if(src && src==s) {
        reset();
        src = NULL;
    }
}

bool SoundLoader::stream(ALuint bufid)
{
    // ASSERT(valid);

    loopi(2)
    {
        char pcm[BUFSIZE];
        ALsizei size = 0;
        int bitstream;
        while(size < BUFSIZE)
        {
            long bytes = ov_read(&oggfile, pcm + size, BUFSIZE - size, isbigendian(), 2, 1, &bitstream);
            if(bytes > 0) size += bytes;
            else if (bytes < 0) return false;
            else break; // done
        }
        
        if(size==0)
        {
            if(looping && !ov_pcm_seek(&oggfile, 0)) continue; // try again to replay
            else return false;
        }

        alclearerr();
        alBufferData(bufid, format, pcm, size, info->rate);
        return !ALERR;
    }
    
    return false;
}

bool SoundLoader::update()
{
    // ASSERT(valid);
    if (!isopen || !playing()) return false;
    
    // update buffer queue
    ALint processed;
    bool active = true;
    alGetSourcei(src->id, AL_BUFFERS_PROCESSED, &processed);
    loopi(processed)
    {
        ALuint buffer;
        alSourceUnqueueBuffers(src->id, 1, &buffer);
        active = stream(buffer);
        if(active) alSourceQueueBuffers(src->id, 1, &buffer);
    }

    if(active) {
        // fade in
        if(startmillis > 0) {
            const float start = (lastmillis-startmillis)/(float)startfademillis;
            if(start>=0.00f && start<=1.00001f) {
                setgain(start);
                return true;
            }
        }

        // fade out
        if(endmillis > 0) {
            if(lastmillis<=endmillis) { // set gain
                const float end = (endmillis-lastmillis)/(float)endfademillis;
                if(end>=-0.00001f && end<=1.00f) {
                    setgain(end);
                    return true;
                }
            }
            else { // stop
                active = false;
            }
        }
    }

    if (!active) { // reset stream if the end is reached
        reset();
    }
    return active;
}

bool SoundLoader::playing() 
{ 
    // ASSERT(valid);
    return src->playing();
}

void SoundLoader::updategain() 
{ 
    // ASSERT(valid);
    src->gain(gain*volume);
}

void SoundLoader::setgain(float g)
{ 
    // ASSERT(valid);
    gain = g;
    updategain();
}

void SoundLoader::setvolume(float v)
{
    // ASSERT(valid);
    volume = v;
    updategain();
}

void SoundLoader::fadein(int startmillis, int fademillis)
{
    // ASSERT(valid);
    setgain(0.01f);
    this->startmillis = startmillis;
    this->startfademillis = fademillis;
}

void SoundLoader::fadeout(int endmillis, int fademillis)
{
    // ASSERT(valid);
    this->endmillis = (endmillis || totalseconds > 0.0f) ? endmillis : lastmillis+(int)totalseconds;
    this->endfademillis = fademillis;
}

bool SoundLoader::playback(bool looping)
{
    // ASSERT(valid);
    if(playing()) return true;
    this->looping = looping;
    if(!stream(bufferids[0]) || !stream(bufferids[1])) return false;
    if(!startmillis && !endmillis && !startfademillis && !endfademillis) setgain(1.0f);
   
    updategain();
    src->queuebuffers(2, bufferids);
    src->play();

    return true;
}

void SoundLoader::seek(double offset)
{
    // ASSERT(valid);
    if(!totalseconds) return;
    ov_time_seek_page(&oggfile, fmod(totalseconds-5.0f, totalseconds));
}


// represents an OpenAL source, an audio emitter in the 3D world
source::source() 
    : id(0), owner(NULL), locked(false), valid(false), priority(SP_NORMAL)
{
    valid = generate();
    // ASSERT(!valid || alIsSource(id));
}

source::~source()
{
    if(valid) delete_();
}

void source::lock()
{
    locked = true;
    // DEBUG("source locked, " << lastmillis);
}

void source::unlock()
{
    locked = false;
    owner = NULL;
    stop();
    buffer(0);
    // DEBUG("source unlocked, " << lastmillis);
}

void source::reset()
{
    // ASSERT(alIsSource(id));
    owner = NULL;
    locked = false;
    priority = SP_NORMAL;

    // restore default settings

    stop();
    buffer(0);

    pitch(1.0f);
    gain(1.0f);
    position(0.0f, 0.0f, 0.0f);
    velocity(0.0f, 0.0f, 0.0f);

    looping(false);
    sourcerelative(false);

    // fit into distance model
    alSourcef(id, AL_REFERENCE_DISTANCE, al_referencedistance/100.0f);
    alSourcef(id, AL_ROLLOFF_FACTOR, al_rollofffactor/100.0f);
}

void source::init(sourceowner *o)
{
    // ASSERT(o);
    owner = o;
}

void source::onreassign()
{
    if(owner)
    {
        owner->onsourcereassign(this);
        owner = NULL;
    }
}

bool source::generate()
{
    alclearerr();
    alGenSources(1, &id);

    return !alerr(false);
}

bool source::delete_()
{
    alclearerr();
    alDeleteSources(1, &id);
    return !ALERR;
}

bool source::buffer(ALuint buf_id)
{
    alclearerr();
#ifdef __APPLE__    // weird bug
    if (buf_id)
#endif
        alSourcei(id, AL_BUFFER, buf_id);

    return !ALERR;
}

bool source::looping(bool enable)
{
    alclearerr();
    alSourcei(id, AL_LOOPING, enable ? 1 : 0);
    return !ALERR;
}

bool source::queuebuffers(ALsizei n, const ALuint *buffer_ids)
{
    alclearerr();
    alSourceQueueBuffers(id, n, buffer_ids);
    return !ALERR;
}

bool source::unqueueallbuffers()
{
    alclearerr();
    ALint queued;
    alGetSourcei(id, AL_BUFFERS_QUEUED, &queued);
    ALERR;
    loopi(queued)
    {
        ALuint buffer;
        alSourceUnqueueBuffers(id, 1, &buffer);
    }
    return !ALERR;
}

bool source::gain(float g)
{
    alclearerr();
    alSourcef(id, AL_GAIN, g);
    return !ALERR;
}

bool source::pitch(float p)
{
    alclearerr();
    alSourcef(id, AL_PITCH, p);
    return !ALERR;
}

bool source::position(const Vector3& pos)
{
    return position(pos.x, pos.y, pos.z);
}

bool source::position(float x, float y, float z)
{
    alclearerr();
    alSource3f(id, AL_POSITION, x, y, z);
    return !ALERR;
}

bool source::velocity(float x, float y, float z)
{
    alclearerr();
    alSource3f(id, AL_VELOCITY, x, y, z);
    return !ALERR;
}

Vector3 source::position()
{
    alclearerr();
    ALfloat v[3];
    alGetSourcefv(id, AL_POSITION, v);
    if(ALERR) return Vector3(0,0,0);
    else return Vector3(v[0], v[1], v[2]);
}

bool source::sourcerelative(bool enable)
{
    alclearerr();
    alSourcei(id, AL_SOURCE_RELATIVE, enable ? AL_TRUE : AL_FALSE);
    return !ALERR;
}

int source::state()
{
    ALint s;
    alGetSourcei(id, AL_SOURCE_STATE, &s);
    return s;
}

bool source::secoffset(float secs)
{
    alclearerr();
    alSourcef(id, AL_SEC_OFFSET, secs);
    // some openal implementations seem to spam invalid enum on this
    // return !ALERR;
    return !alerr(false);
}

float source::secoffset()
{
    alclearerr();
    ALfloat s;
    alGetSourcef(id, AL_SEC_OFFSET, &s);
    // some openal implementations seem to spam invalid enum on this
    // ALERR;
    alerr(false);
    return s;
}

bool source::playing()
{
    return (state() == AL_PLAYING);
}

bool source::play()
{
    alclearerr();
    alSourcePlay(id);
    return !ALERR;
}

bool source::stop()
{
    alclearerr();
    alSourceStop(id);
    return !ALERR;
}

bool source::rewind()
{
    alclearerr();
    alSourceRewind(id);
    return !ALERR;
}

void source::printposition()
{
    alclearerr();
    Vector3 v = position();
    ALint s;
    alGetSourcei(id, AL_SOURCE_TYPE, &s);
    conoutf("sound %d: pos(%f,%f,%f) t(%d) ", id, v.x, v.y, v.z, s);
    ALERR;
}

// represents an OpenAL sound buffer
sbuffer::sbuffer()
    : id(0), name(NULL)
{

}

sbuffer::~sbuffer()
{
    unload();
}

bool sbuffer::load(bool trydl)
{
    if(!name) return false;
    if(id) return true;
    alclearerr();
    alGenBuffers(1, &id);
    if(!ALERR) {
        const char *exts[] = {
            "",
            ".wav",
            ".ogg"
        };
        string filepath;
        for (int k = 0; k < 2; k++) {
            for (int i = 0; i < sizeof(exts)/sizeof(exts[0]); i++) {
                formatstring(filepath)("audio/%s%s", name, exts[i]);
                
                std::vector<char> soundFileData;
                if (!g_ResourceMgr.getFileData(filepath, soundFileData)) {
                    // printf("failed to load sound: %s\n", filepath);
                    continue;
                }
                // printf("loaded sound: %s\n", filepath);
                ResourceBufferReader soundDataReader(soundFileData);
                size_t len = strlen(filepath);
                if(len >= 4 && !strcasecmp(filepath + len - 4, ".ogg")) {
                    OggVorbis_File oggfile;
                    if(!ov_open_callbacks(&soundDataReader, &oggfile, NULL, 0, oggcallbacks)) {
                        vorbis_info *info = ov_info(&oggfile, -1);
                        const size_t BUFSIZE = 32*1024;
                        vector<char> buf;
                        int bitstream;
                        long bytes;
                        do {
                            char buffer[BUFSIZE];
                            bytes = ov_read(&oggfile, buffer, BUFSIZE, isbigendian(), 2, 1, &bitstream);
                            loopi(bytes) buf.add(buffer[i]);
                        } while(bytes > 0);

                        alBufferData(id, info->channels == 2 ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16, buf.getbuf(), buf.length(), info->rate);
                        ov_clear(&oggfile);
                    }
                    else {
                        // delete f;
                        continue;
                    }
                }
                else {
                    SDL_AudioSpec wavspec;
                    uint32_t wavlen;
                    uint8_t *wavbuf;
                    SDL_RWops* rw = SDL_RWFromConstMem(soundFileData.data(), (int)soundFileData.size());

                    if(!SDL_LoadWAV_RW(rw, 1, &wavspec, &wavbuf, &wavlen)) {
                        SDL_ClearError();
                        continue;
                    }

                    ALenum format;
                    switch(wavspec.format) { // map wav header to openal format
                    case AUDIO_U8:
                    case AUDIO_S8:{
                        format = wavspec.channels==2 ? AL_FORMAT_STEREO8 : AL_FORMAT_MONO8;
                        break;
                    }
                    case AUDIO_U16:
                    case AUDIO_S16: {
                        format = wavspec.channels==2 ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16;
                        break;
                    }
                    default: {
                        SDL_FreeWAV(wavbuf);
                        unload();
                        return false;
                    }
                    }

                    alBufferData(id, format, wavbuf, wavlen, wavspec.freq);
                    SDL_FreeWAV(wavbuf);

                    if(ALERR) {
                        unload();
                        return false;
                    };
                }
                return true;
            }
        }
    }
    unload(); // loading failed
    return false;
}

void sbuffer::unload()
{
    if(!id) return;
    alclearerr();
    if(alIsBuffer(id)) alDeleteBuffers(1, &id);
    id = 0;
    ALERR;
}

// buffer collection, find or load data
bufferhashtable::~bufferhashtable()
{
    
}

sbuffer *bufferhashtable::find(char *name)
{
    sbuffer *b = access(name);
    if(!b)
    {
        name = newstring(name);
        b = &(*this)[name];
        b->name = name;
    }
    return b;
}

// OpenAL error handling
void alclearerr()
{
    alGetError();
}

bool alerr(bool msg, int line)
{
    ALenum er = alGetError();
    if(er && msg)
    {
        const char *desc = "unknown";
        switch(er)
        {
            case AL_INVALID_NAME: desc = "invalid name"; break;
            case AL_INVALID_ENUM: desc = "invalid enum"; break;
            case AL_INVALID_VALUE: desc = "invalid value"; break;
            case AL_INVALID_OPERATION: desc = "invalid operation"; break;
            case AL_OUT_OF_MEMORY: desc = "out of memory"; break;
        }
        if(line) conoutf("\f3OpenAL Error (%X): %s, line %d", er, desc, line);
        else conoutf("\f3OpenAL Error (%X): %s", er, desc);
    }
    return er > 0;
}

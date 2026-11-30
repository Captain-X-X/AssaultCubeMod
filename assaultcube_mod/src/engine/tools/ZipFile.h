#ifndef ZIPFILE_H
#define ZIPFILE_H
#include "pch.h"

struct zipfile
{
    char* name;
    unsigned int header, offset, size, compressedsize;

    zipfile();
    ~zipfile();
};

struct zipstream;

struct ziparchive
{
    char *name;
    FILE *data;
    hashtable<const char *, zipfile> files;
    int openfiles;
    int type;
    zipstream *owner;

    ziparchive();
    ~ziparchive();
};

/*
* ==========
* 
* ==========
*/
struct zipstream : stream
{
    enum
    {
        BUFSIZE  = 16384
    };

    ziparchive *arch;
    zipfile *info;
    z_stream zfile;
    uchar *buf;
    int reading;
    bool ended;

    zipstream();
    ~zipstream();

    void readbuf(uint size = BUFSIZE);
    bool open(ziparchive *a, zipfile *f);
    void stopreading();
    void close();
    long size();
    bool end();
    long tell();

    bool seek(long pos, int whence);
    int read(void *buf, int len);
};


#endif
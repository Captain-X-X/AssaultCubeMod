#ifndef NETPACKETQUEUE_H
#define NETPACKETQUEUE_H

#include "pch.h"

/*
* ==========
* maybe this should have its own .h & cpp
* ==========
*/
class NetPacketBuffer : public ucharbuf
{
public:
    ENetPacket *packet;
    int growth;

public:
    NetPacketBuffer(ENetPacket *packet);
    NetPacketBuffer(int growth, int pflags = 0);
    ~NetPacketBuffer();

    void reliable();
    void resize(int n);
    void checkspace(int n);
    ucharbuf subbuf(int sz);
    void put(const uchar &val);
    void put(const uchar *vals, int numvals);
    bool overwrote() const;
    ENetPacket *finalize();
    void cleanup();
};

void putint(NetPacketBuffer &p, int n);
void putuint(NetPacketBuffer &p, int n);
void putfloat(NetPacketBuffer &p, float f);
void sendstring(const char *t, NetPacketBuffer &p);

/*
* ==========
*
* ==========
*/
class NetPacketQueue
{
public:
    ringbuf<ENetPacket*, 8> packets;

public:
    NetPacketQueue();
    ~NetPacketQueue();
    
    void queue(ENetPacket *p);
    bool flushtolog(const char *logfile);
    void clear();
};

#endif
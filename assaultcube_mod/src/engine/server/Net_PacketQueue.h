#ifndef NETPACKETQUEUE_H
#define NETPACKETQUEUE_H

#include "pch.h"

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
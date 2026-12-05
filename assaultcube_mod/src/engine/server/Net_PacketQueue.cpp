// supports buffering Enet packets for logging purposes

#include "pch.h"
#include "Net_PacketQueue.h"
#include "protocol.h"

/*
* ==========
* maybe this should have its own .h & cpp
* ==========
*/
NetPacketBuffer::NetPacketBuffer(ENetPacket *packet)
    : ucharbuf(packet->data, packet->dataLength), packet(packet), growth(0)
{

}

NetPacketBuffer::NetPacketBuffer(int growth, int pflags)
    : growth(growth)
{
    packet = enet_packet_create(NULL, growth, pflags);
    buf = (uchar *)packet->data;
    maxlen = packet->dataLength;
}

NetPacketBuffer::~NetPacketBuffer()
{
    cleanup();
}

void NetPacketBuffer::reliable()
{
    packet->flags |= ENET_PACKET_FLAG_RELIABLE;
}

void NetPacketBuffer::resize(int n)
{
    enet_packet_resize(packet, n);
    buf = (uchar *)packet->data;
    maxlen = packet->dataLength;
}

void NetPacketBuffer::checkspace(int n)
{
    if (len + n > maxlen && packet && growth > 0) {
        resize(Maths::max(len + n, maxlen + growth));
    }
}

ucharbuf NetPacketBuffer::subbuf(int sz)
{
    checkspace(sz);
    return ucharbuf::subbuf(sz);
}

void NetPacketBuffer::put(const uchar &val)
{
    checkspace(1);
    ucharbuf::put(val);
}

void NetPacketBuffer::put(const uchar *vals, int numvals)
{
    checkspace(numvals);
    ucharbuf::put(vals, numvals);
}

bool NetPacketBuffer::overwrote() const 
{ 
    return false; 
}

ENetPacket* NetPacketBuffer::finalize()
{
    resize(len);
    return packet;
}

void NetPacketBuffer::cleanup()
{
    if (growth > 0 && packet && !packet->referenceCount) {
        enet_packet_destroy(packet);
        packet = NULL;
        buf = NULL;
        len = maxlen = 0;
    }
}

void putint(NetPacketBuffer &p, int n) 
{
    putint_(p, n);
}

void putuint(NetPacketBuffer &p, int n)
{
    putuint_(p, n);
}

void putfloat(NetPacketBuffer &p, float f)
{
    putfloat_(p, f);
}

void sendstring(const char *t, NetPacketBuffer &p)
{
    sendstring_(t, p);
}

/*
* ==========
*
* ==========
*/
NetPacketQueue::NetPacketQueue()
{
}

NetPacketQueue::~NetPacketQueue()
{
    clear();
}

// adds packet to log buffer
void NetPacketQueue::queue(ENetPacket *p)
{
    if(packets.length() >= packets.maxsize()) enet_packet_destroy(packets.remove());
    packets.add(p);
}

// writes all currently queued packets to disk and clears the queue
bool NetPacketQueue::flushtolog(const char *logfile)
{
    if(packets.empty()) return false;

    stream *f = NULL;
    if(logfile && logfile[0]) f = openfile(logfile, "w");
    if(!f) return false;

    // header
    f->printf("AC v%d PACKET LOG : proto %d : @ %11s\n\n", AC_VERSION, PROTOCOL_VERSION, numtime());
    // serialize each packet
    loopv(packets)
    {
        ENetPacket *p = packets[i];

        f->printf("ENET PACKET\n");
        f->printf("flags == %d\n", p->flags);
        f->printf("referenceCount == %d\n", (int)p->referenceCount);
        f->printf("dataLength == %d\n", (int)p->dataLength);
        f->printf("data == \n");
        // print whole buffer char-wise
        loopj(p->dataLength)
        {
            f->printf("%16d\n", p->data[j]);
        }
    }

    delete f;
    clear();
    return true;
}

// clear queue
void NetPacketQueue::clear()
{
    loopv(packets) enet_packet_destroy(packets[i]);
    packets.clear();
}


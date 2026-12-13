/*
* ==========
* this is work in progress. pay no mind as its not finished yet...
*  im thinking maybe a renamed zip of cpf "Cube Package File" but im unsure.
*  this could use a better way of handling file data that is loaded........
* ==========
*/
#ifndef RESOURCEMANAGER_H
#define RESOURCEMANAGER_H
#include "pch.h"

/*
* ==========
* resource buffer reading
* ==========
*/
class ResourceBufferReader
{
private:
    std::vector<char>& m_buffer;
    size_t m_offset = 0;

public:
    ResourceBufferReader(std::vector<char>& nBuffer)
        : m_buffer(nBuffer), m_offset(0)
    {

    }

    template<typename T>
    bool read(size_t offset, T& value)
    {
        if (offset > m_buffer.size() || sizeof(T) > m_buffer.size() - offset) {
            return false;
        }
        memcpy(&value, m_buffer.data() + offset, sizeof(T));
        return true;
    }

    bool read(size_t offset, void* dest, size_t size)
    {
        if (offset > m_buffer.size() || size > m_buffer.size() - offset) {
            return false;
        }
        memcpy(dest, m_buffer.data() + offset, size);
        return true;
    }

    /*
    * ==========
    * read and then advance buffer offset by ammount of bytes read
    * ==========
    */
    bool read(void* dest, size_t size)
    {
        if (m_offset > m_buffer.size() || size > m_buffer.size() - m_offset) {
            return false;
        }
        memcpy(dest, m_buffer.data() + m_offset, size);
        m_offset += size;
        return true;
    }

    int get()
    {
        if (m_offset >= m_buffer.size()) {
            return EOF;
        }
        return static_cast<unsigned char>(m_buffer.data()[m_offset++]);
    }

    /*
    * ==========
    * set current buffer offset
    * ==========
    */
    void setOffset(size_t offset) 
    {
        m_offset = offset;
    }

    /*
    * ==========
    * current buffer offset + advance
    * ==========
    */
    void advanceOffset(size_t offset) 
    {
        m_offset += offset;
    }
    
    const char* data() const { return m_buffer.data(); }
    size_t size() const { return m_buffer.size(); }
    size_t getOffset() const { return m_offset; }
};

class ResourceBufferFileStream : public std::istream
{
private:
    class StreamBuffer : public std::streambuf { public:
        explicit StreamBuffer(std::vector<char>& data) {
            char* begin = const_cast<char*>(data.data());
            setg(begin, begin, begin + data.size());
        }
        explicit StreamBuffer(ResourceBufferReader& data) {
            char* begin = const_cast<char*>(data.data());
            setg(begin, begin, begin + data.size());
        }
    };
    
private:
    StreamBuffer buffer;

public:
    explicit ResourceBufferFileStream(ResourceBufferReader& data)
        : std::istream(&buffer), buffer(data) { }
    explicit ResourceBufferFileStream(std::vector<char>& data)
        : std::istream(&buffer), buffer(data) { }
};

/*
* ==========
* 
* ==========
*/
enum class ResourceTypes_t : char {
    NONE,
    MODEL,
    TEXTURE,
    AUDIO,
    SCRIPT,
    MAP,
};

enum class MountType_t : char {
    NONE,
    MNT_PACKAGE,
    MNT_LOCALDIR
};

struct ResourceData
{
    ResourceTypes_t type;
    MountType_t mountType;
    std::string name;
    size_t bufferSize;
};

struct PackageMountPath
{
    MountType_t type;
    std::string path;
    size_t packageSize;
    bool bIsMounted;
    struct zip* archive; // this could replace bIsMounted with a NULL check
    short mountIdent;
};

/*
* ==========
* 
* ==========
*/
class ResourceManager
{
private:
    // std::vector<PackageMountPath> m_mountPaths;
    PackageMountPath m_packageMount;
    PackageMountPath m_localMount;

    std::vector<ResourceData> m_resources;
    bool m_dbgoutput;

    /*
    * ==========
    * this is just for compatability as for some reason some mdl .cfg files have ../-then the texture/model path.
    *  if this returns false it means there was no need to change the path...
    * ==========
    */
    bool parsePathForPrefixData(const std::string& path, std::string& newPath);

    
    bool getMountPath(const std::string& name, PackageMountPath& pmp);

public:
    ResourceManager();
    ~ResourceManager();
    
    bool mountPath(const std::string& path, MountType_t type, short ident = 0);
    // void umount(const std::string& name);
    void umountAll();
    
    // bool isMountPathValid(const std::string& name);
    
    bool isFileValid(const std::string& name, const PackageMountPath& pmp, ResourceData* pData = nullptr);
    bool getFileList(const std::string& name, std::vector<std::string>& list);
    bool getFileData(const std::string& name, std::vector<char>& buffer);
    std::string getFilePathFromName(const std::string& name);

    void setdbgOutput(bool state);
};
extern ResourceManager g_ResourceMgr;

#endif
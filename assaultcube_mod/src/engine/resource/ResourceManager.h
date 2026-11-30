/*
* ==========
* this is work in progress. pay no mind as its not finished yet...
* ==========
*/
#ifndef RESOURCEMANAGER_H
#define RESOURCEMANAGER_H
#include "pch.h"

enum class ResourceTypes_t : char {
    NONE,
    MODEL,
    TEXTURE,
    AUDIO,
    SCRIPT,
    MAP,
};

class ResourceData
{
protected:
    std::string m_filename;
    ResourceTypes_t m_type;

public:
    ResourceData() { }
    virtual ~ResourceData() { }

    virtual bool load(const std::string& name) = 0;
    virtual void destroy() = 0;

    virtual inline bool isLoaded() const {
        return (m_filename.empty() ? false : true);
    }
    ResourceTypes_t getType() const { return m_type; }
    const std::string& getFileName() const { return m_filename; } 
};

/*
* ==========
* 
* ==========
*/
struct ResMountPathLocData
{
    std::string mountPath;
    std::vector<std::string> subdirectoryNames;
    size_t fileCount;
    bool bisCPFFilePath;
    bool bIsMounted;
};

/*
* ==========
* 
* ==========
*/
class ResourceManager
{
private:
    ResMountPathLocData m_data;

public:
    ResourceManager();
    ~ResourceManager();

    void mountPath(const std::string& path);
    void umount();

    bool fileExists(const std::string& name);
    std::vector<char> getFileData(const std::string& name, ResourceTypes_t type = ResourceTypes_t::NONE);
    std::string getFilePathFromName(const std::string& name);
};

#endif
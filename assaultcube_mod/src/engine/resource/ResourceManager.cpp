#include "pch.h"
#include "ResourceManager.h"

#include <stdio.h>
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <iomanip>
#include <stdarg.h>
#include "lib/libzip/zip.h"

ResourceManager g_ResourceMgr;

/*
* ==========
* this is just for compatability as for some reason some mdl .cfg files have ../-then the texture/model path.
*  if this returns false it means there was no need to change the path...
*  NOTE::: this needs optimizing as its a HOT AFFF function...
* ==========
*/
bool ResourceManager::parsePathForPrefixData(const std::string& path, std::string& newPath)
{
    if (path.empty()) {
        return false;
    }

    for (size_t i = 0; i < path.length(); i++) {
        if (path[i] == '.') {
            if (path[i+1] == '.') {
                if (path[i+2] == '/') {
                    size_t pathSlashPos1 = path.find_last_of("/", i-2);
                    if (pathSlashPos1!= std::string::npos) {
                        std::string pathStart1 = path.substr(0, i-1);
                        std::string pathStart2 = path.substr(i+2, (path.length() - i+2));
                        pathStart1 = pathStart1.substr(0, (pathSlashPos1));
                        newPath = (pathStart1+pathStart2);
                        return true;
                    }
                    return true;
                }
            }
            if (path[i+1] == '/') {
                size_t pathSlashPos1 = path.find_last_of("/", i);
                if (pathSlashPos1!= std::string::npos) {
                    std::string pathStart1 = path.substr(0, i);
                    std::string pathStart2 = path.substr(i+1, (path.length() - i));
                    pathStart1 = pathStart1.substr(0, (pathSlashPos1));
                    // printf("path1: %s\n", pathStart1.c_str());
                    // printf("path2: %s\n", pathStart2.c_str());
                    newPath = (pathStart1+pathStart2);
                    return true;
                }
                return true;
            }
        }
    }
    newPath = path;
    return false;
}

bool ResourceManager::getMountPath(const std::string& name, PackageMountPath& pmp)
{
    // if (name.empty()) {
    //     return false;
    // }
    // if (name.empty()) {
    //     return false;
    // }
    // for (size_t i = 0; i < m_mountPaths.size(); i++) {
    //     if (m_mountPaths[i].name == name) {
    //         pmp = m_mountPaths[i];
    //         return true;
    //     }
    // }
    return false;
}

ResourceManager::ResourceManager()
    : m_dbgoutput(false)
{
    m_packageMount.archive = NULL;
    m_packageMount.path.clear();

    m_localMount.archive = NULL;
    m_localMount.path.clear();
}

ResourceManager::~ResourceManager()
{
}

bool ResourceManager::mountPath(const std::string& path, MountType_t type, short ident)
{
    // if (isMountPathValid(path) == false) {
    //     return false;
    // }

    // // PackageMountPath pmp;
    // pmp.name = path;
    // pmp.archive = NULL;
    // pmp.bIsMounted = false;
    // if (ident <= -1) {
    //     pmp.mountIdent = 0;
    // }
    // else {
    //     pmp.mountIdent = 0;
    // }
    // m_path = path;
    
    // int err = 0;
    // pmp.archive = zip_open(path.c_str(), ZIP_RDONLY, &err);
    // if (pmp.archive == NULL) {
    //     printf("ERROR: failed to open pachages: %s\n", path.c_str());
    //     return false;
    // }

    // m_mountPaths.push_back(pmp);

    if (path.empty()) {
        return false;
    }

    if (type == MountType_t::MNT_PACKAGE) {
        m_packageMount.type = MountType_t::MNT_PACKAGE;
        m_packageMount.path = path;
        m_packageMount.packageSize = 0;
        m_packageMount.bIsMounted = true;

        int err = 0;
        m_packageMount.archive = zip_open(path.c_str(), ZIP_RDONLY, &err);
        if (m_packageMount.archive == NULL) {
            printf("ERROR: failed to open pachages: %s\n", path.c_str());
            return false;
        }
    }
    else if (type == MountType_t::MNT_LOCALDIR) {
        m_localMount.type = MountType_t::MNT_LOCALDIR;
        m_localMount.path = path;
        m_localMount.packageSize = 0;
        m_localMount.bIsMounted = true;
        m_localMount.archive = NULL;
    }
    
    return true;
}

// void ResourceManager::umount(const std::string& name)
// {
//     PackageMountPath pmp;
//     pmp.name.clear();
//     pmp.archive = NULL;
//     if (getMountPath(name, pmp) == false) {
//         return;
//     }
//     if (pmp.archive != NULL) {
//         zip_close(pmp.archive);
//         pmp.archive = NULL;
//     }
// }

void ResourceManager::umountAll()
{
    if (m_packageMount.archive != NULL) {
        zip_close(m_packageMount.archive);
        m_packageMount.archive = NULL;
        m_packageMount.bIsMounted = false;
    }
    if (m_localMount.path.empty() == false) {
        m_localMount.bIsMounted = false;
        m_localMount.path.clear();
    }
    // for (size_t i = 0; i < m_mountPaths.size(); i++) {
    //     if (m_mountPaths[i].archive != NULL) {
    //         zip_close(m_mountPaths[i].archive);
    //         m_mountPaths[i].archive = NULL;
    //     }
    // }
}

// bool ResourceManager::isMountPathValid(const std::string& name)
// {
//     PackageMountPath pmp;
//     if (getMountPath(name, pmp) == false) {
//         return false;
//     }
//     return false;
// }

bool ResourceManager::isFileValid(const std::string& name, const PackageMountPath& pmp, ResourceData* pData)
{
    if (name.empty()) {
        return false;
    }

    switch (pmp.type) {
    case MountType_t::MNT_PACKAGE: {
        if (pmp.archive != NULL) {
            struct zip_stat st;
            zip_stat_init(&st);
            if (zip_stat(pmp.archive, name.c_str(), 0, &st) != 0) {
                return false;
            }
            if (pData) {
                pData->bufferSize = st.size;
                pData->name = name;
                // m_resources.push_back(*pData);
                pData->mountType = MountType_t::MNT_PACKAGE;
            }
            break;
        }
        return false;
    } 
    case MountType_t::MNT_LOCALDIR: {
        std::ifstream fileIn;
        std::string fullPath;
        fullPath.clear();
        if (pmp.path.empty()) {
            fullPath = name;
        }
        else {
            fullPath = pmp.path + name;
        }
        if (fullPath.empty()) {
            return false;
        }
        fileIn.open(fullPath, std::ios::in);
        if (fileIn.is_open() == false) {
            if (m_dbgoutput) {
                printf("file path full: %s\n", fullPath.c_str());
            }
            return false;
        }
        if (pData) {
            fileIn.seekg(0, std::ios::end);
            int fileSize = fileIn.tellg();
            fileIn.seekg(0, std::ios::beg);
    
            if (fileSize <= -1) {
                fileIn.close();
                return false;
            }
            pData->bufferSize = fileSize;
            pData->name = fullPath;
            pData->mountType = MountType_t::MNT_LOCALDIR;
        }
        fileIn.close();
        break;
    }
    default: { break; }
    }
    return true;
}

bool ResourceManager::getFileList(const std::string& name, std::vector<std::string>& list)
{
    list.clear();
    ResourceData rd;
    std::string resourcePath;
    if (parsePathForPrefixData(name, resourcePath)) {
        // something something somethnng or something......
    }
    if (!isFileValid(resourcePath, m_packageMount, &rd)) {
        if (!isFileValid(resourcePath, m_localMount, &rd)) {
            return false;
        }
    }

    switch (rd.mountType) {
    case MountType_t::MNT_PACKAGE: {
        // this was a help when making this : https://davidzchen.com/tech/2020/08/03/iterating-over-zip-file-entries-with-libzip.html
        zip_int64_t count = zip_get_num_entries(m_packageMount.archive, 0);
        for (zip_uint64_t i = 0; i < static_cast<zip_uint64_t>(count); ++i) {
            const char* found_name = zip_get_name(m_packageMount.archive, i, 0);
            if (found_name == nullptr) {
                continue;
            }
            std::string path(found_name);
            if (!path.compare(0, name.size(), name)) {
                list.push_back(path);
            }
        }
        break;
    }
    case MountType_t::MNT_LOCALDIR: { // impl soon
        break;
    }
    default: { break; }
    }
}

bool ResourceManager::getFileData(const std::string& name, std::vector<char>& buffer)
{
    buffer.clear();
    buffer.shrink_to_fit();
    ResourceData rd;
    std::string resourcePath;
    if (parsePathForPrefixData(name, resourcePath)) {
        // something something somethnng or something......
    }
    if (!isFileValid(resourcePath, m_packageMount, &rd)) {
        if (!isFileValid(resourcePath, m_localMount, &rd)) {
            return false;
        }
    }

    switch (rd.mountType) {
    case MountType_t::MNT_PACKAGE: {
        zip_file_t* file = zip_fopen(m_packageMount.archive, resourcePath.c_str(), 0);
        if (file != NULL) {
            zip_int64_t n;
            buffer.resize(rd.bufferSize);
            // memset(buffer.data(), 0, rd.bufferSize);
            zip_int64_t bytesRead = zip_fread(file, buffer.data(), rd.bufferSize);
            zip_fclose(file);
            if (bytesRead <= 0 || static_cast<zip_uint64_t>(bytesRead) != rd.bufferSize) {
                printf("failed to read entire file: %s\n", resourcePath.c_str());
                return false;
            }
        }
        break;
    }
    case MountType_t::MNT_LOCALDIR: { // if the file is not in the package than check local fold
        std::ifstream fileIn(rd.name, std::ios::in);
        if (fileIn.is_open()) { // double check its a valid file
            buffer.resize(rd.bufferSize);
            // memset(buffer.data(), 0, rd.bufferSize);
            fileIn.read(buffer.data(), rd.bufferSize);
            fileIn.close();
            // printf("read local file: %s\n", rd.name.c_str());
        }
        break;
    }
    default: { break; }
    }

    if (buffer.empty()) {
        if (m_dbgoutput) {
            printf("failed to get file: %s\n", name.c_str());
        }
        return false;
    }
    return true;
}

std::string ResourceManager::getFilePathFromName(const std::string& name)
{
    return "no";
}

void ResourceManager::setdbgOutput(bool state)
{
    m_dbgoutput = state;
}
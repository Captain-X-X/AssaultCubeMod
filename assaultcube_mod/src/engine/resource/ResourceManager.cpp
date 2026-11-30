#include "pch.h"
#include "ResourceManager.h"

#include <stdio.h>
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <iomanip>
#include <stdarg.h>

ResourceManager::ResourceManager()
{
}

ResourceManager::~ResourceManager()
{
}

void ResourceManager::mountPath(const std::string& path)
{
    if (path.empty()) {
        return;
    }
    m_data.mountPath = path;
    // unsigned int extStart = path.rfind(".");
    // if (extStart == std::string::npos) {
    //     m_data.bisCPFFilePath = false;
    // }
    // else {
    //     std::string pathExt = path.substr(extStart, 4);
    //     //
    // }

}

void ResourceManager::umount()
{
    m_data.mountPath.clear();
    m_data.fileCount = 0;
    m_data.bIsMounted = false;
    m_data.bisCPFFilePath = false;
}

bool ResourceManager::fileExists(const std::string& name)
{
    std::string filePath = m_data.mountPath + name;
    std::ifstream iff(filePath, std::ios::in);
    if (iff.is_open()) {
        iff.close();
        return true;
    }
    return false;
}

std::vector<char> ResourceManager::getFileData(const std::string& name, ResourceTypes_t type)
{
    std::vector<char> fileData;
    if (fileExists(name)) {
        std::string filePath = m_data.mountPath + name;
        std::ifstream in(filePath, std::ios::binary);
        if (in.is_open()) {
            in.seekg(0, std::ios::end);
            fileData.resize(in.tellg());
            in.seekg(0, std::ios::beg);
            in.read(fileData.data(), fileData.size());
            in.close();
        }
    }
    return fileData;
}

std::string ResourceManager::getFilePathFromName(const std::string& name)
{

}
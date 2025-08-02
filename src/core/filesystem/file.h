#pragma once

#include "filesystem.h"

namespace Tabby {

class FileStream;

class File {
public:
    File(DirectoryType directory_type, const std::string& path);
    File(Shared<FileStream> file_stream);

    uint64_t GetSize() { return m_Size; }
    const void* GetData() { return m_Data; }

    DirectoryType GetDirectoryType() { return m_DirectoryType; }
    const std::string& GetPath() { return m_Path; }
    const std::string& GetFormattedPath() { return m_FormattedPath; }

    bool IsValid() { return m_Data; }
    bool ISCreatedFromStream() { return m_CreatedFromStream; }

private:
    void Destroy();

private:
    uint64_t m_Size;
    void* m_Data;
    DirectoryType m_DirectoryType;
    bool m_CreatedFromStream;
    std::string m_FormattedPath;
    std::string m_Path;

    friend class FileSystem;
};

}

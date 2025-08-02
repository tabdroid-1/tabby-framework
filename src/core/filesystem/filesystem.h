#pragma once

#include "core/foundation/types.h"

namespace Tabby {

struct FileSystemSpecification {
    std::string external_working_directory;
};

// Application will use internal directory to save data and such.
// In Linux and MacOS, this directory is in .local/share/[appspec.developer]/[appspec.name]
// In Linux and MacOS, this directory can also be in
//      [executables_directory]/save_directory/[appspec.developer]/[appspec.name] for debuging
// In Android, this is in internal directory and not accesible to user.
//
// Application will use asset directory to access assets.
// This can not be edited by application.
// In Android, this is not accesible to user.
//
// Application will use external working directory for any other reason.

enum class DirectoryType : uint8_t {
    Asset,
    Save,
    External
};

enum class PathType : uint8_t {
    None,
    File,
    Directory,
    Other
};

struct PathInfo {
    PathType type;
    uint64_t size;
    int64_t create_time;
    int64_t modify_time;
    int64_t access_time;
};

class File;
class FileStream;

class FileSystem {
public:
    FileSystem(const FileSystemSpecification& spec);
    ~FileSystem();

    static void Init(const FileSystemSpecification& spec);
    static void Shutdown();

    // mode parameter is same as mode parameter from https://wiki.libsdl.org/SDL3/SDL_IOFromFile
    static Shared<FileStream> CreateFileStream(DirectoryType directory_type, const std::string& path, const std::string& mode, int64_t start_offset = 0, int64_t lenght = -1);
    static bool CloseFileStream(Shared<FileStream> file_stream);

    static Shared<File> CreateFile(DirectoryType directory_type, const std::string& path);
    static Shared<File> CreateFileFromStream(Shared<FileStream> file_stream);
    static bool DestroyFile(Shared<File> file);

    static bool CheckPath(DirectoryType directory_type, const std::string& path, PathInfo* info = nullptr);
    static std::vector<std::string> EnumerateDirectory(DirectoryType directory_type, const std::string& path);
    static std::vector<std::string> EnumerateDirectoryRecursive(DirectoryType directory_type, const std::string& path, const char* filter);
    static bool CreateDirectory(DirectoryType directory_type, const std::string& path);
    static bool RemoveDirectory(DirectoryType directory_type, const std::string& path);

    static std::string GetWorkingDirectoryPath(DirectoryType directory_type);

private:
    static inline FileSystem* s_Instance;

    FileSystemSpecification m_Specification;

    std::unordered_set<Shared<File>> m_Files;
    std::unordered_set<Shared<FileStream>> m_FileStreams;

    std::string m_AssetDirectory;
    std::string m_SaveDirectory;
    std::string m_ExternalDirectory;
};

}

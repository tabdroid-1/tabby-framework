#include "filesystem.h"

#include "file_stream.h"
#include "file.h"
#include "core/app/application.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_system.h>

namespace Tabby {

SDL_EnumerationResult GetChildPathCount(void* userdata, const char* dirname, const char* fname)
{
    uint64_t* data = (uint64_t*)userdata;
    *data += 1;

    return SDL_ENUM_CONTINUE;
}

SDL_EnumerationResult ListChildPaths(void* userdata, const char* dirname, const char* fname)
{
    struct UserData {
        std::vector<std::string> paths;
        DirectoryType type;
    }* data = (UserData*)userdata;

    std::string formatted_path = fmt::format("{}{}", dirname, fname);

    if (formatted_path.find(FileSystem::GetWorkingDirectoryPath(data->type)) == 0)
        formatted_path = formatted_path.substr(FileSystem::GetWorkingDirectoryPath(data->type).size() + 1); // +1 to take '/' in to account

    data->paths.push_back(formatted_path);

    return SDL_ENUM_CONTINUE;
}

FileSystem::FileSystem(const FileSystemSpecification& spec)
    : m_Specification(spec)
{
    auto app_spec = Application::Get()->GetSpecification();

    std::string home_directory = SDL_GetUserFolder(SDL_FOLDER_HOME);

#if defined(TB_PLATFORM_LINUX)

    // Save path
#    ifdef TB_RELATIVE_SAVE_PATH
    m_SaveDirectory = fmt::format("save_directory/{}/{}", app_spec.developer, app_spec.name);
#    else
    TB_CORE_ASSERT_TAGGED(!home_directory.empty(), "Home directory does not exist.");
    if (home_directory.back() == '/')
        home_directory.pop_back();
    m_SaveDirectory = fmt::format("{}/.local/share/tabby-engine/{}/{}", home_directory, app_spec.developer, app_spec.name);

#    endif

    SDL_PathInfo path_info;
    bool exists = SDL_GetPathInfo(m_SaveDirectory.c_str(), &path_info);
    if (!exists || path_info.type == SDL_PathType::SDL_PATHTYPE_DIRECTORY) {
        if (!SDL_CreateDirectory(m_SaveDirectory.c_str())) {
            TB_CORE_ERROR("Failed to create save directory {} ({})", m_SaveDirectory.c_str(), SDL_GetError());
            TB_CORE_ASSERT(false);
        }
    }
    // ----------

    m_AssetDirectory = "assets";

    exists = SDL_GetPathInfo(m_AssetDirectory.c_str(), &path_info);
    if (!exists || path_info.type == SDL_PathType::SDL_PATHTYPE_DIRECTORY) {
        if (!SDL_CreateDirectory(m_AssetDirectory.c_str())) {
            TB_CORE_ERROR("Failed to create assets directory {} ({})", m_AssetDirectory.c_str(), SDL_GetError());
            TB_CORE_ASSERT(false);
        }
    }

    m_ExternalDirectory = m_Specification.external_working_directory;

#elif defined(TB_PLATFORM_MACOS)
#    error define
#elif defined(TB_PLATFORM_ANDROID)
#    error define
#endif
}

FileSystem::~FileSystem()
{
    for (auto& file : m_Files)
        if (file->IsValid()) {
            TB_CORE_WARN("File {} is not destroyed.", file->m_FormattedPath);
            file->Destroy();
        }

    for (auto& file_stream : m_FileStreams)
        if (file_stream->IsValid()) {
            TB_CORE_WARN("File stream {} is not closed.", file_stream->m_FormattedPath);
            file_stream->Close();
        }
}

void FileSystem::Init(const FileSystemSpecification& spec)
{
    if (!s_Instance)
        s_Instance = new FileSystem(spec);
}

void FileSystem::Shutdown()
{
    if (s_Instance)
        delete s_Instance;
}

Shared<FileStream> FileSystem::CreateFileStream(DirectoryType directory_type, const std::string& path, const std::string& mode, int64_t start_offset, int64_t lenght)
{
    TB_CORE_ASSERT_TAGGED(path.size(), "Path is empty.");
    TB_CORE_ASSERT_TAGGED(mode.size(), "Mode is invalid.");
    auto file_stream = CreateShared<FileStream>(directory_type, path, mode, start_offset, lenght);

    if (!file_stream->IsValid())
        return nullptr;

    s_Instance->m_FileStreams.insert(file_stream);
    return file_stream;
}

bool FileSystem::CloseFileStream(Shared<FileStream> file_stream)
{
    TB_CORE_ASSERT_TAGGED(file_stream, "File stream is null.");

    file_stream->Close();

    auto iter = s_Instance->m_FileStreams.find(file_stream);
    if (iter == s_Instance->m_FileStreams.end()) {
        s_Instance->m_FileStreams.erase(iter);
    }

    return true;
}

Shared<File> FileSystem::CreateFile(DirectoryType directory_type, const std::string& path)
{
    auto file = CreateShared<File>(directory_type, path);

    if (!file->IsValid())
        return nullptr;

    s_Instance->m_Files.insert(file);
    return file;
}

Shared<File> FileSystem::CreateFileFromStream(Shared<FileStream> file_stream)
{
    TB_CORE_ASSERT_TAGGED(file_stream, "File stream is null.");

    auto file = CreateShared<File>(file_stream);

    if (!file->IsValid())
        return nullptr;

    s_Instance->m_Files.insert(file);
    return file;
}

bool FileSystem::DestroyFile(Shared<File> file)
{
    TB_CORE_ASSERT_TAGGED(file, "File is null.");

    file->Destroy();

    auto iter = s_Instance->m_Files.find(file);
    if (iter == s_Instance->m_Files.end()) {
        s_Instance->m_Files.erase(iter);
    }

    return true;
}

bool FileSystem::CheckPath(DirectoryType directory_type, const std::string& path, PathInfo* info)
{
    SDL_PathInfo path_info;

    std::string formatted_path;

    switch (directory_type) {
    case DirectoryType::External:
        formatted_path = fmt::format("{}/{}", s_Instance->m_Specification.external_working_directory, path);
        break;
    case DirectoryType::Asset:
        formatted_path = fmt::format("{}/{}", s_Instance->m_AssetDirectory, path);
        break;
    case DirectoryType::Save:
        formatted_path = fmt::format("{}/{}", s_Instance->m_SaveDirectory, path);
        break;
    default:
        TB_CORE_ASSERT(false);
        return {};
    }

    bool exists = SDL_GetPathInfo(formatted_path.c_str(), &path_info);

    if (exists && info) {
        info->type = (PathType)path_info.type;
        info->size = path_info.size;
        info->access_time = path_info.access_time;
        info->create_time = path_info.create_time;
        info->modify_time = path_info.modify_time;
    }

    return exists;
}

std::vector<std::string> FileSystem::EnumerateDirectory(DirectoryType directory_type, const std::string& path)
{
    struct PathData {
        std::vector<std::string> paths;
        DirectoryType type;
    } path_data = { {}, directory_type };

    uint64_t path_count = 0;

    std::string formatted_path = fmt::format("{}/{}", FileSystem::GetWorkingDirectoryPath(directory_type), path);

    if (!SDL_EnumerateDirectory(formatted_path.c_str(), GetChildPathCount, &path_count)) {
        TB_CORE_ERROR("Error during directory enumeration ({})", SDL_GetError());
        return {};
    }

    path_data.paths.reserve(path_count);

    if (!SDL_EnumerateDirectory(formatted_path.c_str(), ListChildPaths, &path_data)) {
        TB_CORE_ERROR("Error during directory enumeration ({})", SDL_GetError());
        return {};
    }

    return path_data.paths;
}

std::vector<std::string> FileSystem::EnumerateDirectoryRecursive(DirectoryType directory_type, const std::string& path, const char* filter)
{

    std::string formatted_path = fmt::format("{}/{}", FileSystem::GetWorkingDirectoryPath(directory_type), path);

    int count = 0;
    char** paths = SDL_GlobDirectory(formatted_path.c_str(), filter, 0, &count);

    std::vector<std::string> paths_vec(count);
    for (int i = 0; i < paths_vec.size(); i++) {
        paths_vec[i] = paths[i];
    }

    return paths_vec;
}

bool FileSystem::CreateDirectory(DirectoryType directory_type, const std::string& path)
{
    std::string formatted_path {};

    switch (directory_type) {
    case DirectoryType::External:
        formatted_path = fmt::format("{}/{}", s_Instance->m_Specification.external_working_directory, path.c_str());
        break;
    case DirectoryType::Asset:
        TB_CORE_ASSERT_TAGGED(false, "Asset directory is read-only.");
        break;
    case DirectoryType::Save:
        formatted_path = fmt::format("{}/{}", s_Instance->m_SaveDirectory, path.c_str());
        break;
    default:
        TB_CORE_ASSERT(false);
        return false;
    }

    if (!SDL_CreateDirectory(formatted_path.c_str()) && !formatted_path.empty()) {
        TB_CORE_ERROR("Failed to create directory {} ({})", formatted_path.c_str(), SDL_GetError());
        return false;
    }

    return true;
}

bool FileSystem::RemoveDirectory(DirectoryType directory_type, const std::string& path)
{
    std::string formatted_path {};

    switch (directory_type) {
    case DirectoryType::External:
        formatted_path = fmt::format("{}/{}", s_Instance->m_Specification.external_working_directory, path.c_str());
        break;
    case DirectoryType::Asset:
        TB_CORE_ASSERT_TAGGED(false, "Asset directory is read-only.");
        break;
    case DirectoryType::Save:
        formatted_path = fmt::format("{}/{}", s_Instance->m_SaveDirectory, path.c_str());
        break;
    default:
        TB_CORE_ASSERT(false);
        return false;
    }

    if (!SDL_RemovePath(formatted_path.c_str()) && !formatted_path.empty()) {
        TB_CORE_ERROR("Failed to remove directory {} ({})", formatted_path.c_str(), SDL_GetError());
        return false;
    }

    return true;
}

std::string FileSystem::GetWorkingDirectoryPath(DirectoryType directory_type)
{
    switch (directory_type) {
    case DirectoryType::External:
        return s_Instance->m_Specification.external_working_directory;
    case DirectoryType::Asset:
        return s_Instance->m_AssetDirectory;
    case DirectoryType::Save:
        return s_Instance->m_SaveDirectory;
    default:
        TB_CORE_ASSERT(false);
        return "";
    }
}

}

#include "file_stream.h"
#include "file.h"

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>

namespace Tabby {

File::File(DirectoryType directory_type, const std::string& path)
    : m_Path(path)
    , m_DirectoryType(directory_type)
    , m_Data(nullptr)
    , m_Size(0)
{
    TB_CORE_ASSERT_TAGGED(path.size(), "Path is empty.");

    if (m_Path[0] == '/')
        m_Path = m_Path.substr(1, path.size() - 1);

    m_FormattedPath = fmt::format("{}/{}", FileSystem::GetWorkingDirectoryPath(directory_type), m_Path);

    m_Data = SDL_LoadFile(m_FormattedPath.c_str(), &m_Size);
    if (!m_Data) {
        TB_CORE_ERROR("Could not open file {} ({}).", m_FormattedPath.c_str(), SDL_GetError());
    }
}

File::File(Shared<FileStream> file_stream)
    : m_CreatedFromStream(true)
    , m_Data(nullptr)
    , m_Size(0)
{
    TB_CORE_ASSERT_TAGGED(file_stream, "File stream is null.");
    TB_CORE_ASSERT_TAGGED(file_stream->IsValid(), "File stream is not valid.");

    m_DirectoryType = file_stream->GetDirectoryType();
    m_FormattedPath = file_stream->GetFormattedPath();
    m_Path = file_stream->GetPath();

    m_Data = malloc(file_stream->GetSize());
    m_Size = file_stream->GetSize();
    if (!m_Data) {
        TB_CORE_ERROR("Failed to allocate memory for {}.", m_FormattedPath.c_str());
    }

    int64_t current_offset = file_stream->Tell();
    file_stream->Seek(0, FileStreamWhence::FromBegining);
    size_t size_read = file_stream->Read(m_Data, file_stream->GetSize());
    if (size_read == 0 && file_stream->GetStatus() != FileStreamStatus::Eof)
        TB_CORE_ERROR("Error during reading from filestream {}.", m_FormattedPath.c_str());

    // set size to actual bytes read by file_stream
    m_Size = size_read;

    // set cursor to previous position
    file_stream->Seek(current_offset, FileStreamWhence::FromBegining);
}

void File::Destroy()
{
    if (m_Data) {
        free(m_Data);
        m_Data = nullptr;
    }
}

}

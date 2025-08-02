#include "file_stream.h"

#include <SDL3/SDL_iostream.h>

namespace Tabby {

FileStream::FileStream(DirectoryType directory_type, const std::string& path, const std::string& mode, int64_t start_offset, int64_t lenght)
    : m_DirectoryType(directory_type)
    , m_Path(path)
    , m_Mode(mode)
    , m_Stream(nullptr)
{
    TB_CORE_ASSERT_TAGGED(path.size(), "Path is empty.");

    if (m_Path[0] == '/')
        m_Path = m_Path.substr(1, path.size() - 1);

    m_FormattedPath = fmt::format("{}/{}", FileSystem::GetWorkingDirectoryPath(directory_type), m_Path);

    if (directory_type == DirectoryType::Asset && mode != "r") {
        TB_CORE_ERROR("Can not edit an asset file {}.", m_FormattedPath.c_str());
        return;
    }

    m_Stream = SDL_IOFromFile(m_FormattedPath.c_str(), mode.c_str());
    if (!m_Stream) {
        TB_CORE_ERROR("Could not open file {}.", m_FormattedPath.c_str());
    }

    // Offset restrictions
    int64_t file_size = SDL_GetIOSize(m_Stream);
    if (file_size < 0) {
        TB_CORE_ERROR("{}", SDL_GetError());
        return;
    }

    m_StartOffset = std::clamp<int64_t>(start_offset, 0, file_size);
    m_EndOffset = (lenght < 0)
        ? file_size
        : std::min<int64_t>(file_size, m_StartOffset + lenght);

    if (SDL_SeekIO(m_Stream, m_StartOffset, SDL_IO_SEEK_SET) < 0) {
        TB_CORE_ERROR("{}", SDL_GetError());
        SDL_CloseIO(m_Stream);
        m_Stream = nullptr;
    }
}

void FileStream::Close()
{
    if (!m_Stream)
        return;

    if (!SDL_CloseIO(m_Stream)) {
        TB_CORE_ERROR("{}", SDL_GetError());
    }

    m_Stream = nullptr;
}

FileStreamStatus FileStream::GetStatus()
{
    FileStreamStatus status = (FileStreamStatus)SDL_GetIOStatus(m_Stream);

    if (status == FileStreamStatus::Ready && Tell() > m_EndOffset && m_EndOffset != -1)
        return FileStreamStatus::Eof;

    return status;
}

bool FileStream::Flush()
{
    if (!SDL_FlushIO(m_Stream)) {
        TB_CORE_ERROR("{}", SDL_GetError());
        return false;
    }

    return true;
}

int64_t FileStream::GetSize()
{
    if (m_EndOffset != -1)
        return m_EndOffset - m_StartOffset;
    else {

        int64_t size = SDL_GetIOSize((SDL_IOStream*)m_Stream);
        if (size < 0) {
            TB_CORE_ERROR("{}", SDL_GetError());
            return size;
        }
        return size;
    }
}

size_t FileStream::Read(void* ptr, uint64_t size)
{

    if (m_EndOffset != -1) {
        if (!size)
            return 0;

        int64_t cur = SDL_TellIO(m_Stream);
        if (cur < 0) {
            TB_CORE_ERROR("{}", SDL_GetError());
            return 0;
        }

        int64_t remaining = m_EndOffset - cur;
        if (remaining <= 0)
            return 0;

        size = std::min<uint64_t>(size, static_cast<uint64_t>(remaining));
        size_t read = SDL_ReadIO(m_Stream, ptr, size);

        if (read == 0 && GetStatus() != FileStreamStatus::Eof)
            TB_CORE_ERROR("{}", SDL_GetError());

        return read;

    } else {
        size_t bytes_read = SDL_ReadIO((SDL_IOStream*)m_Stream, ptr, size);

        if (!bytes_read) {
            if (GetStatus() != FileStreamStatus::Eof) {
                TB_CORE_ERROR("{}", SDL_GetError());
                return bytes_read;
            }
        }

        return bytes_read;
    }
}

int64_t FileStream::Seek(int64_t offset, FileStreamWhence whence)
{

    if (m_EndOffset != -1) {
        int64_t base;
        switch (whence) {
        case FileStreamWhence::FromBegining:
            base = m_StartOffset;
            break;
        case FileStreamWhence::FromCursor:
            base = SDL_TellIO(m_Stream);
            break;
        case FileStreamWhence::FromEnd:
            base = m_EndOffset;
            break;
        default:
            base = -1;
            break;
        }

        if (base < 0) {
            TB_CORE_ERROR("{}", SDL_GetError());
            return -1;
        }

        if (m_StartOffset > (base + offset) || m_EndOffset < (base + offset)) {
            TB_CORE_ERROR("Seeking outside restricted range.");
            return -1;
        }

        int64_t final_offset = SDL_SeekIO(m_Stream, base + offset, SDL_IO_SEEK_SET);
        return (final_offset >= 0) ? (final_offset - m_StartOffset) : final_offset;
    } else {
        int64_t final_offset = SDL_SeekIO((SDL_IOStream*)m_Stream, offset, (SDL_IOWhence)whence);
        if (final_offset < 0) {
            TB_CORE_ERROR("{}", SDL_GetError());
            return final_offset;
        }

        return final_offset;
    }
}

int64_t FileStream::Tell()
{
    int64_t current_offset = SDL_TellIO(m_Stream);
    if (current_offset < 0) {
        TB_CORE_ERROR("{}", SDL_GetError());
        return current_offset;
    }

    return current_offset - m_StartOffset;
}

size_t FileStream::Write(const void* ptr, size_t size)
{
    if (m_Mode.find('w') == std::string::npos
        && m_Mode.find('a') == std::string::npos
        && m_Mode.find('+') == std::string::npos) {

        TB_CORE_ERROR("Stream is not writable.");
        return 0;
    }

    if (m_EndOffset != -1) {
        int64_t cur = SDL_TellIO(m_Stream);
        if (cur < 0) {
            TB_CORE_ERROR("{}", SDL_GetError());
            return 0;
        }

        int64_t remaining = m_EndOffset - cur;
        if (remaining <= 0)
            return 0; // cannot grow past window

        size = std::min<size_t>(size, static_cast<size_t>(remaining));

        size_t written = SDL_WriteIO(m_Stream, ptr, size);
        if (written < size)
            TB_CORE_ERROR("{}", SDL_GetError());

        return written;
    } else {
        int64_t bytes_written = SDL_WriteIO((SDL_IOStream*)m_Stream, ptr, size);
        if (bytes_written < size) {
            TB_CORE_ERROR("{}", SDL_GetError());
            return bytes_written;
        }
        return bytes_written;
    }
}
}

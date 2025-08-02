#pragma once

#include "filesystem.h"

struct SDL_IOStream;

namespace Tabby {

enum class FileStreamStatus : uint8_t {
    Ready, /**< Everything is ready (no errors and not EOF). */
    Error, /**< Read or write I/O error */
    Eof, /**< End of file */
    NotReady, /**< Non blocking I/O, not ready */
    ReadOnly, /**< Tried to write a read-only buffer */
    WriteOnly /**< Tried to read a write-only buffer */
};

enum class FileStreamWhence : uint8_t {
    FromBegining,
    FromCursor,
    FromEnd
};

class FileStream {
public:
    FileStream(DirectoryType directory_type, const std::string& path, const std::string& mode, int64_t start_offset = 0, int64_t lenght = -1);

    // Equavilent of SDL_GetIOStatus
    FileStreamStatus GetStatus();
    // Equavilent of SDL_FlushIO
    bool Flush();
    // Equavilent of SDL_GetIOSize
    int64_t GetSize();
    // Equavilent of SDL_ReadIO
    size_t Read(void* ptr, uint64_t size);
    // Equavilent of SDL_SeekIO
    int64_t Seek(int64_t offset, FileStreamWhence whence);
    // Equavilent of SDL_TellIO
    int64_t Tell();
    // Equavilent of SDL_WriteIO
    size_t Write(const void* ptr, size_t size);

    DirectoryType GetDirectoryType() { return m_DirectoryType; }
    const std::string& GetPath() { return m_Path; }
    const std::string& GetFormattedPath() { return m_FormattedPath; }
    const std::string& GetMode() { return m_Mode; }

    void* GetSDLIOStream() { return m_Stream; }
    bool IsValid() { return m_Stream; }

private:
    void Close();

private:
    SDL_IOStream* m_Stream;
    DirectoryType m_DirectoryType;
    std::string m_FormattedPath;
    std::string m_Path;
    std::string m_Mode;
    int64_t m_StartOffset;
    int64_t m_EndOffset;

    friend class FileSystem;
    friend class File;
};

}

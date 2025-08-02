#include "asset_packer.h"

#include "core/filesystem/filesystem.h"
#include "core/filesystem/file_stream.h"
#include "core/filesystem/file.h"
#include "asset_manager.h"
#include "core/foundation/time.h"

#include "SDL3/SDL_endian.h"

namespace Tabby {

void AssetPacker::Pack()
{
    const int pack_count = 5;

    auto paths = FileSystem::EnumerateDirectoryRecursive(DirectoryType::Asset, "", nullptr);
    m_Paths = std::unordered_set<std::string>(paths.begin(), paths.end());

    m_HashStream = FileSystem::CreateFileStream(DirectoryType::External, "lut.tbaplf", "w");

    m_PackStreams.push_back(FileSystem::CreateFileStream(DirectoryType::External, "pack0.tbapf", "w"));

    PathInfos();

    FileSystem::CloseFileStream(m_HashStream);

    for (auto& stream : m_PackStreams)
        FileSystem::CloseFileStream(stream);
}

void AssetPacker::PathInfos()
{
    struct TempPathInfo {
        // offset of first instance of an hashed path
        // will set for the last instance of hashed path
        uint64_t first_instance_offset = UINT64_MAX;
        // offset of latest instance of an hashed path
        // will be set to latest instance of hashed path
        // then will get its offset
        uint64_t latest_instance_offset = UINT64_MAX;
    };

    uint64_t asset_info_offset = HashedPath::GetSize(); // offset by default is HashedPath::GetSize() to take the mandatory entry in count
                                                        // first 16 bytes hold the count of hash lut and endianness

    uint64_t hashed_path_count = 0;
    for (const auto& path : m_Paths) {

        PathInfo path_info {};
        if (!FileSystem::CheckPath(DirectoryType::Asset, path, &path_info))
            continue;

        if (path_info.type != PathType::File)
            continue;

        asset_info_offset += HashedPath::GetSize();
        hashed_path_count++;
    }

    std::unordered_map<uint64_t, TempPathInfo> temp_path_infos {};

    // write hash entry count and endianness
    {
        m_HashStream->Seek(0, FileStreamWhence::FromBegining);
        m_HashStream->Write(&hashed_path_count, sizeof(uint64_t));

#if SDL_BYTEORDER == SDL_BIG_ENDIAN
        uint64_t value = 1;
        m_HashStream->Write(&value, sizeof(uint64_t));
#elif SDL_BYTEORDER == SDL_LIL_ENDIAN
        uint64_t value = 0;
        m_HashStream->Write(&value, sizeof(uint64_t));
#endif
    }

    uint64_t current_hash_index = 1;

    for (const auto& path : m_Paths) {

        PathInfo path_info {};
        if (!FileSystem::CheckPath(DirectoryType::Asset, path, &path_info))
            continue;

        if (path_info.type != PathType::File)
            continue;

        std::string file_name = std::filesystem::path(path).filename();

        if (file_name.substr(0, 4) == "pack" && file_name.substr(5) == ".tbapf")
            continue;

        HashedPath& hashed_path = m_HashedPaths[path];
        hashed_path.hash = std::hash<std::string> {}(path);
        hashed_path.offset = asset_info_offset;

        m_CurrentAssetInfo.path_lenght = path.size();
        m_CurrentAssetInfo.path = path;
        m_CurrentAssetInfo.asset_type = AssetManager::AssetTypeFromPath(path);
        m_CurrentAssetInfo.offset = 0;
        m_CurrentAssetInfo.data_size = path_info.size;
        m_CurrentAssetInfo.uncompressed_data_size = path_info.size;
        m_CurrentAssetInfo.compressed = 0;
        m_CurrentAssetInfo.encrypted = 0;
        m_CurrentAssetInfo.pack_index = 0;
        m_CurrentAssetInfo.next_offset = UINT64_MAX;

        PackCurrentPath();

        m_HashStream->Seek(current_hash_index * HashedPath::GetSize(), FileStreamWhence::FromBegining);
        m_HashStream->Write(&hashed_path.hash, sizeof(uint64_t));
        m_HashStream->Write(&hashed_path.offset, sizeof(uint64_t));

        m_HashStream->Seek(asset_info_offset, FileStreamWhence::FromBegining);
        m_HashStream->Write(&m_CurrentAssetInfo.path_lenght, sizeof(uint64_t));
        m_HashStream->Write(m_CurrentAssetInfo.path.data(), sizeof(char) * m_CurrentAssetInfo.path_lenght);
        m_HashStream->Write(&m_CurrentAssetInfo.asset_type, sizeof(uint32_t));
        m_HashStream->Write(&m_CurrentAssetInfo.offset, sizeof(uint64_t));
        m_HashStream->Write(&m_CurrentAssetInfo.data_size, sizeof(uint64_t));
        m_HashStream->Write(&m_CurrentAssetInfo.uncompressed_data_size, sizeof(uint64_t));
        m_HashStream->Write(&m_CurrentAssetInfo.compressed, sizeof(uint8_t));
        m_HashStream->Write(&m_CurrentAssetInfo.encrypted, sizeof(uint8_t));
        m_HashStream->Write(&m_CurrentAssetInfo.pack_index, sizeof(uint8_t));
        m_HashStream->Write(&m_CurrentAssetInfo.next_offset, sizeof(uint64_t));

        TempPathInfo& temp_path_info = temp_path_infos[hashed_path.hash];
        if (temp_path_info.first_instance_offset == UINT64_MAX) {
            temp_path_info.first_instance_offset = asset_info_offset;
        }

        // TODO: Test
        if (temp_path_info.latest_instance_offset == UINT64_MAX) {
            temp_path_info.latest_instance_offset = asset_info_offset;
        } else {

            uint64_t last_instance_path_lenght = 0;

            m_HashStream->Seek(temp_path_info.latest_instance_offset, FileStreamWhence::FromBegining);
            m_HashStream->Read(&last_instance_path_lenght, sizeof(uint64_t)); // path lenght
            m_HashStream->Seek(sizeof(char) * last_instance_path_lenght, FileStreamWhence::FromCursor); // path
            m_HashStream->Seek(sizeof(uint32_t), FileStreamWhence::FromCursor); // asset type
            m_HashStream->Seek(sizeof(uint64_t), FileStreamWhence::FromCursor); // offset
            m_HashStream->Seek(sizeof(uint64_t), FileStreamWhence::FromCursor); // data size
            m_HashStream->Seek(sizeof(uint64_t), FileStreamWhence::FromCursor); // uncompressed data size
            m_HashStream->Seek(sizeof(uint8_t), FileStreamWhence::FromCursor); // compressed
            m_HashStream->Seek(sizeof(uint8_t), FileStreamWhence::FromCursor); // encrypted
            m_HashStream->Seek(sizeof(uint8_t), FileStreamWhence::FromCursor); // pack index
            m_HashStream->Write(&asset_info_offset, sizeof(uint64_t)); // offset of next in chain

            temp_path_info.latest_instance_offset = asset_info_offset;
        }

        current_hash_index++;
        asset_info_offset += m_CurrentAssetInfo.GetSize();
    }

    // Assign first instances offset for lastest instances chaining.
    {
        for (const auto& [hash, temp_path_info] : temp_path_infos) {

            if (temp_path_info.first_instance_offset == temp_path_info.latest_instance_offset)
                continue;

            if (temp_path_info.first_instance_offset == UINT64_MAX)
                continue;

            if (temp_path_info.latest_instance_offset == UINT64_MAX)
                continue;

            uint64_t path_lenght = 0;

            m_HashStream->Seek(temp_path_info.latest_instance_offset, FileStreamWhence::FromBegining);
            m_HashStream->Read(&path_lenght, sizeof(uint64_t)); // path lenght
            m_HashStream->Seek(sizeof(char) * path_lenght, FileStreamWhence::FromCursor); // path
            m_HashStream->Seek(sizeof(uint32_t), FileStreamWhence::FromCursor); // asset type
            m_HashStream->Seek(sizeof(uint64_t), FileStreamWhence::FromCursor); // offset
            m_HashStream->Seek(sizeof(uint64_t), FileStreamWhence::FromCursor); // data size
            m_HashStream->Seek(sizeof(uint64_t), FileStreamWhence::FromCursor); // uncompressed data size
            m_HashStream->Seek(sizeof(uint8_t), FileStreamWhence::FromCursor); // compressed
            m_HashStream->Seek(sizeof(uint8_t), FileStreamWhence::FromCursor); // encrypted
            m_HashStream->Seek(sizeof(uint8_t), FileStreamWhence::FromCursor); // pack index
            m_HashStream->Write(&temp_path_info.first_instance_offset, sizeof(uint64_t)); // offset of next in chain
        }
    }
}

void AssetPacker::PackCurrentPath()
{
    const uint8_t current_pack_index = 0;

    auto& stream = m_PackStreams[current_pack_index];
    auto& current_offset = m_CurrentPackOffsets[current_pack_index];

    stream->Seek(current_offset, FileStreamWhence::FromBegining);

    Shared<File> file = FileSystem::CreateFile(DirectoryType::Asset, m_CurrentAssetInfo.path);
    TB_CORE_ASSERT_TAGGED(file, "Failed to create File for the path.");

    stream->Write(file->GetData(), file->GetSize());

    m_CurrentAssetInfo.offset = current_offset;
    m_CurrentAssetInfo.data_size = file->GetSize();
    m_CurrentAssetInfo.uncompressed_data_size = file->GetSize();

    current_offset += file->GetSize();

    FileSystem::DestroyFile(file);

    PathInfo path_info {};
    if (!FileSystem::CheckPath(DirectoryType::Asset, "pack0.tbapf", &path_info))
        TB_CORE_ASSERT(false);
}

}

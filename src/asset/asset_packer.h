#pragma once

#include "asset_base.h"

namespace Tabby {

class FileStream;

class AssetPacker {
public:
    AssetPacker() { }

    void Pack();

private:
    struct HashedPath {
        uint64_t hash;
        uint64_t offset;

        static uint64_t GetSize()
        {
            return sizeof(uint64_t) * 2;
        }
    };

    struct AssetInfo {
        uint64_t path_lenght;
        std::string path;
        uint32_t asset_type = TABBY_ASSET_TYPE_UNKNOWN;
        uint64_t offset;
        uint64_t data_size = 0;
        uint64_t uncompressed_data_size = 0;
        uint8_t compressed = 0; // if asset is going to be streamed, asset should not be compressed or encrypted
        uint8_t encrypted = 0;
        uint8_t pack_index;
        uint64_t next_offset;

        uint64_t GetSize() const
        {
            return sizeof(uint64_t) * 5 + sizeof(uint32_t) + sizeof(uint8_t) * 3 + sizeof(char) * path.size();
        }
    };

    void PathInfos();

    void PackCurrentPath();

private:
    Shared<FileStream> m_HashStream;
    std::unordered_set<std::string> m_Paths;
    std::unordered_map<std::string, HashedPath> m_HashedPaths;
    std::vector<Shared<FileStream>> m_PackStreams;
    std::unordered_map<uint8_t, uint64_t> m_CurrentPackOffsets; // pack index, packs offset for the next asset data

    AssetInfo m_CurrentAssetInfo;
};

}

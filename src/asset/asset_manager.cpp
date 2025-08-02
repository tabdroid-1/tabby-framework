#include "core/debug/profiling.h"
#include "core/renderer/image.h"
#include "core/renderer/shader_compiler.h"
#include "core/filesystem/filesystem.h"
#include "core/filesystem/file_stream.h"
#include "core/filesystem/file.h"
#include "asset/asset_manager.h"
#include "asset_packer.h"

#include "importers/image_importer.h"

#include "SDL3/SDL_endian.h"

namespace Tabby {

AssetManager::AssetManager()
{
    TB_PROFILE_SCOPE_NAME("Tabby::AssetManager::Constructor");

    TB_CORE_ASSERT_TAGGED(!s_Instance, "Asset manager already exists.");
    s_Instance = this;

    RegisterAssetType(
        TABBY_ASSET_TYPE_IMAGE,
        { ".png", ".jpg", ".jpeg", ".tga", ".ktx" },
        [](Shared<FileStream> stream, const AssetHandle& id, uint64_t flags) -> Shared<AssetBase> {
            TB_PROFILE_SCOPE_NAME("Tabby::AssetManager::ImportImageSource");

            ImageImporter importer = ImageImporter();
            Shared<Image> image = importer.Import(stream, id);

            return image;
        });
}

AssetManager::~AssetManager()
{
    TB_PROFILE_SCOPE_NAME("Tabby::AssetManager::Destructor");
    FullUnload();

    for (auto& pipeline : m_Pipelines) {
        if (pipeline)
            pipeline->Destroy();
    }

    for (auto& [key, permutation_map] : m_ShaderStorage)
        for (auto& [shader, macro_table] : permutation_map)
            shader->Destroy();

    m_Pipelines.clear();
    m_ShaderStorage.clear();
}

void AssetManager::Init()
{
    if (!s_Instance)
        s_Instance = new AssetManager();
}

void AssetManager::Shutdown()
{
    if (s_Instance)
        delete s_Instance;
}

void AssetManager::FullUnload()
{
    TB_PROFILE_SCOPE_NAME("Tabby::AssetManager::FullUnload");

    for (auto& [id, asset] : m_AssetRegistry)
        asset.asset->Destroy();
    m_AssetRegistry.clear();
    m_UUIDs.clear();
}

void AssetManager::RegisterAssetType(const uint32_t type, std::vector<std::string> extentions, const AssetImportFunction& import_func)
{
    TB_CORE_ASSERT_TAGGED(m_ImportFunctions.find(type) == m_ImportFunctions.end(), "Type importer already exists.");
    m_ImportFunctions[type] = std::move(import_func);

    for (const auto& extention : extentions) {
        TB_CORE_ASSERT_TAGGED(m_ExtentionToAssetType.find(extention) == m_ExtentionToAssetType.end(), "Extention is already assigned to an Asset Type.");
        m_ExtentionToAssetType[extention] = type;
    }
}

bool AssetManager::UnloadAsset(const AssetHandle& id)
{
    if (!id)
        return false;

    if (m_AssetRegistry.find(id) != m_AssetRegistry.end()) {
        m_AssetRegistry[id].asset->Destroy();

        if (!m_AssetRegistry[id].path.empty())
            m_UUIDs.erase(m_AssetRegistry[id].path);

        m_AssetRegistry.erase(id);

        return true;
    }

    return false;
}

bool AssetManager::DeregisterAsset(const AssetHandle& id)
{
    if (!id)
        return false;

    if (m_AssetRegistry.find(id) != m_AssetRegistry.end()) {

        if (!m_AssetRegistry[id].path.empty())
            m_UUIDs.erase(m_AssetRegistry[id].path);

        m_AssetRegistry.erase(id);

        return true;
    }

    return false;
}

AssetHandle AssetManager::LoadAsset(std::filesystem::path path, const AssetHandle& id /*= AssetHandle()*/, uint64_t flags /*= 0*/)
{
    TB_PROFILE_SCOPE_NAME("Tabby::AssetManager::LoadAssetSource");

    uint32_t asset_type = 0;
    if (m_ExtentionToAssetType.find(path.extension()) != m_ExtentionToAssetType.end())
        asset_type = m_ExtentionToAssetType[path.extension()];

    TB_CORE_ASSERT_TAGGED(asset_type, "Asset type not found for the file extention.");

    if (m_UUIDs.find(path.string()) != m_UUIDs.end())
        return m_UUIDs.at(path.string()).asset->Handle;

    Shared<AssetBase> asset = nullptr;
    Shared<FileStream> file = GetFileDataStream(path);

    TB_CORE_ASSERT(file);

    if (m_ImportFunctions.find(asset_type) != m_ImportFunctions.end())
        asset = m_ImportFunctions[asset_type](file, id, flags);

    FileSystem::CloseFileStream(file);
    TB_CORE_ASSERT_TAGGED(asset, "Asset importer returned null.");

    m_AssetRegistry.emplace(asset->Handle, AssetInfo { asset, path });
    m_UUIDs.emplace(path.string(), AssetInfo { asset, path.string() });

    return asset->Handle;
}

AssetHandle AssetManager::RegisterAsset(Tabby::Shared<AssetBase> asset, const AssetHandle& id)
{
    TB_PROFILE_SCOPE_NAME("Tabby::AssetManager::RegisterAsset");

    asset->Handle = id;
    m_Mutex.lock();
    m_AssetRegistry.emplace(id, AssetInfo { asset, "" });
    m_Mutex.unlock();

    return id;
}

Shared<FileStream> AssetManager::GetFileDataStream(const std::filesystem::path& path)
{
    Shared<FileStream> file_stream;
    // Try to load from asset pack
    {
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

        bool needs_endianness_swapping = false;

        if (!FileSystem::CheckPath(DirectoryType::Asset, "lut.tbaplf"))
            goto from_files;

        Shared<FileStream> lut_stream = FileSystem::CreateFileStream(DirectoryType::Asset, "lut.tbaplf", "r");

        if (!lut_stream) {
            // TB_CORE_ERROR("Failed to create file stream.");
            goto from_files;
        }

        uint64_t path_hash = std::hash<std::string> {}(path);
        uint64_t asset_info_offset = 0;
        AssetInfo asset_info = {};

        {
            uint64_t hash_count = 0;
            uint64_t endianness = 0; // is big if not 0

            // Get the hash count
            lut_stream->Read(&hash_count, sizeof(uint64_t));
            lut_stream->Read(&endianness, sizeof(uint64_t));

#if SDL_BYTEORDER == SDL_BIG_ENDIAN
            if (endianness == 0)
#elif SDL_BYTEORDER == SDL_LIL_ENDIAN
            if (endianness != 0)
#endif
                needs_endianness_swapping = true;

            if (needs_endianness_swapping)
                hash_count = SDL_Swap64(hash_count);

            for (int i = 0; i < hash_count; i++) {
                uint64_t hash = 0;

                // get hash and compare with the paths hash
                lut_stream->Read(&hash, sizeof(uint64_t));

                if (needs_endianness_swapping)
                    hash = SDL_Swap64(hash);

                // get the offset and break if same
                if (hash == path_hash) {
                    lut_stream->Read(&asset_info_offset, sizeof(uint64_t));
                    if (needs_endianness_swapping)
                        asset_info_offset = SDL_Swap64(asset_info_offset);

                    break;
                }
            }
        }

        // get asset info
        {
            lut_stream->Seek(asset_info_offset, FileStreamWhence::FromBegining);

            bool found = false;
            std::unordered_set<uint64_t> searched_offsets {};
            AssetInfo info {};

            do {
                info = {};

                lut_stream->Read(&info.path_lenght, sizeof(uint64_t));

                if (needs_endianness_swapping)
                    info.path_lenght = SDL_Swap64(info.path_lenght);

                info.path.resize(info.path_lenght);

                lut_stream->Read(info.path.data(), sizeof(char) * info.path_lenght);
                lut_stream->Read(&info.asset_type, sizeof(uint32_t));
                lut_stream->Read(&info.offset, sizeof(uint64_t));
                lut_stream->Read(&info.data_size, sizeof(uint64_t));
                lut_stream->Read(&info.uncompressed_data_size, sizeof(uint64_t));
                lut_stream->Read(&info.compressed, sizeof(uint8_t));
                lut_stream->Read(&info.encrypted, sizeof(uint8_t));
                lut_stream->Read(&info.pack_index, sizeof(uint8_t));
                lut_stream->Read(&info.next_offset, sizeof(uint64_t));

                if (needs_endianness_swapping) {

                    info.path_lenght = path.string().size();
                    info.path = path;
                    info.asset_type = SDL_Swap32(info.asset_type);
                    info.offset = SDL_Swap64(info.offset);
                    info.data_size = SDL_Swap64(info.data_size);
                    info.uncompressed_data_size = SDL_Swap64(info.uncompressed_data_size);
                    info.next_offset = SDL_Swap64(info.next_offset);
                }

                searched_offsets.insert(asset_info_offset);

                asset_info_offset = info.next_offset;
                found = path == info.path ? true : false;

                if (found)
                    break;

                if (searched_offsets.find(info.next_offset) == searched_offsets.end())
                    break;

            } while (!found);

            if (!found) {
                // TB_CORE_ERROR("Asset was not found in Asset LUT.");
                goto from_files;
            }

            asset_info = info;
        }

        TB_CORE_INFO("Asset {}", asset_info.path);
        TB_CORE_INFO("\tPath lenght: {}", asset_info.path_lenght);
        TB_CORE_INFO("\tAsset type: {}", asset_info.asset_type);
        TB_CORE_INFO("\tOffset: {}", asset_info.offset);
        TB_CORE_INFO("\tData size: {}", asset_info.data_size);
        TB_CORE_INFO("\tUncompressed data Size: {}", asset_info.uncompressed_data_size);
        TB_CORE_INFO("\tCompressed: {}", (bool)asset_info.compressed);
        TB_CORE_INFO("\tEncrypted: {}", (bool)asset_info.encrypted);
        TB_CORE_INFO("\tPack index: {}", asset_info.pack_index);
        TB_CORE_INFO("\tNext offset: {}", asset_info.next_offset);

        if (!FileSystem::CheckPath(DirectoryType::Asset, "pack0.tbapf"))
            goto from_files;

        file_stream = FileSystem::CreateFileStream(DirectoryType::Asset, "pack0.tbapf", "r", asset_info.offset, asset_info.data_size);

        FileSystem::CloseFileStream(lut_stream);
    }

from_files:

    file_stream = FileSystem::CreateFileStream(DirectoryType::Asset, path, "r");

    return file_stream;
}

Shared<File> AssetManager::GetFileData(const std::filesystem::path& path)
{
    Shared<FileStream> file_stream = GetFileDataStream(path);

    if (!file_stream)
        return nullptr;

    Shared<File> file = FileSystem::CreateFileFromStream(file_stream);
    FileSystem::CloseFileStream(file_stream);

    return file;
}

uint32_t AssetManager::AssetTypeFromPath(const std::filesystem::path& path)
{
    uint32_t asset_type = 0;
    if (m_ExtentionToAssetType.find(path.extension()) != m_ExtentionToAssetType.end())
        asset_type = m_ExtentionToAssetType[path.extension()];

    // TB_CORE_ASSERT_TAGGED(asset_type, "Asset type not found for the file extention.");

    return asset_type;
}

Shared<Pipeline> AssetManager::CreatePipeline(const PipelineSpecification& spec)
{
    for (auto& pipeline : m_Pipelines) {
        if (pipeline->GetSpecification() == spec)
            return pipeline;
    }

    auto pipeline = Pipeline::Create(spec);
    m_Pipelines.push_back(pipeline);

    return pipeline;
}
Shared<Pipeline> AssetManager::GetPipeline(const PipelineSpecification& spec)
{
    for (auto& pipeline : m_Pipelines) {
        if (pipeline->GetSpecification() == spec)
            return pipeline;
    }
    return nullptr;
}
bool AssetManager::HasPipeline(const PipelineSpecification& spec)
{
    for (auto& pipeline : m_Pipelines) {
        if (pipeline->GetSpecification() == spec)
            return true;
    }
    return false;
}
void AssetManager::AddPipeline(Shared<Pipeline> pipeline)
{
    for (auto& existing_pipeline : m_Pipelines) {
        if (existing_pipeline->GetSpecification() == pipeline->GetSpecification())
            return;
    }
    m_Pipelines.push_back(pipeline);
}

Shared<Shader> AssetManager::GetShader(const std::filesystem::path& path, const ShaderMacroTable& macros)
{

    if (m_ShaderStorage.find(path) == m_ShaderStorage.end())
        return nullptr;

    auto& permutation_list = m_ShaderStorage.at(path);

    for (auto& permutation : permutation_list) {
        if (permutation.second == macros)
            return permutation.first;
    }

    return nullptr;
}

bool AssetManager::LoadShader(const std::filesystem::path& path, const ShaderMacroTable& macros)
{
    ShaderCompiler shader_compiler;

    for (auto& global_macro : m_GlobalShaderMacros)
        shader_compiler.AddGlobalMacro(global_macro.first, global_macro.second);

    bool result = HasShader(path, macros);

    if (result) {
        TB_CORE_WARN("Shader \"{0}\" is already loaded.", path.filename().string());
        return true;
    }

    result = FileSystem::CheckPath(DirectoryType::Asset, path);

    if (!result) {
        TB_CORE_ERROR("Shader directory not found: {0}", path.string());
        return false;
    }

    Shared<File> file = FileSystem::CreateFile(DirectoryType::Asset, path);

    auto src = reinterpret_cast<const uint8_t*>(file->GetData());

    std::string shader_source = std::string(src, src + file->GetSize());

    FileSystem::DestroyFile(file);

    ShaderCompilationResult compilation_result = shader_compiler.Compile(shader_source, path.string(), macros);

    if (!compilation_result.valid)
        return false;

    Shared<Shader> shader = Shader::Create(compilation_result.bytecode, path);

    m_Mutex.lock();
    if (m_ShaderStorage.find(path) != m_ShaderStorage.end()) {
        m_ShaderStorage[path].push_back({ shader, macros });
    } else {
        std::vector<std::pair<Shared<Shader>, ShaderMacroTable>> permutations;
        permutations.push_back({ shader, macros });
        m_ShaderStorage.emplace(path, permutations);
    }
    m_Mutex.unlock();

    return true;
}
bool AssetManager::HasShader(const std::filesystem::path& path, const ShaderMacroTable& macros)
{
    if (m_ShaderStorage.find(path) == m_ShaderStorage.end())
        return false;

    auto& permutation_list = m_ShaderStorage.at(path);

    for (auto& permutation : permutation_list) {
        if (permutation.second == macros)
            return true;
    }

    return false;
}
bool AssetManager::UnloadShader(const std::filesystem::path& path, const ShaderMacroTable& macros)
{
    if (m_ShaderStorage.find(path) == m_ShaderStorage.end())
        return false;

    auto& permutation_table = m_ShaderStorage.at(path);

    // Delete specific permutation
    uint32_t idx = 0;
    bool permutation_found = false;
    for (auto& [shader, permutation] : permutation_table) {
        if (permutation == macros) {
            shader->Destroy();
            permutation_table.erase(permutation_table.begin() + idx);
            return true;
        }
        idx++;
    }

    // Shader found, but didn't find specific permutation
    if (idx == permutation_table.size())
        return false;

    // If there's no permutations of a specific shader left, delete entry from library.
    if (!m_ShaderStorage.at(path).size()) {
        for (auto& shader : m_ShaderStorage.at(path)) {
            shader.first->Destroy();
        }
        m_ShaderStorage.erase(path);
    }

    return true;
}

// 1st pass: file tree creation
//

void AssetManager::PackAssets()
{
    AssetPacker packer {};
    packer.Pack();
}

}

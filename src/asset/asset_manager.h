#pragma once

#include "asset_base.h"
#include "core/renderer/pipeline.h"

namespace Tabby {

class Image;
class FileStream;

class AssetManager {
public:
    // TODO: Make importer functions take file stream instead of path
    using AssetImportFunction = std::function<Shared<AssetBase>(Shared<FileStream> stream, const AssetHandle& id, uint64_t flags)>;

    AssetManager();
    ~AssetManager();

    static void Init();
    static void Shutdown();

    static void FullUnload();

    static bool UnloadAsset(const AssetHandle& id);
    static bool DeregisterAsset(const AssetHandle& id);
    static AssetHandle LoadAsset(std::filesystem::path path, const AssetHandle& id = AssetHandle(), uint64_t flags = 0);
    static AssetHandle RegisterAsset(Shared<AssetBase> asset, const AssetHandle& id = AssetHandle());
    static bool HasAsset(AssetHandle id) { return m_AssetRegistry.find(id) != m_AssetRegistry.end(); }
    template <typename ResourceType>
    static Shared<ResourceType> GetAsset(AssetHandle id)
    {
        return std::static_pointer_cast<ResourceType>(m_AssetRegistry.at(id).asset);
    }
    static uint32_t AssetTypeFromPath(const std::filesystem::path& path);
    static const AssetHandle GetHandle(std::filesystem::path path) { return m_UUIDs.at(path.string()).asset->Handle; }
    static void RegisterAssetType(const uint32_t type, std::vector<std::string> extentions, const AssetImportFunction& import_func);
    static Shared<FileStream> GetFileDataStream(const std::filesystem::path& path);
    static Shared<File> GetFileData(const std::filesystem::path& path);

    static void PackAssets();

    // Pipelines
    static Shared<Pipeline> CreatePipeline(const PipelineSpecification& spec);
    static Shared<Pipeline> GetPipeline(const PipelineSpecification& spec);
    static bool HasPipeline(const PipelineSpecification& spec);
    static void AddPipeline(Shared<Pipeline> pipeline);

    // Shaders
    static Shared<Shader> GetShader(const std::filesystem::path& path, const ShaderMacroTable& macros = {});
    static bool LoadShader(const std::filesystem::path& path, const ShaderMacroTable& macros = {});
    static bool HasShader(const std::filesystem::path& path, const ShaderMacroTable& macros = {});
    static bool UnloadShader(const std::filesystem::path& path, const ShaderMacroTable& macros = {});

private:
    using ShaderStorage = std::map<std::string, std::vector<std::pair<Shared<Shader>, ShaderMacroTable>>>;

    struct AssetInfo {
        Shared<AssetBase> asset;
        std::string path;
    };

private:
    inline static AssetManager* s_Instance;

    inline static std::unordered_map<uint32_t, AssetImportFunction> m_ImportFunctions;
    inline static std::unordered_map<std::string, uint32_t> m_ExtentionToAssetType;
    inline static std::unordered_map<AssetHandle, AssetInfo> m_AssetRegistry;
    inline static std::unordered_map<std::string, AssetInfo> m_UUIDs;

    inline static std::vector<std::pair<std::string, std::string>> m_GlobalShaderMacros;
    inline static ShaderStorage m_ShaderStorage;

    inline static std::vector<Shared<Pipeline>> m_Pipelines;

    inline static std::shared_mutex m_Mutex;

    friend class AssetPacker;
};

}

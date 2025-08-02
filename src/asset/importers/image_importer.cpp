#include "image_importer.h"
#include "core/filesystem/filesystem.h"
#include "core/filesystem/file_stream.h"
#include "core/filesystem/file.h"
#include "core/foundation/util.h"

#include "core/renderer/apis/vulkan/vulkan_image.h"

#include <stb_image.h>
#include <ktx.h>
#include <ktxvulkan.h>

namespace Tabby {

inline ImageType dimentionsToImageType(uint32_t dimentions)
{
    switch (dimentions) {
    case 1:
        return ImageType::TYPE_1D;
    case 2:
        return ImageType::TYPE_2D;
    case 3:
        return ImageType::TYPE_3D;

    default:
        TB_CORE_ASSERT(false);
        return ImageType::TYPE_2D;
    };
}

Shared<Image> ImageImporter::Import(Shared<FileStream> file_stream, const AssetHandle& id)
{
    m_Image = nullptr;
    m_File = file_stream;
    m_Handle = id;

    if (Utils::GetFileExtention(m_File->GetPath()) == ".ktx")
        LoadKtxImage();
    else
        LoadImage();

    return m_Image;
}

void ImageImporter::LoadImage()
{
    Shared<File> file = FileSystem::CreateFileFromStream(m_File);

    int image_width, image_height, channels;

    stbi_set_flip_vertically_on_load(false);
    byte* raw_image_data = (byte*)stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(file->GetData()), file->GetSize(), &image_width, &image_height, &channels, 4);
    FileSystem::DestroyFile(file);

    ImageSpecification texture_spec = {};
    texture_spec.name = m_File->GetPath();
    texture_spec.pixels.assign(raw_image_data, raw_image_data + (image_width * image_height * sizeof(RGBA8)));
    texture_spec.format = ImageFormat::RGBA8_UNORM;
    texture_spec.type = ImageType::TYPE_2D;
    texture_spec.usage = ImageUsage::TEXTURE;
    texture_spec.extent = { (uint32_t)image_width, (uint32_t)image_height, 1 };
    texture_spec.array_layers = 1;
    texture_spec.mip_levels = 1;
    texture_spec.generate_mips = true;
    texture_spec.path = m_File->GetPath();

    m_Image = Image::Create(texture_spec, m_Handle);
}

void ImageImporter::LoadKtxImage()
{

    Shared<File> file = FileSystem::CreateFileFromStream(m_File);

    ktxTexture* texture;
    KTX_error_code result;
    ktx_uint8_t* image;
    ktx_uint32_t image_size;

    result = ktxTexture_CreateFromMemory(reinterpret_cast<const uint8_t*>(file->GetData()), file->GetSize(), KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &texture);
    FileSystem::DestroyFile(file);

    if (result != KTX_SUCCESS)
        return;

    ImageSpecification texture_spec = {};
    texture_spec.name = m_File->GetPath();
    texture_spec.format = convertVk(ktxTexture_GetVkFormat(texture));
    texture_spec.type = dimentionsToImageType(texture->numDimensions);
    if (texture->isCubemap)
        texture_spec.usage = ImageUsage::TEXTURE_CUBEMAP;
    else
        texture_spec.usage = ImageUsage::TEXTURE;
    texture_spec.extent = { texture->baseWidth, texture->baseHeight, texture->baseDepth };
    texture_spec.array_layers = texture->numLayers;
    texture_spec.mip_levels = texture->numLevels;
    texture_spec.generate_mips = texture->generateMipmaps;
    texture_spec.name = m_File->GetPath();

    image = ktxTexture_GetData(texture);
    image_size = ktxTexture_GetDataSize(texture);
    texture_spec.pixels.assign(image, image + image_size);

    m_Image = Image::Create(texture_spec, m_Handle);
}

}

#pragma once

#include "core/renderer/image.h"

namespace Tabby {

class FileStream;

class ImageImporter {
public:
    Shared<Image> Import(Shared<FileStream> file_stream, const AssetHandle& id);

private:
    void LoadImage();
    void LoadKtxImage();

private:
    AssetHandle m_Handle;
    Shared<FileStream> m_File;

    Shared<Image> m_Image;
};

}

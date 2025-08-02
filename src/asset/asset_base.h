#pragma once

#include "core/foundation/types.h"

namespace Tabby {

using AssetHandle = UUID;

typedef enum DefaultAssetTypes : uint32_t {
    TABBY_ASSET_TYPE_UNKNOWN = 0,
    TABBY_ASSET_TYPE_IMAGE,
    TABBY_ASSET_TYPE_SHADER,
    TABBY_ASSET_TYPE_WAVE_AUDIO,
} DefaultAssetTypes;

class AssetBase {
public:
    AssetHandle Handle;
    uint32_t Type;

    virtual void Destroy() = 0;
    bool Valid() { return Handle.Valid(); }
};

}

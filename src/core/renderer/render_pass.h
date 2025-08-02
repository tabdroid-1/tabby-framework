#pragma once

#include "image.h"

namespace Tabby {

struct RenderPassAttachments {
    ImageUsage usage;
    ImageFormat format;
};

struct RenderPassSpecification {
    std::string name;
    std::vector<RenderPassAttachments> attachments;
};

class RenderPass {
public:
    static Shared<RenderPass> Create(const RenderPassSpecification& spec);

    virtual ~RenderPass() { }

    virtual void Destroy() = 0;

    virtual const RenderPassSpecification& GetSpecification() const = 0;
};

}

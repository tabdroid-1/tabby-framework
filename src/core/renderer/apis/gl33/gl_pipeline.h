#pragma once

#include "core/renderer/pipeline.h"

#include "gl_common.h"

namespace Tabby {

struct GLColorMask {
    bool r, g, b, a;
};

class GLPipeline : public Pipeline {
public:
    GLPipeline(const PipelineSpecification& spec);
    ~GLPipeline();

    void Destroy() override;

    const PipelineSpecification& GetSpecification() const override { return m_Specification; }

private:
    PipelineSpecification m_Specification;

    int m_Program;
};

}

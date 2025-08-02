#pragma once

namespace Tabby {

class Physics3D {
public:
    Physics3D();
    ~Physics3D();

    void Init();
    void Shutdown();

private:
    inline static Physics3D* s_Instance;
};

}

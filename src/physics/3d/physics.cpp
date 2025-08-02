#include "physics/3d/physics.h"

namespace Tabby {

Physics3D::Physics3D()
{
}

Physics3D::~Physics3D()
{
}

void Physics3D::Init()
{
    if (!s_Instance)
        s_Instance = new Physics3D();
}

void Physics3D::Shutdown()
{
    if (s_Instance)
        delete s_Instance;
}

}

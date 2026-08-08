#pragma once

#include <memory>

class Mesh;

namespace Primitives
{
    std::shared_ptr<Mesh> CreateSphere(int segments = 16, int rings = 12);
}

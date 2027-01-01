#if defined(LIFECYCLE_HOST_TEST)
#include "fake_shared_node.h"

#include <stdlib.h>

namespace mesh {

SharedNode *s_shared_node = nullptr;

SharedNode &shared_node()
{
    if (!s_shared_node) abort();
    return *s_shared_node;
}

}   // namespace mesh
#endif

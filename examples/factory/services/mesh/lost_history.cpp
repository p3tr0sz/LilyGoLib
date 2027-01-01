#include "lost_history.h"

namespace mesh {

static constexpr char KEPT_AS[] = "mesh-lost-history";

static bool kept_in(const KeptValues &kept)
{
    bool is_untold = false;
    kept.read(KEPT_AS, &is_untold, sizeof(is_untold));
    return is_untold;
}

LostHistory::LostHistory(KeptValues &kept) : kept_(kept), is_untold_(kept_in(kept)) {}

void LostHistory::keep(bool is_untold)
{
    if (is_untold == is_untold_) return;
    is_untold_ = is_untold;
    kept_.keep(KEPT_AS, &is_untold_, sizeof(is_untold_));
}

}   // namespace mesh

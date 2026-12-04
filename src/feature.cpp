#include <algorithm>
#include <shore/concept.h>
#include <shore/feature.h>

namespace shore {
namespace {
template <typename T>
void RegisterUnique(std::vector<T*>& values, T* value) {
    if (value && std::find(values.begin(), values.end(), value) == values.end()) values.push_back(value);
}
}  // namespace

void SHFeature::AddFeature(SHFeature* feature) {
    if (!feature || feature == this) return;
    for (SHFeature* ancestor = this; ancestor; ancestor = ancestor->parent_)
        if (ancestor == feature) return;
    if (feature->parent_) {
        auto& siblings = feature->parent_->features_;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), feature), siblings.end());
    }
    feature->parent_ = this;
    RegisterUnique(features_, feature);
}

void SHFeature::AddConcept(SHConcept* item) {
    if (!item) return;
    if (item->parent_) {
        auto& concepts = item->parent_->concepts_;
        concepts.erase(std::remove(concepts.begin(), concepts.end(), item), concepts.end());
    }
    item->parent_ = this;
    RegisterUnique(concepts_, item);
}

void SHFeature::Install(SHFrame& frame) const {
    InstallTools(frame);
    for (SHConcept* item : concepts_) if (item) item->Install(frame);
    for (SHFeature* feature : features_) if (feature) feature->Install(frame);
}

}  // namespace shore

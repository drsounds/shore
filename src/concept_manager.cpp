#include <shore/concept_manager.h>
#include <shore/feature.h>
#include <shore/feature_manager.h>

namespace shore {

SHConceptContext::SHConceptContext(std::string conceptId, SHFeatureManager* features)
    : conceptId_(std::move(conceptId)), features_(features) {}
SHConceptContext::~SHConceptContext() = default;

SHFeature* SHConceptContext::RegisterFeature(std::unique_ptr<SHFeature> feature) {
    if (!feature || !features_) return nullptr;
    featureIds_.push_back(feature->Id());
    return features_->Register(std::move(feature));
}

void SHConceptContext::Undo() {
    if (features_)
        for (auto it = featureIds_.rbegin(); it != featureIds_.rend(); ++it) features_->Unregister(*it);
    featureIds_.clear();
}

SHConceptManager::SHConceptManager(SHFeatureManager* features) : features_(features) {}

SHConceptManager::~SHConceptManager() {
    std::vector<SHConcept*> concepts = All();
    for (auto it = concepts.rbegin(); it != concepts.rend(); ++it) (*it)->OnDeactivate();
}

std::unique_ptr<SHConceptContext> SHConceptManager::CreateContext(const std::string& conceptId) {
    return std::unique_ptr<SHConceptContext>(new SHConceptContext(conceptId, features_));
}

SHConcept* SHConceptManager::Register(std::unique_ptr<SHConcept> item) {
    SHConcept* registered = SHBaseAspectManager<SHConcept>::Register(std::move(item));
    if (!registered) return nullptr;
    const std::string id = registered->Id();
    std::unique_ptr<SHConceptContext> context = CreateContext(id);
    SHConceptContext* raw = context.get();
    contexts_[id] = std::move(context);
    if (raw) registered->OnActivate(*raw);
    return registered;
}

void SHConceptManager::Unregister(const std::string& id) {
    if (SHConcept* registered = Get(id)) registered->OnDeactivate();
    auto it = contexts_.find(id);
    if (it != contexts_.end()) {
        if (it->second) it->second->Undo();
        contexts_.erase(it);
    }
    SHBaseAspectManager<SHConcept>::Unregister(id);
}

}  // namespace shore

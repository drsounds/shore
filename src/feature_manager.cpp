#include <shore/feature_manager.h>

namespace shore {

SHFeature* SHFeatureManager::Register(std::unique_ptr<SHFeature> feature) {
    SHFeature* registered = SHBaseAspectManager<SHFeature>::Register(std::move(feature));
    if (registered) OnFeatureRegistered(*registered);
    return registered;
}

void SHFeatureManager::Unregister(const std::string& id) {
    if (SHFeature* feature = Get(id)) OnFeatureUnregistering(*feature);
    SHBaseAspectManager<SHFeature>::Unregister(id);
}

}  // namespace shore

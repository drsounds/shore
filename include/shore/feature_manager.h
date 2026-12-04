#pragma once
#include "aspect_manager.h"
#include "feature.h"

namespace shore {

/// Owning registry of features. Applications derive from it and override the
/// hooks to wire a feature into their UI when it is registered (mount its
/// views, add its navigation, ...) and to take it out again.
class SHFeatureManager : public SHBaseAspectManager<SHFeature> {
public:
    /// Registers the feature, then calls OnFeatureRegistered().
    SHFeature* Register(std::unique_ptr<SHFeature> feature) override;
    /// Calls OnFeatureUnregistering(), then destroys the feature.
    void Unregister(const std::string& id) override;

protected:
    virtual void OnFeatureRegistered(SHFeature& feature) { (void)feature; }
    virtual void OnFeatureUnregistering(SHFeature& feature) { (void)feature; }
};

}  // namespace shore

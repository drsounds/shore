#pragma once
#include <string>
#include "aspect.h"
#include "feature_registry.h"

namespace shore {

class SHConceptContext;

/// A feature domain (a library, web browsing, search, ...). Registered with an
/// SHConceptManager it is activated and contributes its features through the
/// SHConceptContext; everything added that way is removed again when the
/// concept is unregistered.
///
/// Give it its identity through the constructor, or derive from it and
/// override Id() and Name().
class SHConcept : public SHAspect, public SHFeatureRegistry {
public:
    SHConcept() : parent_(nullptr) {}
    SHConcept(const std::string& id, const std::string& name, SHFeature* parent = nullptr);
    std::string Id() const override { return id_; }
    std::string Name() const override { return name_; }
    SHFeature* Parent() const { return parent_; }
    void Install(SHFrame& frame) const { InstallTools(frame); }

    /// Called by the SHConceptManager when the concept is registered.
    virtual void OnActivate(SHConceptContext& context) { (void)context; }
    /// Releases whatever OnActivate() acquired outside the context.
    virtual void OnDeactivate() {}
    /// Icon shown for the concept; empty falls back to a default.
    virtual std::string IconPath() const { return std::string(); }
private:
    friend class SHFeature;
    std::string id_;
    std::string name_;
    SHFeature* parent_;
};

}  // namespace shore

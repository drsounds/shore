#pragma once
#include <map>
#include <memory>
#include <string>
#include "aspect_manager.h"
#include "concept.h"
#include "concept_context.h"

namespace shore {

class SHFeatureManager;

/// Owning registry of concepts. Registering a concept activates it with a
/// recording SHConceptContext; unregistering deactivates it and removes
/// everything it contributed.
class SHConceptManager : public SHBaseAspectManager<SHConcept> {
public:
    /// `features` is where concepts register their features; may be null.
    explicit SHConceptManager(SHFeatureManager* features = nullptr);
    /// Deactivates every concept (in reverse order) without undoing its
    /// contributions: the application is being torn down.
    ~SHConceptManager() override;

    SHConcept* Register(std::unique_ptr<SHConcept> item) override;
    void Unregister(const std::string& id) override;

protected:
    /// The context a concept is activated with. Override to hand out an
    /// application-specific subclass.
    virtual std::unique_ptr<SHConceptContext> CreateContext(const std::string& conceptId);
    SHFeatureManager* Features() const { return features_; }

private:
    SHFeatureManager* features_;
    std::map<std::string, std::unique_ptr<SHConceptContext>> contexts_;
};

}  // namespace shore

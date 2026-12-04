#pragma once
#include <memory>
#include <string>
#include <vector>

namespace shore {

class SHFeature;
class SHFeatureManager;

/// Registration surface handed to SHConcept::OnActivate(). Every contribution
/// made through it is recorded, so unregistering the concept undoes exactly
/// what it added.
///
/// Applications that let concepts contribute more than features (views,
/// search providers, ...) derive from it, add those registration methods and
/// extend Undo(); SHConceptManager::CreateContext() hands out the subclass.
class SHConceptContext {
public:
    SHConceptContext(std::string conceptId, SHFeatureManager* features);
    virtual ~SHConceptContext();

    /// Id of the concept being activated.
    const std::string& ConceptId() const { return conceptId_; }

    /// Registers a feature with the application's feature manager. Null when
    /// there is none.
    virtual SHFeature* RegisterFeature(std::unique_ptr<SHFeature> feature);

    /// Removes every contribution, newest first.
    virtual void Undo();

protected:
    SHFeatureManager* Features() const { return features_; }

private:
    std::string conceptId_;
    SHFeatureManager* features_;
    std::vector<std::string> featureIds_;
};

}  // namespace shore

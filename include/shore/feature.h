#pragma once
#include <string>
#include <vector>
#include "aspect.h"
#include "feature_registry.h"

namespace shore {

class SHConcept;

/// A unit of application functionality: tools, documents, views and services,
/// optionally nested. A feature is an aspect, so it can also be owned by an
/// SHFeatureManager (directly, or through SHConceptContext::RegisterFeature).
///
/// Give it its identity through the constructor, or derive from it and
/// override Id() and Name().
class SHFeature : public SHAspect, public SHFeatureRegistry {
public:
    SHFeature() : parent_(nullptr) {}
    SHFeature(const std::string& id, const std::string& name, SHFeature* parent = nullptr)
        : id_(id), name_(name), parent_(nullptr) { if (parent) parent->AddFeature(this); }
    std::string Id() const override { return id_; }
    std::string Name() const override { return name_; }
    SHFeature* Parent() const { return parent_; }
    void AddFeature(SHFeature* feature);
    void AddConcept(SHConcept* item);
    void Install(SHFrame& frame) const;
    const std::vector<SHFeature*>& Features() const { return features_; }
    const std::vector<SHConcept*>& Concepts() const { return concepts_; }
private:
    std::string id_;
    std::string name_;
    SHFeature* parent_;
    std::vector<SHFeature*> features_;
    std::vector<SHConcept*> concepts_;
};

}  // namespace shore

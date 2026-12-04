#pragma once
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include "aspect.h"

namespace shore {

/// A registry of one kind of aspect, keyed by SHAspect::Id(). Managers own the
/// aspects registered with them.
template <class T>
class SHAspectManager : public SHAspectManagerBase {
public:
    /// Takes ownership of aspect and returns it. An aspect with the same id
    /// is unregistered first.
    virtual T* Register(std::unique_ptr<T> aspect) = 0;
    /// Unregisters and destroys the aspect with this id, if any.
    virtual void Unregister(const std::string& id) = 0;
    virtual T* Get(const std::string& id) const = 0;
    /// Every registered aspect, in registration order.
    virtual std::vector<T*> All() const = 0;
};

/// Insertion-ordered id -> aspect registry. Concrete managers extend it and
/// override Register() / Unregister() to wire aspects into the running
/// application (and to undo that again).
template <class T>
class SHBaseAspectManager : public SHAspectManager<T> {
public:
    T* Register(std::unique_ptr<T> aspect) override {
        if (!aspect) return nullptr;
        // Virtual, so a subclass can undo whatever the old aspect added.
        if (Find(aspect->Id()) != nodes_.end()) this->Unregister(aspect->Id());
        T* raw = aspect.get();
        nodes_.push_back(std::move(aspect));
        raw->OnRegister(*this);
        return raw;
    }

    void Unregister(const std::string& id) override {
        auto it = Find(id);
        if (it != nodes_.end()) nodes_.erase(it);
    }

    T* Get(const std::string& id) const override {
        auto it = Find(id);
        return it == nodes_.end() ? nullptr : it->get();
    }

    std::vector<T*> All() const override {
        std::vector<T*> result;
        result.reserve(nodes_.size());
        for (const auto& node : nodes_) result.push_back(node.get());
        return result;
    }

    bool Empty() const { return nodes_.empty(); }

private:
    using Nodes = std::vector<std::unique_ptr<T>>;

    typename Nodes::const_iterator Find(const std::string& id) const {
        return std::find_if(nodes_.begin(), nodes_.end(),
                            [&](const std::unique_ptr<T>& node) { return node->Id() == id; });
    }

    Nodes nodes_;
};

}  // namespace shore

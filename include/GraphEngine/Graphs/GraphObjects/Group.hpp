#pragma once

#include <initializer_list>
#include <type_traits>
#include <vector>

#include <GraphEngine/Graphs/GraphObjects/GraphObject.hpp>

// A geometry-free container. Its children are registered and drawn separately.
class Group : public GraphObject
{
public:
    Group() = default;
    Group(std::initializer_list<GraphMathObject*> members);
    explicit Group(const std::vector<GraphMathObject*>& members);
    template <typename... Members,
              typename = std::enable_if_t<(std::is_base_of_v<GraphMathObject, Members> && ...)>>
    explicit Group(Members*... members)
    {
        (add(static_cast<GraphMathObject*>(members)), ...);
    }
    void add(GraphMathObject* member);

    void generatePoints() override;
};

// Vectorized groups contain GraphMathObject members, including GraphObject shapes.
class VGroup : public Group
{
public:
    using Group::Group;
};

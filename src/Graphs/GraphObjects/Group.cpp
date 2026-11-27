#include <GraphEngine/Graphs/GraphObjects/Group.hpp>

Group::Group(std::initializer_list<GraphMathObject*> members)
    : Group(std::vector<GraphMathObject*>(members))
{
}

Group::Group(const std::vector<GraphMathObject*>& members)
{
    for (GraphMathObject* member : members)
        if (member != nullptr)
            add(member);
}

void Group::add(GraphMathObject* member)
{
    if (member != nullptr)
        GraphMathObject::add(member);
}

void Group::generatePoints()
{
    points.clear();
}

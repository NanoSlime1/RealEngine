#pragma once

#include <memory>

class GameObject;

class HierarchyPanel
{
public:
    void Draw(const std::shared_ptr<GameObject>& root);

    std::shared_ptr<GameObject> GetSelected() const { return m_Selected.lock(); }

private:
    void DrawNode(const std::shared_ptr<GameObject>& node);
    
    std::weak_ptr<GameObject> m_Selected;
};

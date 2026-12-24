#pragma once

#include <memory>

class GameObject;

class HierarchyPanel
{
public:
    void Draw(const std::shared_ptr<GameObject>& root);

    std::shared_ptr<GameObject> GetSelected() const { return m_Selected.lock(); }
    // Also opens the tree down to the node
    void SetSelected(const std::shared_ptr<GameObject>& node) { m_Selected = node; m_RevealSelected = true; }

private:
    void DrawNode(const std::shared_ptr<GameObject>& node);
    
    std::weak_ptr<GameObject> m_Selected;
    bool m_RevealSelected = false;
};

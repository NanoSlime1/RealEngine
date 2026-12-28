#pragma once

#include <memory>
#include <string>

class GameObject;

class HierarchyPanel
{
public:
    enum class Drop { Into, Before, After };

    
    struct Change
    {
        std::shared_ptr<GameObject> Object;
       
        std::shared_ptr<GameObject> Target;
        Drop Place = Drop::Into;
        std::string Name;
        bool IsNewFolder = false;
    };

    Change Draw(const std::shared_ptr<GameObject>& root, bool canEdit);

    std::shared_ptr<GameObject> GetSelected() const { return m_Selected.lock(); }
    
    void SetSelected(const std::shared_ptr<GameObject>& node) { m_Selected = node; m_RevealSelected = true; }

private:
    void DrawNode(const std::shared_ptr<GameObject>& node);
    
    std::weak_ptr<GameObject> m_Selected;
    std::weak_ptr<GameObject> m_Renamed;
    std::weak_ptr<GameObject> m_Dragged;
    char m_NameBuffer[128] = {};
    bool m_FocusName = false;
    Change m_Change;
    bool m_RevealSelected = false;
};

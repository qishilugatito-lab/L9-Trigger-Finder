#pragma once
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

#include "editor.hpp"

namespace tf {

enum class View : std::uint8_t { Triggers, Ids };

struct State {
    IdType type = IdType::Group;
    View view = View::Ids;
    Category category = Category::All;
    Usage usage = Usage::All;
    std::string query;
    int page = 0;
};

class FinderPopup final : public geode::Popup {
public:
    static FinderPopup* create(EditorUI* ui);

    // Acciones de los botones (el banco de pruebas usa las mismas).
    void stepType(int delta);
    void setView(View view);
    void cycleFilter();
    void setQuery(std::string const& query);
    void useSelection();
    void showActivators(std::size_t row);
    void showId(std::size_t row);
    void jumpToRow(std::size_t row);
    void selectAll();
    void goBack();
    void stepPage(int delta);

    State const& state() const { return m_state; }
    std::vector<Hit> const& hits() const { return m_hits; }
    std::vector<IdInfo> const& idRows() const { return m_ids; }
    Scan const& scan() const { return m_scan; }

    void onClose(cocos2d::CCObject* sender) override;
    bool scrollWheel(float y, float x) override;

private:
    bool init(EditorUI* ui);
    bool loadSelection();
    void pushHistory();
    void refresh();
    void addHitRow(std::size_t index, float y);
    void addIdRow(std::size_t index, float y);
    void jump(std::vector<geode::Ref<GameObject>> targets);
    std::size_t rowsTotal() const;

    EditorUI* m_ui = nullptr;
    Scan m_scan;
    State m_state;
    std::vector<Hit> m_hits;
    std::vector<IdInfo> m_ids;

    geode::TextInput* m_input = nullptr;
    cocos2d::CCNode* m_list = nullptr;
    cocos2d::CCMenu* m_rowMenu = nullptr;
    cocos2d::CCLabelBMFont* m_typeLabel = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;
    cocos2d::CCLabelBMFont* m_empty = nullptr;
    cocos2d::CCLabelBMFont* m_pageLabel = nullptr;
    ButtonSprite* m_triggersTab = nullptr;
    ButtonSprite* m_idsTab = nullptr;
    ButtonSprite* m_filterSprite = nullptr;
    CCMenuItemSpriteExtra* m_backButton = nullptr;
    CCMenuItemSpriteExtra* m_prevButton = nullptr;
    CCMenuItemSpriteExtra* m_nextButton = nullptr;
    CCMenuItemSpriteExtra* m_selectAllButton = nullptr;
};

// Abre el panel; devuelve nullptr si ya habia uno.
FinderPopup* openFinder(EditorUI* ui);

} // namespace tf

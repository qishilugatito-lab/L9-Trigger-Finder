#include "popup.hpp"

#include <algorithm>
#include <cmath>
#include <set>

using namespace geode::prelude;

namespace tf {
namespace {

constexpr float kWidth = 440.f;
constexpr float kHeight = 300.f;
constexpr int kRows = 6;
constexpr float kRowHeight = 27.f;
constexpr float kListTop = 204.f;

// El panel recuerda la ultima busqueda entre aperturas.
State s_last;
std::vector<State> s_history;
int s_lastJump = -1;

CCMenuItemSpriteExtra* makeItem(CCNode* sprite, std::function<void()> action) {
    return CCMenuItemExt::createSpriteExtra(
        sprite, [action = std::move(action)](CCMenuItemSpriteExtra* sender) {
            // La accion puede reconstruir la lista y soltar este mismo boton.
            sender->retain();
            sender->autorelease();
            action();
        });
}

ButtonSprite* makeSprite(char const* text, int width, char const* background = "GJ_button_01.png",
                         float scale = .7f) {
    auto sprite = ButtonSprite::create(text, width, true, "bigFont.fnt", background, 28.f, .6f);
    sprite->setScale(scale);
    return sprite;
}

CCSprite* makeArrow(bool right) {
    auto sprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    sprite->setScale(.45f);
    sprite->setFlipX(right);
    return sprite;
}

CCLabelBMFont* makeLabel(char const* font, float scale, CCPoint position, CCNode* parent,
                         CCPoint anchor = {.5f, .5f}) {
    auto label = CCLabelBMFont::create("", font);
    label->setScale(scale);
    label->setAnchorPoint(anchor);
    label->setPosition(position);
    parent->addChild(label);
    return label;
}

std::string joinNumbers(std::vector<int> const& values) {
    std::string out;
    for (int value : values) {
        if (!out.empty()) out += ",";
        out += std::to_string(value);
    }
    return out;
}

void setText(CCLabelBMFont* label, std::string const& text, float scale, float maxWidth) {
    label->setString(text.c_str());
    label->limitLabelWidth(maxWidth, scale, .1f);
}

CCSprite* objectIcon(int objectID) {
    auto const frame = ObjectToolbox::sharedState()->intKeyToFrame(objectID);
    if (!frame || !*frame) return nullptr;
    auto sprite = CCSprite::createWithSpriteFrameName(frame);
    if (!sprite) return nullptr;
    auto const size = sprite->getContentSize();
    float const side = std::max(size.width, size.height);
    if (side > 0) sprite->setScale(22.f / side);
    return sprite;
}

} // namespace

FinderPopup* openFinder(EditorUI* ui) {
    auto const scene = CCDirector::get()->getRunningScene();
    if (!ui || !scene || scene->getChildByID("finder-popup"_spr)) return nullptr;
    auto const popup = FinderPopup::create(ui);
    if (!popup) return nullptr;
    popup->setID("finder-popup"_spr);
    popup->show();
    return popup;
}

FinderPopup* FinderPopup::create(EditorUI* ui) {
    auto popup = new FinderPopup();
    if (popup->init(ui)) {
        popup->autorelease();
        return popup;
    }
    delete popup;
    return nullptr;
}

bool FinderPopup::init(EditorUI* ui) {
    if (!Popup::init(kWidth, kHeight)) return false;
    m_ui = ui;
    m_scan = scanLevel(ui->m_editorLayer);
    this->setTitle("Trigger Finder", "goldFont.fnt", .65f, 17.f);

    auto const menu = CCMenu::create();
    menu->setID("controls"_spr);
    menu->setPosition({0.f, 0.f});
    menu->setContentSize(m_size);
    m_mainLayer->addChild(menu, 5);
    auto const button = [menu](CCNode* sprite, CCPoint position, std::function<void()> action) {
        auto item = makeItem(sprite, std::move(action));
        item->setPosition(position);
        menu->addChild(item);
        return item;
    };

    // Fila 1: tipo de ID, buscador y seleccion del editor.
    button(makeArrow(false), {22.f, 262.f}, [this] { this->stepType(-1); });
    m_typeLabel = makeLabel("bigFont.fnt", .45f, {75.f, 262.f}, m_mainLayer);
    button(makeArrow(true), {128.f, 262.f}, [this] { this->stepType(1); });

    m_input = TextInput::create(180.f, "ID, rango o lista", "chatFont.fnt");
    m_input->setFilter("0123456789-, ");
    m_input->setMaxCharCount(48);
    m_input->setPosition({244.f, 262.f});
    m_input->setCallback([this](std::string const& text) {
        m_state.query = text;
        m_state.page = 0;
        this->refresh();
    });
    m_mainLayer->addChild(m_input, 5);
    button(makeSprite("Seleccion", 84), {386.f, 262.f}, [this] { this->useSelection(); });

    // Fila 2: vista, filtro y vuelta atras.
    m_triggersTab = makeSprite("Triggers", 76);
    button(m_triggersTab, {44.f, 234.f}, [this] { this->setView(View::Triggers); });
    m_idsTab = makeSprite("IDs", 44);
    button(m_idsTab, {99.f, 234.f}, [this] { this->setView(View::Ids); });
    m_filterSprite = makeSprite("Filtro", 190, "GJ_button_05.png");
    button(m_filterSprite, {208.f, 234.f}, [this] { this->cycleFilter(); });
    m_backButton = button(makeSprite("Atras", 60, "GJ_button_04.png"), {396.f, 234.f},
                          [this] { this->goBack(); });

    m_status = makeLabel("chatFont.fnt", .6f, {kWidth / 2, 214.f}, m_mainLayer);
    m_empty = makeLabel("chatFont.fnt", .7f, {kWidth / 2, 124.f}, m_mainLayer);

    m_list = CCNode::create();
    m_list->setID("rows"_spr);
    m_mainLayer->addChild(m_list, 2);
    m_rowMenu = CCMenu::create();
    m_rowMenu->setID("row-buttons"_spr);
    m_rowMenu->setPosition({0.f, 0.f});
    m_rowMenu->setContentSize(m_size);
    m_mainLayer->addChild(m_rowMenu, 6);

    // Pie: paginas y seleccionar todo.
    m_prevButton = button(makeArrow(false), {172.f, 22.f}, [this] { this->stepPage(-1); });
    m_pageLabel = makeLabel("bigFont.fnt", .4f, {220.f, 22.f}, m_mainLayer);
    m_nextButton = button(makeArrow(true), {268.f, 22.f}, [this] { this->stepPage(1); });
    m_selectAllButton = button(makeSprite("Seleccionar todo", 140), {372.f, 22.f},
                               [this] { this->selectAll(); });

    m_state = s_last;
    this->loadSelection();
    m_input->setString(m_state.query);
    this->setMouseEnabled(true);
    this->refresh();
    return true;
}

// Con objetos seleccionados, la busqueda parte de sus grupos ("quien actua sobre esto").
bool FinderPopup::loadSelection() {
    auto const selected = m_ui->getSelectedObjects();
    if (!selected || selected->count() == 0) return false;
    if (selected->count() == 1 &&
        static_cast<GameObject*>(selected->objectAtIndex(0))->m_uniqueID == s_lastJump)
        return false; // se llego aqui con "Ir": conservar la lista anterior

    std::set<int> groups;
    for (auto object : CCArrayExt<GameObject*>(selected)) {
        if (!object->m_groups) continue;
        for (int i = 0; i < object->m_groupCount; ++i) groups.insert((*object->m_groups)[i]);
    }

    State next;
    next.view = View::Triggers;
    if (!groups.empty()) {
        next.query = joinNumbers({groups.begin(), groups.end()});
    }
    else {
        // Sin grupos: usar la primera ID sobre la que actua el trigger seleccionado.
        auto const object = static_cast<GameObject*>(selected->objectAtIndex(0));
        std::string const save = object->getSaveString(m_ui->m_editorLayer);
        auto const refs = extractRefs(object->m_objectID, parseProps(save), object->m_isTrigger);
        auto const ref = std::find_if(refs.begin(), refs.end(),
                                      [](IdRef const& r) { return !isMemberRole(r.role); });
        if (ref == refs.end()) return false;
        next.type = ref->type;
        next.query = std::to_string(ref->id);
    }
    m_state = next;
    return true;
}

void FinderPopup::useSelection() {
    auto const previous = m_state;
    s_lastJump = -1;
    if (!this->loadSelection()) {
        Notification::create("Selecciona un objeto con grupos o un trigger")->show();
        return;
    }
    s_history.push_back(previous);
    m_input->setString(m_state.query);
    this->refresh();
}

void FinderPopup::pushHistory() {
    s_history.push_back(m_state);
    if (s_history.size() > 32) s_history.erase(s_history.begin());
}

void FinderPopup::stepType(int delta) {
    int const count = static_cast<int>(IdType::Count);
    m_state.type = static_cast<IdType>((static_cast<int>(m_state.type) + delta + count) % count);
    m_state.page = 0;
    m_state.category = Category::All;
    if (m_state.usage == Usage::WithoutObjects && !supportsWithoutObjects(m_state.type))
        m_state.usage = Usage::All;
    this->refresh();
}

void FinderPopup::setView(View view) {
    m_state.view = view;
    m_state.page = 0;
    this->refresh();
}

void FinderPopup::cycleFilter() {
    m_state.page = 0;
    if (m_state.view == View::Ids) {
        int next = (static_cast<int>(m_state.usage) + 1) % static_cast<int>(Usage::Count);
        if (static_cast<Usage>(next) == Usage::WithoutObjects &&
            !supportsWithoutObjects(m_state.type))
            next = 0;
        m_state.usage = static_cast<Usage>(next);
    }
    else {
        // Solo se ofrecen las categorias que tienen resultados.
        auto const query = IdQuery::parse(m_state.query);
        int const count = static_cast<int>(Category::Count);
        int next = static_cast<int>(m_state.category);
        do {
            next = (next + 1) % count;
        } while (next != 0 && (!query || m_scan.index.find(m_state.type, *query,
                                                          static_cast<Category>(next)).empty()));
        m_state.category = static_cast<Category>(next);
    }
    this->refresh();
}

void FinderPopup::setQuery(std::string const& query) {
    m_state.query = query;
    m_state.page = 0;
    m_input->setString(query);
    this->refresh();
}

void FinderPopup::showActivators(std::size_t row) {
    if (row >= m_hits.size()) return;
    auto const groups = m_scan.index.object(m_hits[row].object).groups;
    if (groups.empty()) return;
    this->pushHistory();
    m_state.type = IdType::Group;
    m_state.view = View::Triggers;
    m_state.category = Category::Activate;
    this->setQuery(joinNumbers(groups));
}

void FinderPopup::showId(std::size_t row) {
    if (row >= m_ids.size()) return;
    int const id = m_ids[row].id;
    this->pushHistory();
    m_state.view = View::Triggers;
    m_state.category = Category::All;
    this->setQuery(std::to_string(id));
}

void FinderPopup::goBack() {
    if (s_history.empty()) return;
    m_state = s_history.back();
    s_history.pop_back();
    m_input->setString(m_state.query);
    this->refresh();
}

std::size_t FinderPopup::rowsTotal() const {
    return m_state.view == View::Triggers ? m_hits.size() : m_ids.size();
}

void FinderPopup::stepPage(int delta) {
    int const pages = std::max<int>(1, (this->rowsTotal() + kRows - 1) / kRows);
    int const page = std::clamp(m_state.page + delta, 0, pages - 1);
    if (page == m_state.page) return;
    m_state.page = page;
    this->refresh();
}

bool FinderPopup::scrollWheel(float y, float) {
    if (y != 0) this->stepPage(y > 0 ? 1 : -1);
    return true;
}

void FinderPopup::jump(std::vector<Ref<GameObject>> targets) {
    if (targets.empty()) return;
    auto const ui = m_ui;
    s_lastJump = targets.front()->m_uniqueID;
    this->onClose(nullptr);
    if (focusObjects(ui, targets) == 0)
        Notification::create("Ese objeto ya no esta en el nivel")->show();
}

void FinderPopup::jumpToRow(std::size_t row) {
    std::vector<Ref<GameObject>> targets;
    if (m_state.view == View::Triggers) {
        if (row < m_hits.size()) targets.push_back(m_scan.objects[m_hits[row].object]);
    }
    else if (row < m_ids.size()) {
        for (auto index : m_scan.index.members(m_state.type, m_ids[row].id))
            targets.push_back(m_scan.objects[index]);
    }
    this->jump(std::move(targets));
}

void FinderPopup::selectAll() {
    if (m_state.view != View::Triggers) return;
    std::set<std::size_t> unique;
    for (auto const& hit : m_hits) unique.insert(hit.object);
    std::vector<Ref<GameObject>> targets;
    for (auto index : unique) targets.push_back(m_scan.objects[index]);
    this->jump(std::move(targets));
}

void FinderPopup::onClose(CCObject* sender) {
    s_last = m_state;
    Popup::onClose(sender);
}

void FinderPopup::refresh() {
    m_list->removeAllChildren();
    m_rowMenu->removeAllChildren();
    m_hits.clear();
    m_ids.clear();

    bool const triggers = m_state.view == View::Triggers;
    auto const query = IdQuery::parse(m_state.query);
    std::string status;
    std::string empty;
    std::string filter;

    if (triggers) filter = std::string("Filtro: ") + categoryName(m_state.category);
    else filter = std::string("Mostrar: ") + usageName(m_state.usage);

    if (!query) {
        empty = "Escribe un ID (5), un rango (1-20) o una lista (3,7)";
    }
    else if (triggers) {
        m_hits = m_scan.index.find(m_state.type, *query, m_state.category);
        bool const single = query->ranges.size() == 1 &&
                            query->ranges.front().first == query->ranges.front().second;
        status = std::to_string(m_hits.size()) + (m_hits.size() == 1 ? " resultado" : " resultados");
        if (single) {
            int const id = query->ranges.front().first;
            auto const info = m_scan.index.info(m_state.type, id);
            status = idLabel(m_state.type, id) + ": " + status;
            if (info.objects > 0) status += " | " + std::to_string(info.objects) +
                (info.objects == 1 ? " objeto la tiene" : " objetos la tienen");
        }
        if (m_hits.empty()) {
            empty = m_state.category == Category::All
                ? "Ningun trigger usa esta ID"
                : "Sin resultados con este filtro";
        }
    }
    else {
        m_ids = m_scan.index.ids(m_state.type, *query, m_state.usage);
        status = std::to_string(m_ids.size()) + " IDs de tipo " + typeName(m_state.type);
        if (m_ids.empty()) empty = "No hay IDs que cumplan la busqueda";
    }

    int const total = static_cast<int>(this->rowsTotal());
    int const pages = std::max(1, (total + kRows - 1) / kRows);
    m_state.page = std::clamp(m_state.page, 0, pages - 1);
    for (int slot = 0; slot < kRows; ++slot) {
        int const index = m_state.page * kRows + slot;
        if (index >= total) break;
        float const y = kListTop - kRowHeight * (slot + .5f);
        auto const background = CCLayerColor::create(
            {0, 0, 0, static_cast<GLubyte>(slot % 2 ? 45 : 80)}, kWidth - 20.f, kRowHeight - 2.f);
        background->setPosition({10.f, y - (kRowHeight - 2.f) / 2});
        m_list->addChild(background);
        if (triggers) this->addHitRow(index, y);
        else this->addIdRow(index, y);
    }

    setText(m_typeLabel, typeName(m_state.type), .45f, 82.f);
    setText(m_status, status, .6f, kWidth - 30.f);
    setText(m_empty, empty, .7f, kWidth - 30.f);
    setText(m_pageLabel, std::to_string(m_state.page + 1) + "/" + std::to_string(pages), .4f, 60.f);
    m_filterSprite->setString(filter.c_str());
    m_triggersTab->updateBGImage(triggers ? "GJ_button_02.png" : "GJ_button_04.png");
    m_idsTab->updateBGImage(triggers ? "GJ_button_04.png" : "GJ_button_02.png");
    m_prevButton->setVisible(pages > 1);
    m_nextButton->setVisible(pages > 1);
    m_pageLabel->setVisible(pages > 1);
    m_backButton->setVisible(!s_history.empty());
    m_selectAllButton->setVisible(triggers && !m_hits.empty());
}

void FinderPopup::addHitRow(std::size_t index, float y) {
    auto const& hit = m_hits[index];
    auto const& record = m_scan.index.object(hit.object);
    auto const object = m_scan.objects[hit.object].data();

    if (auto icon = objectIcon(record.objectID)) {
        icon->setPosition({23.f, y});
        m_list->addChild(icon);
    }

    auto const title = makeLabel("bigFont.fnt", .34f, {39.f, y + 5.f}, m_list, {0.f, .5f});
    setText(title, objectName(record.objectID) + " | " + idLabel(m_state.type, hit.id), .34f, 290.f);

    std::string detail;
    for (auto role : hit.roles) {
        if (!detail.empty()) detail += ", ";
        detail += roleName(role);
    }
    detail += "  -  x " + std::to_string(static_cast<int>(std::lround(object->getPositionX())));
    detail += "  y " + std::to_string(static_cast<int>(std::lround(object->getPositionY())));
    detail += "  -  capa " + std::to_string(object->m_editorLayer);
    if (!record.groups.empty()) detail += "  -  grupos " + joinNumbers(record.groups);
    auto const info = makeLabel("chatFont.fnt", .5f, {39.f, y - 6.f}, m_list, {0.f, .5f});
    info->setColor({200, 230, 255});
    setText(info, detail, .5f, 300.f);

    auto const go = makeItem(makeSprite("Ir", 30, "GJ_button_01.png", .65f),
                             [this, index] { this->jumpToRow(index); });
    go->setPosition({414.f, y});
    m_rowMenu->addChild(go);
    if (!record.groups.empty()) {
        auto const who = makeItem(makeSprite("Quien?", 62, "GJ_button_02.png", .65f),
                                  [this, index] { this->showActivators(index); });
        who->setPosition({372.f, y});
        m_rowMenu->addChild(who);
    }
}

void FinderPopup::addIdRow(std::size_t index, float y) {
    auto const& row = m_ids[index];
    auto const title = makeLabel("bigFont.fnt", .4f, {18.f, y}, m_list, {0.f, .5f});
    setText(title, idLabel(m_state.type, row.id), .4f, 150.f);

    std::string detail = "usos: " + std::to_string(row.triggers);
    if (supportsWithoutObjects(m_state.type))
        detail += "   objetos: " + std::to_string(row.objects);
    auto const info = makeLabel("chatFont.fnt", .65f, {180.f, y}, m_list, {0.f, .5f});
    info->setColor({200, 230, 255});
    setText(info, detail, .65f, 150.f);

    auto const open = makeItem(makeSprite("Ver", 40, "GJ_button_02.png", .65f),
                               [this, index] { this->showId(index); });
    open->setPosition({410.f, y});
    m_rowMenu->addChild(open);
    if (row.objects > 0) {
        auto const go = makeItem(makeSprite("Ir", 30, "GJ_button_01.png", .65f),
                                 [this, index] { this->jumpToRow(index); });
        go->setPosition({374.f, y});
        m_rowMenu->addChild(go);
    }
}

} // namespace tf

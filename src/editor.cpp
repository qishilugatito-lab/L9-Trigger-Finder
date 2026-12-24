#include "editor.hpp"

#include <algorithm>

using namespace geode::prelude;

namespace tf {
namespace {

void addColor(std::vector<int>& out, GJSpriteColor* color) {
    if (!color) return;
    int const channel = color->m_colorID > 0 ? color->m_colorID : color->m_defaultColorID;
    if (channel > 0) out.push_back(channel);
}

bool visibleInLayer(GameObject* object, int layer) {
    return object->m_editorLayer == layer ||
           (object->m_editorLayer2 != 0 && object->m_editorLayer2 == layer);
}

} // namespace

Scan scanLevel(LevelEditorLayer* layer) {
    std::vector<std::pair<GameObject*, Object>> found;
    for (auto object : CCArrayExt<GameObject*>(layer->m_objects)) {
        if (!object) continue;
        Object record;
        record.objectID = object->m_objectID;
        if (object->m_groups) {
            for (int i = 0; i < object->m_groupCount; ++i)
                record.groups.push_back((*object->m_groups)[i]);
        }
        bool const trigger = object->m_isTrigger;
        // Las IDs se leen del mismo texto que el juego guarda en el nivel.
        if (trigger || isKnownObject(record.objectID)) {
            std::string const save = object->getSaveString(layer);
            record.refs = extractRefs(record.objectID, parseProps(save), trigger);
        }
        if (!trigger) {
            addColor(record.colors, object->m_baseColor);
            if (object->m_colorSprite) addColor(record.colors, object->m_detailColor);
        }
        if (record.groups.empty() && record.colors.empty() && record.refs.empty()) continue;
        found.emplace_back(object, std::move(record));
    }
    // De izquierda a derecha, como se recorre el nivel.
    std::stable_sort(found.begin(), found.end(), [](auto const& a, auto const& b) {
        return a.first->getPositionX() < b.first->getPositionX();
    });

    Scan scan;
    std::vector<Object> records;
    records.reserve(found.size());
    scan.objects.reserve(found.size());
    for (auto& [object, record] : found) {
        scan.objects.emplace_back(object);
        records.push_back(std::move(record));
    }
    scan.index.build(std::move(records));
    return scan;
}

std::size_t focusObjects(EditorUI* ui, std::vector<Ref<GameObject>> const& objects) {
    auto const layer = ui->m_editorLayer;
    auto const selection = CCArray::create();
    for (auto const& object : objects) {
        // Puede haberse borrado mientras el panel estaba abierto.
        if (layer->m_objects->containsObject(object.data())) selection->addObject(object.data());
    }
    if (selection->count() == 0) return 0;

    int const current = layer->m_currentLayer;
    if (current >= 0) {
        for (auto object : CCArrayExt<GameObject*>(selection)) {
            if (visibleInLayer(object, current)) continue;
            layer->m_currentLayer = -1;
            if (ui->m_currentLayerLabel) ui->m_currentLayerLabel->setString("All");
            break;
        }
    }

    auto const first = static_cast<GameObject*>(selection->objectAtIndex(0));
    ui->deselectAll();
    if (selection->count() == 1) ui->selectObject(first, true);
    else ui->selectObjects(selection, true);

    // Un poco por encima del centro: la barra del editor tapa la parte baja.
    auto const win = CCDirector::get()->getWinSize();
    auto const world = layer->m_objectLayer->convertToWorldSpace(first->getPosition());
    ui->moveGamelayer({win.width * .5f - world.x, win.height * .6f - world.y});
    ui->updateButtons();
    ui->updateObjectInfoLabel();
    ui->updateSlider();
    return selection->count();
}

} // namespace tf

// L9 Trigger Finder: boton y atajo del editor.
#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/SimpleAxisLayout.hpp>

#include "popup.hpp"

using namespace geode::prelude;

class $modify(TFEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto sprite = CCSprite::createWithSpriteFrameName("gj_findBtn_001.png");
        auto const size = sprite->getContentSize();
        sprite->setScale(24.f / std::max(size.width, size.height));
        auto button = CCMenuItemExt::createSpriteExtra(
            sprite, [this](CCMenuItemSpriteExtra*) { tf::openFinder(this); });
        button->setID("open-button"_spr);

        if (auto menu = this->getChildByID("undo-menu")) {
            // Hueco corto y boton pequeno: con 30 pt y el hueco normal pisaba el mando de la barra de posicion.
            if (typeinfo_cast<SimpleAxisLayout*>(menu->getLayout()))
                menu->addChild(AxisGap::create(3.f));
            else button->setLayoutOptions(AxisLayoutOptions::create()->setPrevGap(3.f));
            menu->addChild(button);
            menu->updateLayout();
        }
        else {
            auto own = CCMenu::create();
            own->setID("open-menu"_spr);
            auto const win = CCDirector::get()->getWinSize();
            own->setPosition({60.f, win.height - 50.f});
            own->addChild(button);
            this->addChild(own, 10);
        }
        return true;
    }
};

$execute {
    listenForKeybindSettingPresses("open-finder", [](Keybind const&, bool down, bool repeat, double) {
        if (!down || repeat) return;
        auto const layer = LevelEditorLayer::get();
        if (!layer || !layer->m_editorUI || layer->m_playbackMode == PlaybackMode::Playing) return;
        auto const scene = CCDirector::get()->getRunningScene();
        if (layer->getChildByType<EditorPauseLayer>(0) || scene->getChildByType<EditorPauseLayer>(0))
            return;
        tf::openFinder(layer->m_editorUI);
    });
}

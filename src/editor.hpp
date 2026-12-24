// Puente entre el editor real y el modelo de core.hpp.
#pragma once
#include <Geode/Geode.hpp>

#include "core.hpp"

namespace tf {

struct Scan {
    Index index;
    std::vector<geode::Ref<GameObject>> objects; // mismo orden que en el indice
};

// Solo lee el nivel: no modifica ningun objeto.
Scan scanLevel(LevelEditorLayer* layer);

// Selecciona y centra los objetos que sigan en el nivel. Devuelve cuantos.
std::size_t focusObjects(EditorUI* ui, std::vector<geode::Ref<GameObject>> const& objects);

} // namespace tf

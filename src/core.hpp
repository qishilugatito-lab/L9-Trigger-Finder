// Modelo puro (sin Geode ni GD): interpreta las propiedades guardadas de cada objeto
// y responde "que triggers usan la ID X". Se prueba fuera del juego en tests/core_tests.cpp.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace tf {

enum class IdType : std::uint8_t {
    Group, Color, Item, Timer, Block, Control, Effect, Gradient, Force,
    EnterChannel, SongChannel, SfxGroup, SfxUnique, Count
};

enum class Role : std::uint8_t {
    Target, Center, Destination, Follow, CopyColor, TintColor, ItemA, ItemB,
    ItemTarget, Counter, BlockA, BlockB, OnTrue, OnFalse, Choice, Sequence,
    RemapFrom, RemapTo, Aim, Limit, Position, Respawn, PreSpawn, Particle,
    Parent, Keyframes, Spawn, SpeedRef, RangeRef, DirRef, Vertex, Proximity,
    Shows, Collects, ColorRef, Has, Defines, Unknown, Count
};

enum class Category : std::uint8_t { All, Activate, Move, Visual, Logic, Camera, Audio, Object, Count };

enum class Usage : std::uint8_t { All, WithTriggers, WithoutTriggers, WithoutObjects, Count };

struct IdRef {
    IdType type;
    int id;
    Role role;
    bool operator==(IdRef const&) const = default;
};

struct Object {
    int objectID = 0;
    std::vector<int> groups;
    std::vector<int> colors;
    std::vector<IdRef> refs;
};

char const* typeName(IdType);
char const* roleName(Role);
char const* categoryName(Category);
char const* usageName(Usage);
// "Tiene la ID" (bloque de colision, control ID propio...), no "actua sobre ella".
bool isMemberRole(Role);
bool supportsWithoutObjects(IdType);
bool isKnownObject(int objectID);
std::string objectName(int objectID);
Category categoryOf(int objectID);
std::string idLabel(IdType, int id);

using Props = std::unordered_map<int, std::string_view>;
// Las vistas apuntan dentro de `save`.
Props parseProps(std::string_view save);
std::vector<IdRef> extractRefs(int objectID, Props const& props, bool isTrigger);

struct IdQuery {
    std::vector<std::pair<int, int>> ranges; // vacio = cualquier ID
    static std::optional<IdQuery> parse(std::string_view text);
    bool matches(int id) const;
};

struct Hit {
    std::size_t object;
    int id;
    std::vector<Role> roles;
};

struct IdInfo {
    int id;
    int triggers; // objetos que actuan sobre la ID
    int objects;  // objetos que la tienen (grupo, color, bloque...)
};

class Index {
public:
    void build(std::vector<Object> objects);
    std::vector<Hit> find(IdType, IdQuery const&, Category) const;
    std::vector<IdInfo> ids(IdType, IdQuery const&, Usage) const;
    IdInfo info(IdType, int id) const;
    // Objetos que "tienen" la ID (miembros del grupo, bloques de colision...).
    std::vector<std::size_t> members(IdType, int id) const;
    Object const& object(std::size_t i) const { return m_objects[i]; }

private:
    struct Entry {
        std::vector<std::pair<std::size_t, Role>> refs; // en orden de objeto
        int members = 0;
    };
    static IdInfo summarize(int id, Entry const&);

    std::vector<Object> m_objects;
    std::array<std::map<int, Entry>, static_cast<std::size_t>(IdType::Count)> m_data;
};

} // namespace tf

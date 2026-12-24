// Reglas por ID de objeto. Fuente de las claves: UHDanke/gmdkit (remapping + models),
// comprobadas en GD 2.2091 con el banco de pruebas de src/qa.cpp.
#include "core.hpp"

#include <algorithm>
#include <charconv>

namespace tf {
namespace {

struct Info {
    int id;
    char const* name;
    Category category;
};

// 'using enum' chocaria con el struct Object: alias explicitos.
constexpr auto Activate = Category::Activate, Move = Category::Move, Visual = Category::Visual,
               Camera = Category::Camera, Logic = Category::Logic, Audio = Category::Audio,
               Plain = Category::Object;

constexpr Info kObjects[] = {
    // Activan
    {1268, "Spawn", Activate}, {1595, "Touch", Activate}, {1611, "Count", Activate},
    {1811, "Instant Count", Activate}, {1812, "On Death", Activate}, {1815, "Collision", Activate},
    {3609, "Instant Collision", Activate}, {1912, "Random", Activate}, {2068, "Adv. Random", Activate},
    {3607, "Sequence", Activate}, {3604, "Event", Activate}, {3614, "Timer", Activate},
    {3615, "Time Event", Activate}, {3620, "Item Compare", Activate}, {1049, "Toggle", Activate},
    {1594, "Toggle Orb", Activate}, {3643, "Toggle Block", Activate}, {3640, "State Block", Activate},
    {3600, "End", Activate}, {2063, "Checkpoint", Activate},
    // Mueven
    {901, "Move", Move}, {1346, "Rotate", Move}, {2067, "Scale", Move}, {1347, "Follow", Move},
    {1814, "Follow Player Y", Move}, {3016, "Adv. Follow", Move}, {3660, "Edit Adv. Follow", Move},
    {3661, "Re-Target Follow", Move}, {3033, "Keyframe Anim", Move}, {3032, "Keyframe", Move},
    {3006, "Area Move", Move}, {3007, "Area Rotate", Move}, {3008, "Area Scale", Move},
    {3011, "Edit Area Move", Move}, {3012, "Edit Area Rotate", Move}, {3013, "Edit Area Scale", Move},
    {3017, "Enter Move", Move}, {3018, "Enter Rotate", Move}, {3019, "Enter Scale", Move},
    {3022, "Teleport", Move},
    // Visuales
    {899, "Color", Visual}, {29, "BG Color", Visual}, {30, "G1 Color", Visual}, {105, "Obj Color", Visual},
    {744, "3DL Color", Visual}, {900, "G2 Color", Visual}, {915, "Line Color", Visual},
    {221, "Col 1", Visual}, {717, "Col 2", Visual}, {718, "Col 3", Visual}, {743, "Col 4", Visual},
    {1006, "Pulse", Visual}, {1007, "Alpha", Visual}, {1585, "Animate", Visual}, {2903, "Gradient", Visual},
    {3009, "Area Fade", Visual}, {3010, "Area Tint", Visual}, {3014, "Edit Area Fade", Visual},
    {3015, "Edit Area Tint", Visual}, {3024, "Area Stop", Visual}, {3020, "Enter Fade", Visual},
    {3021, "Enter Tint", Visual}, {3023, "Enter Stop", Visual},
    {22, "Enter Effect", Visual}, {23, "Enter Effect", Visual}, {24, "Enter Effect", Visual},
    {25, "Enter Effect", Visual}, {26, "Enter Effect", Visual}, {27, "Enter Effect", Visual},
    {28, "Enter Effect", Visual}, {55, "Enter Effect", Visual}, {56, "Enter Effect", Visual},
    {57, "Enter Effect", Visual}, {58, "Enter Effect", Visual}, {59, "Enter Effect", Visual},
    {1915, "Enter Effect", Visual},
    {2904, "Shader", Visual}, {2905, "Shockwave", Visual}, {2907, "Shock Line", Visual},
    {2909, "Glitch", Visual}, {2910, "Chromatic", Visual}, {2911, "Chromatic Glitch", Visual},
    {2912, "Pixelate", Visual}, {2913, "Lens Circle", Visual}, {2914, "Radial Blur", Visual},
    {2915, "Motion Blur", Visual}, {2916, "Bulge", Visual}, {2917, "Pinch", Visual},
    {2919, "Grayscale", Visual}, {2920, "Sepia", Visual}, {2921, "Invert Color", Visual},
    {2922, "Hue Shift", Visual}, {2923, "Edit Color", Visual}, {2924, "Split Screen", Visual},
    {3608, "Spawn Particle", Visual}, {1520, "Shake", Visual}, {3029, "BG Change", Visual},
    {3030, "G Change", Visual}, {3031, "MG Change", Visual}, {2999, "MG Config", Visual},
    {1612, "Hide Player", Visual}, {1613, "Show Player", Visual}, {32, "Trail On", Visual},
    {33, "Trail Off", Visual}, {1818, "BG Effect On", Visual}, {1819, "BG Effect Off", Visual},
    // Camara
    {1914, "Static Camera", Camera}, {2062, "Camera Edge", Camera}, {1913, "Camera Zoom", Camera},
    {1916, "Camera Offset", Camera}, {2015, "Camera Rotate", Camera}, {2925, "Camera Mode", Camera},
    {2901, "Gameplay Offset", Camera},
    // Logica
    {1616, "Stop", Logic}, {3618, "Reset", Logic}, {3619, "Item Edit", Logic},
    {3641, "Persistent Item", Logic}, {3617, "Time Control", Logic}, {1817, "Pickup", Logic},
    {3662, "Link Visible", Logic}, {3613, "UI", Logic}, {1931, "End Wall", Logic},
    {3663, "Progress", Logic}, {2900, "Rotate Gameplay", Logic}, {1917, "Reverse", Logic},
    {1935, "Time Warp", Logic}, {2066, "Gravity", Logic}, {2899, "Options", Logic},
    {1932, "Player Control", Logic}, {3606, "BG Speed", Logic}, {3612, "MG Speed", Logic},
    // Audio
    {1934, "Song", Audio}, {3605, "Edit Song", Audio}, {3602, "SFX", Audio}, {3603, "Edit SFX", Audio},
    {3642, "BPM", Audio},
    // Objetos que no son triggers
    {1816, "Collision Block", Plain}, {1615, "Counter", Plain}, {2069, "Force Block", Plain},
    {3645, "Force Circle", Plain}, {2902, "Teleport Portal", Plain}, {3027, "Teleport Orb", Plain},
    {1275, "Key", Plain}, {1329, "User Coin", Plain}, {1587, "Pickup", Plain},
    {1589, "Pickup", Plain}, {1598, "Pickup", Plain}, {1614, "Small Coin", Plain},
    {3601, "Pickup", Plain},
};

constexpr Info kCollectible{4401, "Collectible", Plain};

bool isPixelCollectible(int id) { return id >= 4401 && id <= 4539; }

Info const* infoOf(int id) {
    static auto const map = [] {
        std::unordered_map<int, Info const*> out;
        for (auto const& item : kObjects) out.emplace(item.id, &item);
        return out;
    }();
    if (isPixelCollectible(id)) return &kCollectible;
    auto it = map.find(id);
    return it == map.end() ? nullptr : it->second;
}

bool toInt(std::string_view text, int& out) {
    auto const end = text.data() + text.size();
    auto const result = std::from_chars(text.data(), end, out);
    return result.ec == std::errc{} && result.ptr == end && !text.empty();
}

std::string_view trim(std::string_view s) {
    while (!s.empty() && s.front() == ' ') s.remove_prefix(1);
    while (!s.empty() && s.back() == ' ') s.remove_suffix(1);
    return s;
}

// Color de destino de los triggers de color antiguos (van fijados por el ID de objeto).
int legacyChannel(int objectID) {
    switch (objectID) {
        case 29: return 1000;
        case 30: return 1001;
        case 105: return 1004;
        case 744: return 1003;
        case 900: return 1009;
        case 915: return 1002;
        case 221: return 1;
        case 717: return 2;
        case 718: return 3;
        case 743: return 4;
        default: return 0;
    }
}

struct Extractor {
    Props const& props;
    std::vector<IdRef> out;

    int num(int key) const {
        auto it = props.find(key);
        if (it == props.end()) return 0;
        int value = 0;
        std::from_chars(it->second.data(), it->second.data() + it->second.size(), value);
        return value;
    }

    std::vector<int> list(int key) const {
        std::vector<int> values;
        auto it = props.find(key);
        if (it == props.end()) return values;
        std::string_view rest = it->second;
        while (!rest.empty()) {
            auto const dot = rest.find('.');
            int value = 0;
            auto const part = rest.substr(0, dot);
            std::from_chars(part.data(), part.data() + part.size(), value);
            values.push_back(value);
            if (dot == std::string_view::npos) break;
            rest.remove_prefix(dot + 1);
        }
        return values;
    }

    void add(IdType type, int id, Role role) { out.push_back({type, id, role}); }
    // 0 significa "sin ID" (grupos, colores, control...).
    void some(IdType type, int key, Role role) {
        if (int const value = num(key); value > 0) add(type, value, role);
    }
    // 0 es una ID valida (items, timers, bloques...).
    void any(IdType type, int key, Role role) { add(type, num(key), role); }
    void group(int key, Role role) { some(IdType::Group, key, role); }
    void color(int key, Role role) { some(IdType::Color, key, role); }
    bool targetsPlayer() const { return num(138) || num(200); }

    // Listas "id.peso.id.peso" (random avanzado, sequence).
    void weighted(int key, Role role) {
        auto const values = list(key);
        for (std::size_t i = 0; i < values.size(); i += 2)
            if (values[i] > 0) add(IdType::Group, values[i], role);
    }

    void collisionBlocks() {
        if (num(201)) return; // jugador contra jugador: no usa bloques
        if (!targetsPlayer()) any(IdType::Block, 80, Role::BlockA);
        any(IdType::Block, 95, Role::BlockB);
    }

    // Operando de Item Edit / Item Compare: el tipo decide si es item, timer u otra cosa.
    void operand(int idKey, int typeKey, Role role) {
        int const kind = num(typeKey);
        int const id = num(idKey);
        if (kind == 2) add(IdType::Timer, id, role);
        else if (kind == 1 || (kind == 0 && id > 0)) add(IdType::Item, id, role);
    }

    void run(int objectID, bool isTrigger) {
        using enum Role;
        some(IdType::Control, 534, Has);

        switch (objectID) {
            case 1268: {
                group(51, Target);
                auto const remap = list(442);
                for (std::size_t i = 0; i + 1 < remap.size(); i += 2) {
                    if (remap[i] > 0) add(IdType::Group, remap[i], RemapFrom);
                    if (remap[i + 1] > 0) add(IdType::Group, remap[i + 1], RemapTo);
                }
                break;
            }
            case 1595: case 1812: case 1049: case 1594: case 3643: case 1007: case 1585:
            case 3618: case 3662: case 1814: case 2062: case 1931: case 2902: case 3022:
            case 3027: case 3604:
                group(51, Target);
                break;
            case 1611: case 1811:
                group(51, Target);
                any(IdType::Item, 80, Counter);
                break;
            case 1817: any(IdType::Item, 80, ItemTarget); break;
            case 1815:
                group(51, Target);
                collisionBlocks();
                break;
            case 3609:
                group(51, OnTrue);
                group(71, OnFalse);
                collisionBlocks();
                break;
            case 1816: any(IdType::Block, 80, Defines); break;
            case 1912:
                group(51, Choice);
                group(71, Choice);
                break;
            case 2068: weighted(152, Choice); break;
            case 3607: weighted(435, Sequence); break;
            case 3614: case 3615:
                group(51, Target);
                any(IdType::Timer, 80, ItemTarget);
                break;
            case 3617: any(IdType::Timer, 80, Target); break;
            case 3620:
                group(51, OnTrue);
                group(71, OnFalse);
                operand(80, 476, ItemA);
                operand(95, 477, ItemB);
                break;
            case 3619: {
                int const kind = num(478);
                if (kind == 2) any(IdType::Timer, 51, ItemTarget);
                else if (kind < 2) any(IdType::Item, 51, ItemTarget);
                operand(80, 476, ItemA);
                operand(95, 477, ItemB);
                break;
            }
            case 3663:
                some(IdType::Item, 80, ItemTarget);
                some(IdType::Item, 95, ItemA);
                break;
            case 3641: any(num(494) ? IdType::Timer : IdType::Item, 80, Target); break;
            case 1615:
                if (num(390) == 0) any(num(466) ? IdType::Timer : IdType::Item, 80, Shows);
                break;
            case 3640:
                group(51, OnTrue);
                group(71, OnFalse);
                break;
            case 3600:
                group(51, Spawn);
                group(71, Position);
                break;
            case 2063:
                group(51, Spawn);
                group(71, Position);
                group(448, Respawn);
                group(604, PreSpawn);
                break;
            case 901:
                group(51, Target);
                // Destino y centro solo cuentan con "Use Target" o "Direction Mode".
                if (num(100) || num(394)) {
                    group(71, Destination);
                    group(395, Center);
                }
                break;
            case 1346:
                group(51, Target);
                group(71, Center);
                if (num(100) || num(394)) group(401, Aim);
                if (num(100))
                    for (int key = 516; key <= 519; ++key) group(key, Limit);
                break;
            case 2067:
                group(51, Target);
                group(71, Center);
                break;
            case 1347:
                group(51, Target);
                group(71, Follow);
                break;
            case 3016:
                group(51, Target);
                group(71, Follow);
                group(560, SpeedRef);
                group(366, RangeRef);
                group(565, DirRef);
                break;
            case 3660: case 3661: case 1616:
                if (num(535)) some(IdType::Control, 51, Target);
                else group(51, Target);
                if (objectID == 3660) {
                    group(560, SpeedRef);
                    group(565, DirRef);
                }
                if (objectID == 3661) group(71, Follow);
                break;
            case 3033:
                group(51, Target);
                group(71, Parent);
                group(76, Keyframes);
                break;
            case 3032:
                group(51, Target);
                group(71, Spawn);
                break;
            case 3006: case 3007: case 3008: case 3009: case 3010:
                group(51, Target);
                if (!num(538)) group(71, Center);
                some(IdType::Effect, 225, Has);
                // Con HSV (278) el canal de tinte no se usa: el juego oculta el campo.
                if (objectID == 3010 && !num(278)) color(260, TintColor);
                break;
            case 3011: case 3012: case 3013: case 3014: case 3015:
                if (num(355)) some(IdType::Effect, 51, Target);
                else group(51, Target);
                break;
            case 3024: some(IdType::Effect, 51, Target); break;
            case 3017: case 3018: case 3019: case 3020: case 3021:
                some(IdType::Effect, 225, Has);
                any(IdType::EnterChannel, 344, Target);
                if (objectID == 3021 && !num(278)) color(260, TintColor);
                break;
            case 3023:
                some(IdType::Effect, 225, Target);
                any(IdType::EnterChannel, 344, Target);
                break;
            case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 55:
            case 56: case 57: case 58: case 59: case 1915:
                any(IdType::EnterChannel, 344, Target);
                break;
            case 899:
                // El canal 1 es el valor por defecto y puede no guardarse.
                add(IdType::Color, num(23) > 0 ? num(23) : 1, Target);
                color(50, CopyColor);
                break;
            case 29: case 30: case 105: case 744: case 900: case 915: case 221:
            case 717: case 718: case 743:
                add(IdType::Color, num(23) > 0 ? num(23) : legacyChannel(objectID), Target);
                color(50, CopyColor);
                break;
            case 1006:
                if (num(52) == 1) group(51, Target);
                else color(51, Target);
                color(50, CopyColor);
                break;
            case 2903:
                for (int key = 203; key <= 206; ++key) group(key, Vertex);
                if (!num(508)) any(IdType::Gradient, 209, Target);
                break;
            case 2905: case 2907: case 2916: case 2917:
                if (!targetsPlayer()) group(51, Center);
                break;
            case 2913: case 2914:
                if (!targetsPlayer()) group(51, Center);
                color(71, ColorRef);
                break;
            case 2915:
                if (!targetsPlayer() && !num(201)) group(51, Center);
                color(71, ColorRef);
                break;
            case 2919:
                if (num(190)) color(51, TintColor);
                break;
            case 3608:
                group(51, Particle);
                group(71, Position);
                break;
            case 1914: group(71, Target); break; // Static Camera guarda el grupo en 71
            case 3613:
                group(51, Target);
                group(71, Position);
                break;
            case 1934: any(IdType::SongChannel, 432, Target); break;
            case 3605:
                any(IdType::SongChannel, 432, Target);
                group(51, Proximity);
                group(71, Proximity);
                break;
            case 3602:
                group(51, Proximity);
                group(71, Proximity);
                some(IdType::SfxGroup, 455, Has);
                some(IdType::SfxUnique, 416, Has);
                break;
            case 3603:
                group(457, Target);
                group(51, Proximity);
                group(71, Proximity);
                some(IdType::SfxGroup, 455, Target);
                some(IdType::SfxUnique, 416, Target);
                break;
            case 2069: case 3645: any(IdType::Force, 530, Has); break;
            case 1275: case 1329: case 1587: case 1589: case 1598: case 1614: case 3601:
                collectible();
                break;
            default:
                if (isPixelCollectible(objectID)) collectible();
                // Trigger sin regla conocida: se muestra su grupo marcado con "?".
                else if (isTrigger && !infoOf(objectID)) group(51, Unknown);
                break;
        }
    }

    void collectible() {
        if (num(381)) any(IdType::Item, 80, Role::Collects);
        if (num(382)) group(51, Role::Target);
        group(440, Role::Particle);
    }
};

} // namespace

char const* typeName(IdType type) {
    static constexpr char const* names[] = {
        "Grupo", "Color", "Item", "Timer", "Bloque", "Control", "Efecto", "Gradiente",
        "Fuerza", "Canal enter", "Canal musica", "Grupo SFX", "SFX unico"};
    static_assert(std::size(names) == static_cast<std::size_t>(IdType::Count));
    return names[static_cast<std::size_t>(type)];
}

char const* roleName(Role role) {
    static constexpr char const* names[] = {
        "objetivo", "centro", "destino", "sigue a", "copia color", "tinte", "item A", "item B",
        "item destino", "cuenta", "bloque A", "bloque B", "si cumple", "si no", "opcion aleatoria",
        "secuencia", "remap origen", "remap destino", "apunta a", "limite", "posicion", "respawn",
        "pre-spawn", "particulas", "padre", "keyframes", "spawnea", "ref. velocidad", "ref. alcance",
        "ref. direccion", "vertice", "proximidad", "muestra", "recoge", "color de referencia",
        "tiene la ID", "es el bloque", "objetivo (?)"};
    static_assert(std::size(names) == static_cast<std::size_t>(Role::Count));
    return names[static_cast<std::size_t>(role)];
}

char const* categoryName(Category category) {
    static constexpr char const* names[] = {
        "Todos", "Activan", "Mueven", "Visuales", "Logica", "Camara", "Audio", "Objetos"};
    static_assert(std::size(names) == static_cast<std::size_t>(Category::Count));
    return names[static_cast<std::size_t>(category)];
}

char const* usageName(Usage usage) {
    static constexpr char const* names[] = {"Todas", "Con triggers", "Sin triggers", "Sin objetos"};
    static_assert(std::size(names) == static_cast<std::size_t>(Usage::Count));
    return names[static_cast<std::size_t>(usage)];
}

bool isMemberRole(Role role) { return role == Role::Has || role == Role::Defines; }

bool supportsWithoutObjects(IdType type) {
    switch (type) {
        case IdType::Group: case IdType::Color: case IdType::Block: case IdType::Control:
        case IdType::Effect: case IdType::SfxGroup: case IdType::SfxUnique:
            return true;
        default:
            return false;
    }
}

bool isKnownObject(int objectID) { return infoOf(objectID) != nullptr; }

std::string objectName(int objectID) {
    if (auto const info = infoOf(objectID)) return info->name;
    return "Objeto " + std::to_string(objectID);
}

Category categoryOf(int objectID) {
    auto const info = infoOf(objectID);
    return info ? info->category : Category::Logic;
}

std::string idLabel(IdType type, int id) {
    std::string out = std::string(typeName(type)) + " " + std::to_string(id);
    if (type != IdType::Color || id < 1000 || id > 1014) return out;
    static constexpr char const* special[] = {
        "BG", "G1", "Line", "3DL", "Obj", "P1", "P2", "LBG", "", "G2", "Negro", "Blanco",
        "Lighter", "MG", "MG2"};
    if (*special[id - 1000]) out += std::string(" (") + special[id - 1000] + ")";
    return out;
}

Props parseProps(std::string_view save) {
    Props out;
    while (!save.empty() && save.back() == ';') save.remove_suffix(1);
    std::size_t pos = 0;
    while (pos < save.size()) {
        auto const keyEnd = save.find(',', pos);
        if (keyEnd == std::string_view::npos) break;
        auto valueEnd = save.find(',', keyEnd + 1);
        if (valueEnd == std::string_view::npos) valueEnd = save.size();
        int key = 0;
        if (toInt(save.substr(pos, keyEnd - pos), key))
            out[key] = save.substr(keyEnd + 1, valueEnd - keyEnd - 1);
        pos = valueEnd + 1;
    }
    return out;
}

std::vector<IdRef> extractRefs(int objectID, Props const& props, bool isTrigger) {
    Extractor extractor{props, {}};
    extractor.run(objectID, isTrigger);
    return std::move(extractor.out);
}

std::optional<IdQuery> IdQuery::parse(std::string_view text) {
    IdQuery query;
    std::size_t pos = 0;
    while (pos < text.size()) {
        auto comma = text.find(',', pos);
        if (comma == std::string_view::npos) comma = text.size();
        auto const token = trim(text.substr(pos, comma - pos));
        pos = comma + 1;
        if (token.empty()) continue;

        auto const dash = token.find('-');
        int first = 0;
        if (!toInt(trim(token.substr(0, dash)), first)) return std::nullopt;
        int last = first;
        if (dash != std::string_view::npos) {
            auto const tail = trim(token.substr(dash + 1));
            // "5-" a medio escribir equivale a "5".
            if (!tail.empty() && !toInt(tail, last)) return std::nullopt;
        }
        if (first > last) std::swap(first, last);
        query.ranges.emplace_back(first, last);
    }
    return query;
}

bool IdQuery::matches(int id) const {
    if (ranges.empty()) return true;
    return std::any_of(ranges.begin(), ranges.end(), [id](auto const& range) {
        return id >= range.first && id <= range.second;
    });
}

void Index::build(std::vector<Object> objects) {
    m_objects = std::move(objects);
    for (auto& map : m_data) map.clear();

    for (std::size_t i = 0; i < m_objects.size(); ++i) {
        auto& object = m_objects[i];
        for (auto* list : {&object.groups, &object.colors}) {
            std::sort(list->begin(), list->end());
            list->erase(std::unique(list->begin(), list->end()), list->end());
        }
        for (int group : object.groups)
            ++m_data[static_cast<std::size_t>(IdType::Group)][group].members;
        for (int color : object.colors)
            ++m_data[static_cast<std::size_t>(IdType::Color)][color].members;
        for (auto const& ref : object.refs)
            m_data[static_cast<std::size_t>(ref.type)][ref.id].refs.emplace_back(i, ref.role);
    }
}

IdInfo Index::summarize(int id, Entry const& entry) {
    IdInfo info{id, 0, entry.members};
    std::size_t lastTrigger = static_cast<std::size_t>(-1);
    std::size_t lastMember = static_cast<std::size_t>(-1);
    for (auto const& [object, role] : entry.refs) {
        auto& last = isMemberRole(role) ? lastMember : lastTrigger;
        if (last == object) continue;
        last = object;
        ++(isMemberRole(role) ? info.objects : info.triggers);
    }
    return info;
}

std::vector<Hit> Index::find(IdType type, IdQuery const& query, Category category) const {
    std::vector<Hit> out;
    for (auto const& [id, entry] : m_data[static_cast<std::size_t>(type)]) {
        if (!query.matches(id)) continue;
        auto const first = out.size();
        for (auto const& [object, role] : entry.refs) {
            if (category != Category::All && categoryOf(m_objects[object].objectID) != category)
                continue;
            if (out.size() > first && out.back().object == object) {
                auto& roles = out.back().roles;
                if (std::find(roles.begin(), roles.end(), role) == roles.end()) roles.push_back(role);
            }
            else out.push_back({object, id, {role}});
        }
    }
    return out;
}

std::vector<IdInfo> Index::ids(IdType type, IdQuery const& query, Usage usage) const {
    std::vector<IdInfo> out;
    for (auto const& [id, entry] : m_data[static_cast<std::size_t>(type)]) {
        if (!query.matches(id)) continue;
        auto const info = summarize(id, entry);
        if (usage == Usage::WithTriggers && info.triggers == 0) continue;
        if (usage == Usage::WithoutTriggers && info.triggers != 0) continue;
        if (usage == Usage::WithoutObjects) {
            // Los canales especiales (BG, G1...) no pertenecen a objetos.
            bool const special = type == IdType::Color && id >= 1000;
            if (!supportsWithoutObjects(type) || special || info.triggers == 0 || info.objects != 0)
                continue;
        }
        out.push_back(info);
    }
    return out;
}

std::vector<std::size_t> Index::members(IdType type, int id) const {
    std::vector<std::size_t> out;
    if (type == IdType::Group || type == IdType::Color) {
        for (std::size_t i = 0; i < m_objects.size(); ++i) {
            auto const& list = type == IdType::Group ? m_objects[i].groups : m_objects[i].colors;
            if (std::binary_search(list.begin(), list.end(), id)) out.push_back(i);
        }
        return out;
    }
    auto const& map = m_data[static_cast<std::size_t>(type)];
    if (auto const it = map.find(id); it != map.end()) {
        for (auto const& [object, role] : it->second.refs)
            if (isMemberRole(role) && (out.empty() || out.back() != object)) out.push_back(object);
    }
    return out;
}

IdInfo Index::info(IdType type, int id) const {
    auto const& map = m_data[static_cast<std::size_t>(type)];
    auto const it = map.find(id);
    return it == map.end() ? IdInfo{id, 0, 0} : summarize(id, it->second);
}

} // namespace tf

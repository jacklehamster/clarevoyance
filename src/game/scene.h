// scene.h — the data-driven scene: entities, cameras, and events loaded from JSON.
//
// A Scene is the parsed, validated form of a level data file. It owns the
// string-name → numeric EntityId mapping (data files reference entities by name;
// the renderer wants integer ids) and produces the initial WorldState the
// renderer uploads. Events are held here and run by the EventSystem each step.
//
// This is the "script layer" seam: nothing here calls GL. It builds engine
// data structures (WorldState / Instance / Camera) from declarative data.
//
// A Scene is DATA: after loadScene() it is immutable. All runtime mutation
// (entity motion, flags, event fired markers, the sim clock) lives in the
// copyable SimState (sim.h), never in the Scene itself — required so the
// shim lookahead can fork the sim without touching the scene.
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "camera_rig.h"
#include "world_state.h"
#include "game_state.h"
#include "grammar.h"
#include "input.h"
#include "terrain.h"

namespace cv {

// Per-entity, game-side attributes that never touch the GPU Instance (which must
// stay a standard-layout block of floats). Parsed from the entity JSON; the
// EventSystem keeps a mutable working copy alongside the working instances.
// A patrol walks back and forth between two points forever. It is driven by
// the tick counter alone (leg length in whole ticks), so it replays exactly.
struct Patrol {
    bool enabled = false;
    Vec3 a = {0, 0, 0};         // start point (the entity's authored position)
    Vec3 b = {0, 0, 0};         // far point
    uint32_t legTicks = 1;      // ticks to walk one way
    uint32_t phaseTicks = 0;    // head start: this patrol runs that far ahead
};

struct EntityAttrs {
    bool  controlled = false;   // movement input applies to every controlled entity
    float speed      = 3.0f;    // world units / second when moving
    float radius     = 0.3f;    // collision circle around the entity's position
    bool  solid      = false;   // stands in the way of controlled entities
    // Opt-in: switch between the archetype's "walk" and "idle" clips as the
    // entity starts and stops, and mirror the sprite to face where it's going.
    bool  autoAnim   = false;
    Patrol patrol;
    // Label glyphs hang from pos + (0, labelDy, 0): the bottom edge of the
    // sprite, wherever its pivot is.
    float labelDy    = 0.0f;
    Vec3  faceDir    = {0, 0, 0};  // runtime: last horizontal direction of travel
};

// Attributes for an entity built in code (tests, tools) rather than loaded.
inline EntityAttrs makeAttrs(bool controlled, float speed) {
    EntityAttrs a;
    a.controlled = controlled;
    a.speed = speed;
    return a;
}

// --- Event data (trigger / condition / action rules) -------------------------
// Pure data parsed from the scene file; evaluated by the EventSystem.

struct Trigger {
    enum class Type { Start, Proximity, Input, Always };  // Always: whenever the condition holds
    enum class Edge { Pressed, Released, Held };   // input: which edge fires
    Type type = Type::Start;
    std::string entity;     // proximity: the moving entity (by data-file name)
    std::string target;     // proximity: the entity it approaches
    float radius = 1.0f;    // proximity: fire when distance <= radius

    std::string action;     // input: the abstract action name to watch
    Edge edge = Edge::Pressed;  // input: fire on pressed / released / held
};

// A condition is a small recursive tree: either a single comparison — a flag
// (flags[flag] <op> value; booleans are 0/1, missing flags read 0) or an item
// count (inventory[item] <op> value; items never picked up count 0) — or a
// composition of children: "all" (logical AND) / "any" (logical OR).
struct Condition {
    enum class Kind { None, Flag, Item, All, Any };  // None → always passes
    enum class Op   { Eq, Ne, Lt, Le, Gt, Ge };
    Kind kind = Kind::None;

    std::string flag;       // Flag: flag name. Item: item id
    double value = 1.0;     // comparison operand (JSON bools become 0/1)
    Op op = Op::Eq;         // comparison operator (default equality)

    std::vector<Condition> children;  // All / Any: sub-conditions
};

struct Action {
    enum class Type { Dialogue, SetFlag, AddFlag, SetAnim, SetMotion, Remove,
                      ToggleControlled, SetControlled,
                      Talk,    // open a conversation (id = dialogue id)
                      Toast,   // flash a short message on screen (id = the text)
                      Give };  // add `value` of item `flag` to the inventory (negative takes)
    Type type = Type::Dialogue;

    std::string id;         // dialogue: line id
    std::string flag;       // set_flag / add_flag: flag name
    double value = 1.0;     // set_flag / add_flag / set_controlled: value
                            // (JSON bools become 0/1; set_controlled: nonzero = true)

    std::string entity;     // set_anim / set_motion / remove / *_controlled: target
    std::string clip;       // set_anim: named clip (resolved via the target's
                            // archetype at runtime; empty → use first/count/fps)
    int   first = 0;        // set_anim: first frame
    int   count = 1;        // set_anim: frame count
    float fps   = 0.0f;     // set_anim: frames per second

    Vec3  vel   = {0, 0, 0}; // set_motion: new velocity
    Vec3  accel = {0, 0, 0}; // set_motion: new acceleration
};

struct Event {
    Trigger trigger;
    Condition condition;
    std::vector<Action> actions;
    bool once = true;       // fire at most once (fired markers live in SimState)
};

// --- Conversations -------------------------------------------------------------
// A dialogue is a flat LIST of lines, read top to bottom. Each line may carry a
// filter ("if"): a line whose filter fails is simply skipped. A line may offer
// choices; picking one sets variables, and later lines filter on them. That is
// the whole trick — a conversation that branches like a tree, authored as a
// straight list. When the last line that passes has been read, the box closes.

// name → amount pairs: flags to set, or items to give/take.
using Amounts = std::vector<std::pair<std::string, double>>;

struct DialogueChoice {
    std::string text;
    Amounts set;            // flags set when this choice is picked
};

struct DialogueLine {
    Condition condition;    // "if": show this line only when it passes
    std::string speaker;    // archetype whose face and name appear; "" = narration
    std::string text;
    std::vector<DialogueChoice> choices;   // empty = a plain line
    Amounts set;            // flags set when the line comes up
    Amounts give;           // items handed to the player when the line comes up
    Amounts take;           // items taken from the player
    bool end = false;       // close the conversation after this line
};

struct Dialogue {
    std::vector<DialogueLine> lines;
};

// Who is talking: the face in the badge and the name on the plate. Built from
// an archetype (its sheet, tint, and "chat" clip — or "idle" — as the portrait).
struct Speaker {
    std::string name;
    int   sheet = 0;
    int   first = 0;
    int   count = 1;
    float fps   = 0.0f;
    Vec4  tint  = {1, 1, 1, 1};
};

// What walking up to an entity does. Scene entities get theirs at load; the
// game adds more for what it spawns (SimState::interact holds them all).
struct Interactable {
    std::string talk;       // dialogue id opened by the interact action ("" = none);
                            // "gen:<role>" asks the game to write the dialogue
    std::string item;       // item id picked up on touch ("" = none)
    int count = 1;          // how many of `item` this pickup is worth
    std::string name;       // display name (the hint: "Talk to <name>")
    uint64_t key = 0;       // generated things: picking it up is remembered by key
    std::string role;       // generated people: elder, merchant, villager, hermit
    bool hasLook = false;   // generated people: their own face for the badge
    Speaker look;
};

// The screen overlay's look: which sheets carry the window pieces and the font.
struct UiStyle {
    bool enabled = false;
    int  sheet = 0;         // art/ui.png (see scripts/gen_ui.py for the cells)
    int  fontSheet = 0;     // art/font.png
    bool inventory = true;  // the item list window (the game draws its own HUD)
};

// --- Archetypes and named animation clips ------------------------------------
// An archetype is a named entity template: its JSON fields (scale, billboard,
// sheet, speed, ...) apply as defaults to every entity that references it, and
// its "clips" map names animation ranges so data says "walk", not frame numbers.

struct Clip {
    int   first = 0;    // first frame index in the sheet
    int   count = 1;    // frame count
    float fps   = 0.0f; // frames per second (0 = static frame)
};

struct Archetype {
    std::unordered_map<std::string, Clip> clips;  // clip name → frame range
};

// Sprite-sheet description pulled from the scene file. Each sheet is loaded
// into the renderer via Renderer::loadSheet after init; an entity's optional
// "sheet" field indexes into this list (default 0).
struct SheetInfo {
    std::string path = "art/penguin.png";
    int cols = 16;
    int rows = 1;
    // A sheet drawn by code at startup instead of read from a file
    // (sprites.h): "people", "creatures" or "props". Empty = use `path`.
    std::string generate;
    uint32_t seed = 1;
};

// Optional scene-level config: when present, the `dialogue` action (see
// Action::Type::Dialogue) ALSO spawns the dialogue id's text at this position
// for DIALOGUE_TEXT_TICKS ticks (see events.h), in addition to the CV_DIALOGUE
// printf it always emits. Purely additive — scenes without this block behave
// exactly as before (printf only).
struct DialogueTextConfig {
    bool  enabled  = false;
    Vec3  pos      = {0, 0, 0};
    Vec2  charSize = {0.5f, 0.5f};
    int   sheet    = 0;
    Vec4  tint     = {1, 1, 1, 1};
};

// How entity labels ("label": "ENEMY") are drawn: small billboarded glyphs
// centred under the sprite's feet. One style per scene.
struct LabelStyle {
    int   sheet   = 0;       // font sheet index
    float height  = 0.16f;   // glyph quad size (square), world units
    float advance = 0.09f;   // distance between glyph centres
    float drop    = 0.05f;   // gap between the feet and the top of the label
};

struct Scene {
    std::vector<SheetInfo> sheets;           // at least one (defaulted if absent)
    WorldState initialState;                 // entities + cameras, ready to upload
    std::vector<Event> events;               // trigger/condition/action rules
    std::unordered_map<std::string, EntityId> nameToId;  // data-file name → id
    Bindings bindings;                       // key name → abstract action ("controls")
    std::unordered_map<EntityId, EntityAttrs> attrs;  // per-entity game-side attributes

    std::unordered_map<std::string, Archetype> archetypes;   // name → template
    std::unordered_map<EntityId, std::string>  archetypeOf;  // entity → archetype name

    // Text entities (JSON "text" field) expand to one Instance per glyph
    // (src/game/text.h, makeText). This maps the entity's first (name-bound)
    // glyph id to its last glyph id (inclusive), so the `remove` action can
    // despawn every glyph of a text entity as one unit. Absent for entities
    // that aren't text (or text entities with empty content).
    std::unordered_map<EntityId, EntityId> textRangeEnd;

    // Optional scene-level "dialogueText" config (see DialogueTextConfig).
    DialogueTextConfig dialogueText;

    // Entity labels: the glyph instances that follow each labelled entity.
    // They copy their owner's motion whenever it changes (sim.cpp, emitEntity).
    LabelStyle labelStyle;
    std::unordered_map<EntityId, std::vector<EntityId>> labels;

    // Entities with special per-tick handling, in ascending id order so the
    // sim visits them in the same order on every platform.
    std::vector<EntityId> patrolIds;
    std::vector<EntityId> solidIds;

    // Conversations, items and the screen overlay (see dialogue.h).
    UiStyle ui;
    std::unordered_map<std::string, Dialogue> dialogues;     // id → lines
    std::unordered_map<std::string, Speaker>  speakers;      // archetype → face + name
    std::unordered_map<std::string, std::string> itemNames;  // item id → display name
    std::unordered_map<EntityId, Interactable> interactables;
    std::vector<EntityId> talkIds;     // entities with a dialogue, ascending
    std::vector<EntityId> pickupIds;   // entities that are picked up, ascending

    // Display name of an item (its id when the scene doesn't name it).
    const std::string& itemName(const std::string& id) const {
        auto it = itemNames.find(id);
        return it == itemNames.end() ? id : it->second;
    }

    // The RPG (game.h): tuning, and the grammar its people speak with.
    GameConfig game;
    Grammar grammar;

    // Optional world: tile terrain (authored map + procedural wilds) and the
    // follow-camera rig. `rigFollow` is the entity the rig keeps on screen.
    Terrain   terrain;
    RigConfig rig;
    EntityId  rigFollow = 0;

    // Resolve a data-file entity name to its numeric id. Returns 0 if unknown
    // (0 is never assigned to a real entity — ids start at 1).
    EntityId idOf(const std::string& name) const {
        auto it = nameToId.find(name);
        return it == nameToId.end() ? 0 : it->second;
    }

    // Resolve a named clip through an entity's archetype. Returns nullptr when
    // the entity has no archetype or the archetype lacks that clip. (loadScene
    // validates clip references in data, so this is for runtime lookups.)
    const Clip* clipOf(EntityId id, const std::string& clip) const {
        auto an = archetypeOf.find(id);
        if (an == archetypeOf.end()) return nullptr;
        auto ar = archetypes.find(an->second);
        if (ar == archetypes.end()) return nullptr;
        auto cl = ar->second.clips.find(clip);
        return cl == ar->second.clips.end() ? nullptr : &cl->second;
    }
};

// Parse a scene JSON file. On failure returns false and fills `error`.
bool loadScene(const char* path, Scene& out, std::string& error);

} // namespace cv

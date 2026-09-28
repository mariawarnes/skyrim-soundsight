#pragma once
#include <cstdint>
namespace dsi {
enum class Category : std::uint8_t {
    Unknown, Speech, Creature, Dragon, Weapon, Bow, Spell, Shout, Trap,
    Fire, Footstep, Hoof, Cart, Door, Machinery, Water, Splash, Ignored,
    Undead, Daedra, Humanoid, Giant, Nature, Spirit, Construct, Count
};
constexpr const char* categoryName(Category category) {
    constexpr const char* names[]{"SOUND","SPEECH","CREATURE","DRAGON","WEAPON","BOW",
        "SPELL","SHOUT","TRAP","FIRE","FOOTSTEPS","HOOVES","CART","DOOR","MACHINERY","WATER","SPLASH","IGNORED",
        "UNDEAD","DAEDRA","HUMANOID","GIANT","NATURE","SPIRIT","CONSTRUCT"};
    return static_cast<unsigned>(category)<static_cast<unsigned>(Category::Count)?names[static_cast<unsigned>(category)]:"SOUND";
}
struct SoundKind {
    Category category=Category::Unknown;
    bool urgent=false;
};
constexpr bool hasIndicatorIcon(Category category) {
    return category>Category::Unknown&&category<Category::Count&&category!=Category::Ignored;
}
// Warning colour describes combat/action sounds regardless of actor allegiance.
constexpr SoundKind displayKind(SoundKind kind) {
    if(kind.category==Category::Weapon||kind.category==Category::Bow||kind.category==Category::Spell||
       kind.category==Category::Shout||kind.category==Category::Dragon) kind.urgent=true;
    return kind;
}
constexpr bool permitsNonDirectionalCue(Category category,bool dialogueOpen) {
    return category==Category::Dragon||(category==Category::Speech&&dialogueOpen);
}
}

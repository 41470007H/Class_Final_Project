#include "item.h"
#include "config.h"

void item_reset(ActiveEffect *effect)
{
    effect->type = EFFECT_NONE;
    effect->remaining = 0.0f;
    effect->duration = 0.0f;
}

void item_apply(ActiveEffect *effect, EffectType type, float duration)
{
    effect->type = type;
    effect->duration = duration;
    effect->remaining = duration;
}

void item_update(ActiveEffect *effect, float dt)
{
    if (effect->type == EFFECT_NONE)
        return;

    effect->remaining -= dt;
    if (effect->remaining <= 0.0f)
        item_reset(effect);
}

float item_speed_multiplier(const ActiveEffect *effect)
{
    switch (effect->type) {
    case EFFECT_SPEED_UP:   return SPEED_UP_MULTIPLIER;
    case EFFECT_SPEED_DOWN: return SPEED_DOWN_MULTIPLIER;
    default:                return 1.0f;
    }
}

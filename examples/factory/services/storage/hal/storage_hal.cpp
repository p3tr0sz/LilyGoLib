/**
 * @file  storage_hal.cpp
 * @brief The one object behind card_storage().
 */
#include "../shared_card.h"

CardStorage &card_storage()
{
    static SharedCard card(card_slot());
    return card;
}

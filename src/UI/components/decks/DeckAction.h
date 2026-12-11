/* DeckAction.h */
#pragma once

// Which button of a deck card/row was pressed this frame.
enum class DeckAction {
    None,
    Open,
    Edit,
    Export,
    Delete
};

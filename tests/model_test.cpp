#include <cassert>
#include "Model.hpp"

int main() {
    PlayerList pl;
    pl.count = 2; pl.slots[0].index = 3; pl.slots[1].index = 7;
    Menu m;
    assert(!m.handle(Input::Open, pl));
    assert(m.screen() == Screen::Self);
    assert(!m.handle(Input::Select, pl) && m.isOn(Action::Godmode));   // cursor 0 toggles
    m.handle(Input::Up, pl);                                           // wraps to last item
    assert(!m.handle(Input::Select, pl) && m.screen() == Screen::Players);
    assert(!m.handle(Input::Select, pl) && m.screen() == Screen::PlayerOptions);
    m.handle(Input::Down, pl);
    const auto ev = m.handle(Input::Select, pl);
    assert(ev && ev->action == Action::DropMoneyOnPlayer && ev->player == 3);
    assert(!plausibleWorldPos({NAN, 0, 0}) && plausibleWorldPos({1, 2, 3}));
    return 0;
}

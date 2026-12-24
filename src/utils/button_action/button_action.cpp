#include "utils/button_action/button_action.h"

namespace ButtonAction {

Direction getDirection(Button::Event event) {
  if (event == Button::Event::SINGLE) {
    return Direction::FORWARD;
  }
  if (event == Button::Event::DOUBLE) {
    return Direction::BACKWARD;
  }
  return Direction::NONE;
}

}  // namespace ButtonAction
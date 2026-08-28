#ifndef PAD_MESSAGE_H_
#define PAD_MESSAGE_H_

#include "CommonPublish.h"

namespace PublishData {

enum DrivingAction {
  NONE = 0,
  FOLLOW = 1,
  CHANGE_LEFT = 2,
  CHANGE_RIGHT = 3,
  PULL_OVER = 4,
  STOP = 5,
  RESUME_CRUISE = 6,
  OPEN_SPACE_CLEAN = 7
};

struct PadMessage {
  Header header ;

  // driving action
  DrivingAction action = DrivingAction::NONE;
};

} // PublishData

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::PadMessage & pad_message,
                const unsigned int version) {
    ar & pad_message.header;
    ar & pad_message.action;
}

}
}

#endif // PAD_MESSAGE_H_
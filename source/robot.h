#ifndef ROBOT_H
#define ROBOT_H

#include "line_follower.h"

bool robot_init(void);
void robot_drive(Drive drive);
uint8_t robot_sensors(void);
uint8_t robot_switches(void);

#endif

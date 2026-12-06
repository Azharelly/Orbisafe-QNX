#pragma once
#include "controller.hpp"

const char* stateName(State s);
const char* causeName(Cause c);

bool initSlog2();
void logSlog2(const Transition& t);
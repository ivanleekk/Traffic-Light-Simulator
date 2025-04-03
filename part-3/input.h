#ifndef INPUT_H
#define INPUT_H

#include "arrivals.h"

// the time in seconds it takes for a car to cross the intersection
#define CROSS_TIME 5

// the time in seconds the traffic lights and railway manager should be alive
#define END_TIME 40

// Assuming CROSS_TIME = 5
// Train 0: arrives t=8, duration 6. track_is_safe=false @ t=8. Signal on @ t=13, off @ t=19. track_is_safe=true @ t=19.
// Train 1: arrives t=21, duration 5. track_is_safe=false @ t=21. Signal on @ t=26, off @ t=31. track_is_safe=true @ t=31.

// the array of car arrivals for the intersection
const Car_Arrival input_car_arrivals[] = {
  // Just before Train 0 effect (t=8)
  {0, SOUTH, STRAIGHT, 6}, // Crosses railway, should pass before t=8/13
  {1, EAST,  LEFT,     7}, // Crosses railway, should pass before t=8/13

  // During Train 0 (t=8 to t=19)
  {2, WEST,  STRAIGHT, 9},  // Safe path
  {3, SOUTH, LEFT,     10}, // Crosses railway, MUST wait until t=19
  {4, EAST,  RIGHT,    14}, // Safe path

  // Between trains (t=19 to t=21) - short window!
  {5, WEST,  LEFT,     19}, // Crosses railway, should be allowed *just* as track becomes safe
  {6, SOUTH, UTURN,    20}, // Safe path (Corrected), allowed if intersection clear

  // During Train 1 (t=21 to t=31)
  {7, EAST,  STRAIGHT, 21}, // Safe path
  {8, SOUTH, STRAIGHT, 22}, // Crosses railway, MUST wait until t=31
  {9, WEST,  RIGHT,    27}, // Safe path

  // After Train 1 (t=31 onwards)
  {10, EAST,  LEFT,     31}  // Crosses railway, should be allowed now
};

// the array of train arrivals for the intersection
const Train_Arrival input_train_arrivals[] = {
  {0, 6, 8},  // Train 0: duration 6, arrives at time 8
  {1, 5, 21} // Train 1: duration 5, arrives at time 21
};
#endif

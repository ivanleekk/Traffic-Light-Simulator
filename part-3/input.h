#ifndef INPUT_H
#define INPUT_H

#include "arrivals.h"

// the time in seconds it takes for a car to cross the intersection
#define CROSS_TIME 5

// the time in seconds the traffic lights and railway manager should be alive
#define END_TIME 40

// Assuming CROSS_TIME = 5
// Train 0 arrives at t=10, duration 8. track_is_safe becomes false at t=10.
// Signal turns on at t = 10 + 5 = 15.
// Signal turns off at t = 15 + 8 = 23. track_is_safe becomes true at t=23.

// the array of car arrivals for the intersection
const Car_Arrival input_car_arrivals[] = {
  // Before train arrival effect (t=0)
  {0, SOUTH, RIGHT,    0},  // Safe path, should go quickly
  {1, EAST,  STRAIGHT, 1},  // Safe path


  // During train arrival window (track_is_safe=false from t=3 to t=16)
  {2, SOUTH, LEFT,     1},  // Crosses railway, arrives before track_is_safe=false but has to wait because of  car 1
  {3, WEST,  LEFT,     2},  // Crosses railway, arrives just before track_is_safe=false{4, EAST,  RIGHT,    10}, // Safe path, should proceed if intersection clear
  {4, EAST,  RIGHT,    3}, // Safe path, should proceed if intersection clear
  {5, WEST,  STRAIGHT, 4}, // Safe path
  {6, SOUTH, STRAIGHT, 5}, // Crosses railway, MUST wait until t=23
  {7, EAST,  LEFT,     6}, // Crosses railway, MUST wait until t=23
  {8, SOUTH, UTURN,    7}, // Safe path (Corrected), allowed if intersection clear
  {9, WEST,  RIGHT,    9}, // Safe path

  // After train has passed (t=16 onwards)
  {10, SOUTH, LEFT,    16}, // Crosses railway, should be allowed now
  {11, WEST,  LEFT,    17}  // Crosses railway, should be allowed now
};

// the array of train arrivals for the intersection
const Train_Arrival input_train_arrivals[] = {
  {0, 8, 3} // Train 0: duration 8, arrives at time 3
};
#endif

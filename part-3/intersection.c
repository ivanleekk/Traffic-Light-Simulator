/*
 * Operating Systems (2INC0) Practical Assignment
 * Threading
 *
 * Intersection Part 3
 *
 * STUDENT_NAME_1 (STUDENT_NR_1)
 * STUDENT_NAME_2 (STUDENT_NR_2)
 * STUDENT_NAME_3 (STUDENT_NR_3)
 */

#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "arrivals.h"
#include "input.h"
#include "intersection_time.h"

// TODO: Global variables: mutexes, conditions, data structures, etc...

/*
 * track_is_safe
 *
 * Boolean variable to ensure that the track is clear
 */
static bool track_is_safe = true;

/*
 * curr_car_arrivals[][][]
 *
 * A 3D array that stores the arrivals that have occurred
 * The first two indices determine the entry lane: first index is Side, second
 * index is Direction curr_arrivals[s][d] returns an array of all arrivals for
 * the entry lane on side s for direction d, ordered in the same order as they
 * arrived
 */
static Car_Arrival curr_car_arrivals[4][4][20];

/*
 * curr_train_arrivals[]
 *
 * A 2D array storing the arrivals for trains.
 */
static Train_Arrival curr_train_arrivals[20];

/*
 * car_sem[][]
 *
 * A 2D array that defines a semaphore for each entry lane, which are used to
 * signal the corresponding traffic light that a car has arrived. The two
 * indices determine the entry lane: first index is Side, second index is
 * Direction
 */
static sem_t car_sem[4][4];

/*
 * train_sem
 *
 * A semaphore used to signal railway manager that a train is coming.
 */
static sem_t train_sem;

/*
 * supply_cars()
 *
 * A function for supplying car arrivals to the intersection
 * This should be executed by a separate thread
 */
static void* supply_cars()
{
  int t = 0;
  int num_curr_arrivals[4][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};

  // for every arrival in the list
  for (int i = 0; i < sizeof(input_car_arrivals) / sizeof(Car_Arrival); i++)
  {
    // get the next arrival in the list
    Car_Arrival arrival = input_car_arrivals[i];
    // wait until this arrival is supposed to arrive
    sleep(arrival.time - t);
    t = arrival.time;
    // store the new arrival in curr_car_arrivals
    curr_car_arrivals[arrival.side][arrival.direction][num_curr_arrivals[arrival.side][arrival.direction]] = arrival;
    num_curr_arrivals[arrival.side][arrival.direction] += 1;
    // increment the semaphore for the traffic light that the arrival is for
    sem_post(&car_sem[arrival.side][arrival.direction]);
  }

  return (0);
}

/*
 * supply_trains()
 *
 * A function for supplying train arrivals. This should be executed by a
 * separate thread.
 */
static void* supply_trains()
{
  int t = 0;

  // for every arrival in the list
  for (int i = 0; i < sizeof(input_train_arrivals) / sizeof(Train_Arrival); i++) {
    
    // get the next arrival in the list
    Train_Arrival train = input_train_arrivals[i];
    // wait until this arrival is supposed to arrive
    sleep(train.time - t);
    t = train.time;
    // store the new arrival in curr_train_arrivals
    curr_train_arrivals[i] = train;
    // increment the semaphore for the railway manager
    sem_post(&train_sem);
  }
  
  return (0);
}

/*
 * manage_light(void* arg)
 *
 * A function that implements the behaviour of a traffic light
 */
static void* manage_light(void *arg)
{
  // TODO: Reuse and modify implementation from Part 2 to accomidate condition variable(s)

  return (0);
}

/*
 * manage_railway()
 *
 * A function implementing the behavior of the barriers
 */
static void* manage_railway()
{
  // TODO: 
  // while not all train arrivals have been handled, repeatedly:
  // - wait for an arrival using the train semaphore 
  // - update relevant conditions
  // - sleep for CROSS_TIME seconds (to let cars leave the intersection)
  // - turn the railway crossing signals on
  // - sleep for the train duration
  // - turn the railway crossing signals off
  // - update relevant conditions
  // - notify traffic lights that passage is allowed

  return (0);
}



int main(int argc, char *argv[]) {
    // create semaphores to wait/signal for arrivals
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            sem_init(&car_sem[i][j], 0, 0);
        }
    }
    // initalize train semaphore
    sem_init(&train_sem, 0, 0);

    // start the timer
    start_time();

    // TODO: create a thread per traffic light that executes manage_light

    // TODO: create a thread for manage_railway
    
    // TODO: create a thread that executes supply_cars()
    
    // TODO: create a thread that executes supply_trains()

    // TODO: wait for all threads to finish

    // destroy semaphores
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            sem_destroy(&car_sem[i][j]);
        }
    }
    sem_destroy(&train_sem);
}

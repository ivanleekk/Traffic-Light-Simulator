/*
 * Operating Systems (2INC0) Practical Assignment
 * Threading
 *
 * Intersection Part [REPLACE WITH PART NUMBER]
 * 
 * Batog Alexandru Genu (1931237)
 * Solomos Solomou (1951068)
 * STUDENT_NAME_3 (STUDENT_NR_3)
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>

#include "arrivals.h"
#include "intersection_time.h"
#include "input.h"

/* 
 * curr_car_arrivals[][][]
 *
 * A 3D array that stores the arrivals that have occurred
 * The first two indices determine the entry lane: first index is Side, second index is Direction
 * curr_car_arrivals[s][d] returns an array of all arrivals for the entry lane on side s for direction d,
 *   ordered in the same order as they arrived
 */
static Car_Arrival curr_car_arrivals[4][4][20];

/*
 * car_sem[][]
 *
 * A 2D array that defines a semaphore for each entry lane,
 *   which are used to signal the corresponding traffic light that a car has arrived
 * The two indices determine the entry lane: first index is Side, second index is Direction
 */
static sem_t car_sem[4][4];

// Mutex controlling the intersection
static pthread_mutex_t inter_mutex = PTHREAD_MUTEX_INITIALIZER;

static bool supply_completed = false;

// Struct to represent a traffic light
typedef struct {
  int side;
  int direction;
} TrafficLight;
static TrafficLight traffic_lights[4][4];

/*
 * supply_cars()
 *
 * A function for supplying arrivals to the intersection
 * This should be executed by a separate thread
 */
static void* supply_cars()
{
  int t = 0;
  int num_curr_car_arrivals[4][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};

  // for every arrival in the list
  for (int i = 0; i < sizeof(input_car_arrivals)/sizeof(Car_Arrival); i++)
  {
    // get the next arrival in the list
    Car_Arrival arrival = input_car_arrivals[i];
    // wait until this arrival is supposed to arrive
    sleep(arrival.time - t);
    t = arrival.time;
    // store the new arrival in curr_car_arrivals
    curr_car_arrivals[arrival.side][arrival.direction][num_curr_car_arrivals[arrival.side][arrival.direction]] = arrival;
    num_curr_car_arrivals[arrival.side][arrival.direction] += 1;
    // increment the semaphore for the traffic light that the arrival is for
    sem_post(&car_sem[arrival.side][arrival.direction]);
  }

  return(0);
}

static bool cars_handled() {
  if (!supply_completed) {
    return false;
  }

  bool cars_handled = supply_completed;
  for (int i = 0; i < 4; i++){
    for (int j = 0; j < 4; j++){
      int sVal;
      if (sem_getvalue(&car_sem[i][j], &sVal) == -1) {
        perror("Semaphore getvalue failed");
        exit(EXIT_FAILURE);
      }
      cars_handled = cars_handled && (sVal == 0);
    }
  }
  return cars_handled;
}

/*
 * manage_light(void* arg)
 *
 * A function that implements the behaviour of a traffic light, we expect the argument to be a TrafficLight struct
 */
static void* manage_light(void* arg)
{
  TrafficLight light = *(TrafficLight*)arg;
  int car_index = 0;
  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  ts.tv_sec += END_TIME;
  fprintf(stderr, "We entered a thread %d %d\n", light.side, light.direction);
  // while not all arrivals have been handled, repeatedly:
  while (!cars_handled()){
    //  - wait for an arrival using the semaphore for this traffic light
    if (sem_timedwait(&car_sem[light.side][light.direction],&ts) == -1){
      if(errno == ETIMEDOUT){
        return 0;
      }
      else {
        perror("Semaphore timedwait failed");
        exit(EXIT_FAILURE);
      }
    };


    //  - lock the right mutex(es)
    if (pthread_mutex_lock(&inter_mutex) != 0) {
      perror("Mutex lock failed");
      exit(EXIT_FAILURE);
    }
    //  - make the traffic light turn green

    printf("traffic light %d %d turns green at time %d for car %d\n",
    light.side, 
    light.direction, 
    get_time_passed(),
    curr_car_arrivals[light.side][light.direction][car_index].id);
    //  - sleep for CROSS_TIME seconds
    sleep(CROSS_TIME);
    //  - make the traffic light turn red
    printf("traffic light %d %d turns red at time %d\n",
    light.side,
    light.direction,
    get_time_passed());
    //  - unlock the right mutex(es)
    car_index++;

    if (pthread_mutex_unlock(&inter_mutex) != 0) {
      perror("Mutex unlock failed");
      exit(EXIT_FAILURE);
    }
  }

  return(0);
}

/*
* Initialise the thread that supplies cars and more that manage lights.
*/
static void init_threads_lights(pthread_t lights_threads[4][4], pthread_t* supply_cars_thread){
    // create one thread / traffic light that executes manage_light

  for (int side = 1; side < 4; side++){ // Avoid north as there are no traffic traffic lights there
    for (int direction = 0; direction <3; direction++){ //Avoid U-TURN as there is only one of them and we will treat it individually.
      TrafficLight light = {side, direction};

      traffic_lights[side][direction] = light;

      if(pthread_create(&lights_threads[side][direction], NULL, manage_light, &traffic_lights[side][direction])!=0){
        perror("Creation of thread failed.");
        exit(EXIT_FAILURE);
      }
    }
  }


  // Uturn thread
  TrafficLight uturn_light = {SOUTH, UTURN};
  if(pthread_create(&lights_threads[SOUTH][UTURN], NULL, manage_light, &uturn_light)!=0){ // Make sure the args are correct
    perror("Creation of uturn thread failed.");
    exit(EXIT_FAILURE);
  }


  // supply_cars thread
  if(pthread_create(supply_cars_thread, NULL, supply_cars, NULL)!=0){ // Make sure the args are correct
    perror("Creation of supply arrival thread failed.");
    exit(EXIT_FAILURE);
  }
}

/*
* Destroy the supply cars and manage traffic light threads.
*/
static void join_threads(pthread_t light_threads[4][4], pthread_t supply_cars_thread){
  // join thread that executes supply_cars
  if(pthread_join(supply_cars_thread, NULL) != 0){ 
    perror("Joining of supply arrival thread failed.");
    exit(EXIT_FAILURE);
  }

  supply_completed = true;
    // join thread per traffic light that executes manage_light
  for (int side = 1; side < 4; side++){ // Avoid north as there are no traffic traffic lights there
    for (int direction = 0; direction <3; direction++){ //Avoid U-TURN 
        if(pthread_join(light_threads[side][direction], NULL) != 0){
          perror("Joining of thread failed.");
          exit(EXIT_FAILURE);
        }
    }
  }
  // join thread for the uturn.
  if(pthread_join(light_threads[2][3], NULL) != 0){
    perror("Joining of uturn thread failed.");
    exit(EXIT_FAILURE);
  }

  // destroy intersection mutex
  if (pthread_mutex_destroy(&inter_mutex) != 0) {
    perror("Mutex destruction failed");
    exit(EXIT_FAILURE);
  }
}




int main(int argc, char * argv[])
{
  // create car_sem to wait/signal for arrivals
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      if (sem_init(&car_sem[i][j], 0, 0) == -1) {
        perror("Semaphore initialization failed\n");
        exit(EXIT_FAILURE);
      }
    }
  }
  pthread_t light_threads[4][4];
  // start the timer
  start_time();
  
  // Create threads for traffic light managing and supply arrivals.
  pthread_t supply_cars_thread;
  init_threads_lights(light_threads, &supply_cars_thread);

  // wait for all threads to finish
  join_threads(light_threads, supply_cars_thread);


  // destroy car_sem
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      if (sem_destroy(&car_sem[i][j]) == -1) {
       perror("Semaphore destruction failed");
       exit(EXIT_FAILURE);
      }
    }
  }
}

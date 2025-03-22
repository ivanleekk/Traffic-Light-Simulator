/*
 
Operating Systems (2INC0) Practical Assignment
Threading

Intersection Part [REPLACE WITH PART NUMBER]

Batog Alexandru Genu (1931237)
Solomos Solomou (1951068)
STUDENT_NAME_3 (STUDENT_NR_3)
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

// Struct to represent a traffic light
typedef struct {
  int side;
  int direction;
} TrafficLight;
static TrafficLight lights[4][4];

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

// Mutexes for collision avoidance
static pthread_mutex_t mutex_clique_A = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_clique_B = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_clique_C = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_clique_D = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_clique_E = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_clique_F = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_clique_G = PTHREAD_MUTEX_INITIALIZER;



static bool supply_complete = false;

pthread_mutex_t** get_mutexes(TrafficLight traffic_light, int* pSize) {
  // Returns an array containing pointers to mutexes that the traffic light must lock.
  if (traffic_light.side == SOUTH){
    if (traffic_light.direction == UTURN){
      *pSize = 1;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_C;
      return mutexes;
    } else if (traffic_light.direction == LEFT){
      *pSize = 2;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(2 * sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_B;
      mutexes[1] = &mutex_clique_F;
      return mutexes;
    } else if (traffic_light.direction == STRAIGHT){
      *pSize = 3;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(3 * sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_D;
      mutexes[1] = &mutex_clique_E;
      mutexes[2] = &mutex_clique_G;
      return mutexes;
    } else if (traffic_light.direction == RIGHT){
      *pSize = 1;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_A;
      return mutexes;
    } else {
      perror("Invalid light direction");
      exit(EXIT_FAILURE);
    }
    
  } else if (traffic_light.side == WEST) {
    if (traffic_light.direction == LEFT){
      *pSize = 2;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(2 * sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_B;
      mutexes[1] = &mutex_clique_E;
      return mutexes;
    } else if (traffic_light.direction == STRAIGHT){
      *pSize = 3;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(3 * sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_A;
      mutexes[1] = &mutex_clique_F;
      mutexes[2] = &mutex_clique_G;
      return mutexes;
    } else if (traffic_light.direction == RIGHT){
      *pSize = 1;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_C;
      return mutexes;
    } else {
      perror("Invalid light direction");
      exit(EXIT_FAILURE);
    }
  } else if (traffic_light.side == EAST) {
    if (traffic_light.direction == LEFT){
      *pSize = 3;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(3 * sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_C;
      mutexes[1] = &mutex_clique_F;
      mutexes[2] = &mutex_clique_G;
      return mutexes;
    } else if (traffic_light.direction == STRAIGHT){
     *pSize = 2;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(2 * sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_B;
      mutexes[1] = &mutex_clique_D;
      return mutexes;
    } else if (traffic_light.direction == RIGHT){
     *pSize = 1;
      pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(sizeof(pthread_mutex_t));
      if (mutexes == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
      }
      mutexes[0] = &mutex_clique_E;
      return mutexes;
    } else {
      perror("Invalid light direction");
      exit(EXIT_FAILURE);
    }
  }

  perror("Invalid traffic light side");
  exit(EXIT_FAILURE);
}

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

  // for every car arrival in the list
  for (int i = 0; i < sizeof(input_car_arrivals)/sizeof(Car_Arrival); i++)
  {
    // get the next car arrival in the list
    Car_Arrival arrival = input_car_arrivals[i];
    // wait until this car is supposed to arrive
    sleep(arrival.time - t);
    t = arrival.time;
    // store the new arrival in curr_car_arrivals
    curr_car_arrivals[arrival.side][arrival.direction][num_curr_car_arrivals[arrival.side][arrival.direction]] = arrival;
    num_curr_car_arrivals[arrival.side][arrival.direction] += 1;
    // increment the semaphore for the traffic light that the car arrival is for
    if (sem_post(&car_sem[arrival.side][arrival.direction]) == -1){
      perror("Semaphore incrementing in supply arrivals failed");
      exit(EXIT_FAILURE);
    }
  }

  return(0);
}

// Check if all cars have been handled correctly
static bool arrivals_handled() {
  
  if (!supply_complete) {
    return false;
  }

  bool arrivals_handled = supply_complete;
  for (int i = 0; i < 4; i++){
    for (int j = 0; j < 4; j++){
      int sVal;
      if (sem_getvalue(&car_sem[i][j], &sVal) == -1) {
        perror("Semaphore getvalue failed");
        exit(EXIT_FAILURE);
      }
      arrivals_handled = arrivals_handled && (sVal == 0);
    }
  }
  return arrivals_handled;
}

/*
 * manage_light(void* arg)
 *
 * A function that implements the behaviour of a traffic light, we expect the argument to be a TrafficLight struct
 */
static void* manage_light(void* arg)
{
  TrafficLight traffic_light = *(TrafficLight*)arg;
  pthread_mutex_t** mutexes = NULL; // array to store pointers to mutexes this light must lock

  int car_index = 0;
  struct timespec ts;
  if (clock_gettime(CLOCK_REALTIME, &ts)==-1){
    perror("Clock failed");
    exit(EXIT_FAILURE);
  };
  ts.tv_sec += END_TIME;
  fprintf(stderr, "We entered a thread %d %d\n", traffic_light.side, traffic_light.direction);
  // while not all arrivals have been handled, repeatedly:
  while (!arrivals_handled()){
    //  - wait for an arrival using the semaphore for this traffic light
    if (sem_timedwait(&car_sem[traffic_light.side][traffic_light.direction],&ts) == -1){
      if(errno == ETIMEDOUT){
        return 0;
      }
      else {
        perror("Semaphore timedwait failed");
        exit(EXIT_FAILURE);
      }
    };

    //  - lock the right mutex(es)
    int size;
    mutexes = get_mutexes(traffic_light, &size);

    for (int i = 0; i < size; i++) {
      if (pthread_mutex_lock(mutexes[i]) != 0) {
        perror("Mutex lock failed");
      }
    }

    //  - make the traffic light turn green
    printf("traffic light %d %d turns green at time %d for car %d\n",
    traffic_light.side, 
    traffic_light.direction, 
    get_time_passed(),
    curr_car_arrivals[traffic_light.side][traffic_light.direction][car_index].id);
    //  - sleep for CROSS_TIME seconds
    sleep(CROSS_TIME);
    //  - make the traffic light turn red
    printf("traffic light %d %d turns red at time %d\n",
    traffic_light.side,
    traffic_light.direction,
    get_time_passed());
    car_index++;
   
    // unlock the mutexes
    for (int i = 0; i < size; i++) {
      if (pthread_mutex_unlock(mutexes[i]) != 0) {
        perror("Mutex unlock failed");
      }
    }
  }

  free(mutexes);
  return(0);
}

/*
* Create the supply arrivals and manage traffic light threads.
*/
static void create_threads(pthread_t manage_threads[4][4], pthread_t* supply_cars_thread){

  for (int side = 1; side < 4; side++){ // Ignore north as there are no traffic lights there
    for (int direction = 0; direction <3; direction++){ //Ignore U-TURN as there is only one of them and we will treat it individually.
      TrafficLight traffic_light = {side, direction};
      lights[side][direction] = traffic_light;
      if(pthread_create(&manage_threads[side][direction], NULL, manage_light, &lights[side][direction])!=0){
        perror("Creation of thread failed.");
        exit(EXIT_FAILURE);
      }
    }
  }
  // Create a thread for the uturn.
  TrafficLight uturn_traffic_light = {SOUTH, UTURN};
  if(pthread_create(&manage_threads[SOUTH][UTURN], NULL, manage_light, &uturn_traffic_light)!=0){ 
    perror("Creation of uturn thread failed.");
    exit(EXIT_FAILURE);
  }

  if(pthread_create(supply_cars_thread, NULL, supply_cars, NULL)!=0){
    perror("Creation of supply arrival thread failed.");
    exit(EXIT_FAILURE);
  }
}

/*
* Destroy the supply arrivals and manage traffic light threads.
*/
static void join_threads(pthread_t manage_threads[4][4], pthread_t supply_cars_thread){
  // Join a thread that executes supply_cars
  if(pthread_join(supply_cars_thread, NULL) != 0){ 
    perror("Joining of supply arrival thread failed.");
    exit(EXIT_FAILURE);
  }

  supply_complete = true;
  // Join a thread per traffic light that executes manage_light
  for (int side = 1; side < 4; side++){ // Ignore north
    for (int direction = 0; direction <3; direction++){ 
        if(pthread_join(manage_threads[side][direction], NULL) != 0){
          perror("Joining of thread failed.");
          exit(EXIT_FAILURE);
        }
    }
  }
  // Join thread for uturn.
  if(pthread_join(manage_threads[2][3], NULL) != 0){
    perror("Joining of uturn thread failed.");
    exit(EXIT_FAILURE);
  }

  // Destroy the mutexes
  if (pthread_mutex_destroy(&mutex_clique_A) != 0) {
    perror("Mutex destruction failed");
  }
  if (pthread_mutex_destroy(&mutex_clique_B) != 0) {
    perror("Mutex destruction failed");
  }
  if (pthread_mutex_destroy(&mutex_clique_C) != 0) {
    perror("Mutex destruction failed");
  }
  if (pthread_mutex_destroy(&mutex_clique_D) != 0) {
    perror("Mutex destruction failed");
  }
  if (pthread_mutex_destroy(&mutex_clique_E) != 0) {
    perror("Mutex destruction failed");
  }
  if (pthread_mutex_destroy(&mutex_clique_F)!= 0) {
    perror("Mutex destruction failed");
  }
  if (pthread_mutex_destroy(&mutex_clique_G) != 0) {
    perror("Mutex destruction failed");
  }
}




int main(int argc, char * argv[])
{
  // create semaphores to wait/signal for arrivals
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      if (sem_init(&car_sem[i][j], 0, 0)==-1){
        perror("Failed to initialise car arrival semaphore");
        exit(EXIT_FAILURE);
      }
    }
  }
  pthread_t manage_threads[4][4];
  // start the timer
  start_time();
  
  pthread_t supply_cars_thread;
  create_threads(manage_threads, &supply_cars_thread);

  join_threads(manage_threads, supply_cars_thread);


  // destroy semaphores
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

  return 0;
}

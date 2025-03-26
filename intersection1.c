/*
 * Operating Systems (2INC0) Practical Assignment
 * Threading
 *
 * Intersection Part [REPLACE WITH PART NUMBER]
 * 
 * STUDENT_NAME_1 (STUDENT_NR_1)
 * STUDENT_NAME_2 (STUDENT_NR_2)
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

// TODO: Global variables: mutexes, data structures, etc...
typedef enum {RED = 0, GREEN = 1} Color;

typedef struct {
  bool exists; // if the trafic light exists or not
  Side side;
  Direction direction;
  Color color;
}TrafficLight;

typedef struct {
    Side side;
    Direction direction;
} Lane;

static pthread_mutex_t t_light_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * traffic_lights[][]
 * 
 * A 2D array, the first index is the side and the second is the direction.
 */
static TrafficLight traffic_lights[4][4];

/* 
 * curr_car_arrivals[][][]
 *
 * A 3D array that stores the arrivals that have occurred
 * The first two indices determine the entry lane: first index is Side, second index is Direction
 * curr_arrivals[s][d] returns an array of all arrivals for the entry lane on side s for direction d,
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

/**
 * nr_of_unhandled_cars()
 * 
 * This function returns the number of unhandled cars.
 */
static int nr_of_unhandled_cars() {
  int nr = 0;
  int val;
  for(int i = 0; i < 4; i++) {
    for(int j = 0; j < 4; j++) {
      sem_getvalue(&car_sem[i][j], &val);
      if(val != 0) {
        nr++;
      }
    }
  }
  return nr;
}

static void* init_traffic_lights() {
  for(int i = 0; i < 4; i++) {
    traffic_lights[i][0].exists = false;
  }
  for(int i = 1; i < 4; i++) {
    for(int j = 0; j < 3;j++) {
      traffic_lights[j][i].exists = true;
      traffic_lights[i][j].color = 0; // red
      traffic_lights[i][j].side = i;
      traffic_lights[i][j].direction = j;
    }
  }
  traffic_lights[3][2].exists = true;
  traffic_lights[3][2].color = 0;
  traffic_lights[3][2].side = 3;
  traffic_lights[3][2].direction = 2;
  return(0);
}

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
  for (int i = 0; i < sizeof(input_car_arrivals)/sizeof(Car_Arrival); i++)
  {
    // get the next arrival in the list
    Car_Arrival arrival = input_car_arrivals[i];
    // wait until this arrival is supposed to arrive
    sleep(arrival.time - t);
    t = arrival.time;
    // store the new arrival in curr_arrivals
    curr_car_arrivals[arrival.side][arrival.direction][num_curr_arrivals[arrival.side][arrival.direction]] = arrival;
    num_curr_arrivals[arrival.side][arrival.direction] += 1;
    // increment the semaphore for the traffic light that the arrival is for
    sem_post(&car_sem[arrival.side][arrival.direction]);
  }

  return(0);
}


/*
 * manage_light(void* arg)
 *
 * A function that implements the behaviour of a traffic light
 */
static void* manage_light(void* arg)
{
    
  // TODO:
  // while not all arrivals have been handled, repeatedly:
  int* arr = (int*) arg;

  //printf("Thread %d %d \t NrCars: %d \n",arr[0],arr[1],nr_of_unhandled_cars());

  
  for(int i = 0; i < 4; i++) {
    for(int j = 0; j < 4; j++) {
      int val;
      sem_getvalue(&car_sem[i][j], &val);
      //printf("sem_getvalue(%d,%d) = %d \n",i,j,val);
    }
  }
  while(nr_of_unhandled_cars() != 0) {
  //  - wait for an arrival using the semaphore for this traffic light
    
    sem_wait(&car_sem[arr[0]][arr[1]]);
    
  //  - lock the right mutex(es)
    if(pthread_mutex_lock(&t_light_mutex) != 0){
      perror("Locking of mutex failed\n");
      exit(EXIT_FAILURE);
    }
    

  //  - make the traffic light turn green
    traffic_lights[arr[0]][arr[1]].color = 1;
    printf("Traffic Light %d %d turns green at time %d for car %d\n", arr[0], arr[1],0, 0);

  //  - sleep for CROSS_TIME seconds
    sleep(CROSS_TIME);
  //  - make the traffic light turn red
  traffic_lights[arr[0]][arr[1]].color = 0;
  printf("Traffic Light %d %d turns red at time %d for car %d\n", arr[0], arr[1],0, 0);

  //  - unlock the right mutex(es)
    if(pthread_mutex_unlock(&t_light_mutex) != 0){
      perror("Unlocking of mutex failed\n");
      exit(EXIT_FAILURE);
    }
  }

  

  return(0);
}


int main(int argc, char * argv[])
{
  // create semaphores to wait/signal for arrivals
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      if(sem_init(&car_sem[i][j], 0, 0) == -1){
        perror("Semaphore initialization failed\n");
        exit(EXIT_FAILURE);
      }
    }
  }
  init_traffic_lights();

  // start the timer
  start_time();
  
  // TODO: create a thread per traffic light that executes manage_light
  pthread_t t_lights[4][4];
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      Lane* args = malloc(sizeof(Lane)); // Allocate memory
        args->side = i;
        args->direction = j;
      if(pthread_create(&t_lights[i][j], NULL, manage_light, (void*)args) !=0 ){
        perror("Creation of traffic light thread failed\n");
        exit(EXIT_FAILURE);
      }
    }
  }

  // TODO: create a thread that executes supply_cars()
  pthread_t sup_cars;
  if(pthread_create(&sup_cars, NULL, supply_cars, NULL) != 0){
    perror("Creation of the supply cars thread failed\n");
    exit(EXIT_FAILURE);
  }

  // TODO: wait for all threads to finish
 for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      if(pthread_join(t_lights[i][j], NULL) != 0){
        perror("Joining of traffic light thread failed\n");
        exit(EXIT_FAILURE);
      }
    }
  }
  if(pthread_join(sup_cars, NULL) != 0){
    perror("Joining of supply cars thread failed\n");
    exit(EXIT_FAILURE);
  }

  // destroy semaphores
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      if(sem_destroy(&car_sem[i][j]) == -1){
        perror("Semaphore destruction failed\n");
        exit(EXIT_FAILURE);
      }
    }
  }
}

/*
 * Operating Systems (2INC0) Practical Assignment
 * Threading
 *
 * Intersection Part 3
 *
 * Batog Alexandru Genu (1931237)
 * Solomos Solomou (1951068)
 * Lee Kai Kiat Ivan (2273780)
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
 
 // Struct to represent a traffic light
 typedef struct {
   int side;
   int direction;
 } TrafficLight;
 static TrafficLight lights[4][4];
 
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
 
 static bool crosses_track[4][4];
 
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
 
 // Mutexes for collision avoidance
 static pthread_mutex_t mutex_clique_A = PTHREAD_MUTEX_INITIALIZER;
 static pthread_mutex_t mutex_clique_B = PTHREAD_MUTEX_INITIALIZER;
 static pthread_mutex_t mutex_clique_C = PTHREAD_MUTEX_INITIALIZER;
 static pthread_mutex_t mutex_clique_D = PTHREAD_MUTEX_INITIALIZER;
 static pthread_mutex_t mutex_clique_E = PTHREAD_MUTEX_INITIALIZER;
 static pthread_mutex_t mutex_clique_F = PTHREAD_MUTEX_INITIALIZER;
 static pthread_mutex_t mutex_clique_G = PTHREAD_MUTEX_INITIALIZER;
 // static pthread_mutex_t mutex_train_east = PTHREAD_MUTEX_INITIALIZER;
 // static pthread_mutex_t mutex_train_west = PTHREAD_MUTEX_INITIALIZER;
 static pthread_cond_t track_safe_cond = PTHREAD_COND_INITIALIZER;
 static pthread_mutex_t track_mutex = PTHREAD_MUTEX_INITIALIZER;

 
 
 
 static bool supply_complete = false;
 static bool train_supply_complete = false;
 
 pthread_mutex_t** get_mutexes(TrafficLight traffic_light, int* pSize) {
   // Returns an array containing pointers to mutexes that the traffic light must lock.
   if (traffic_light.side == SOUTH){
     if (traffic_light.direction == UTURN){
       *pSize = 1;
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
       if (mutexes == NULL) {
         perror("Memory allocation failed");
         exit(EXIT_FAILURE);
       }
       mutexes[0] = &mutex_clique_C;
       return mutexes;
     } else if (traffic_light.direction == LEFT){
       *pSize = 2;
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
       if (mutexes == NULL) {
         perror("Memory allocation failed");
         exit(EXIT_FAILURE);
       }
       mutexes[0] = &mutex_clique_G;
       mutexes[1] = &mutex_clique_D;
       
       return mutexes;
     } else if (traffic_light.direction == STRAIGHT){
       *pSize = 3;
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
       if (mutexes == NULL) {
         perror("Memory allocation failed");
         exit(EXIT_FAILURE);
       }
       mutexes[0] = &mutex_clique_A;
       mutexes[1] = &mutex_clique_E;
       mutexes[2] = &mutex_clique_F;
      
       return mutexes;
     } else if (traffic_light.direction == RIGHT){
       *pSize = 1;
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
       if (mutexes == NULL) {
         perror("Memory allocation failed");
         exit(EXIT_FAILURE);
       }
       mutexes[0] = &mutex_clique_B;
       return mutexes;
     } else {
       perror("Invalid light direction");
       exit(EXIT_FAILURE);
     }
     
   } else if (traffic_light.side == WEST) {
     if (traffic_light.direction == LEFT){
       *pSize = 3;
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
       if (mutexes == NULL) {
         perror("Memory allocation failed");
         exit(EXIT_FAILURE);
       }
       mutexes[0] = &mutex_clique_A;
       mutexes[1] = &mutex_clique_D;
       mutexes[2] = &mutex_clique_E;
       
       return mutexes;
     } else if (traffic_light.direction == STRAIGHT){
       *pSize = 3;
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
       if (mutexes == NULL) {
         perror("Memory allocation failed");
         exit(EXIT_FAILURE);
       }
       mutexes[0] = &mutex_clique_B;
       mutexes[1] = &mutex_clique_F;
       mutexes[2] = &mutex_clique_G;
       return mutexes;
     } else if (traffic_light.direction == RIGHT){
       *pSize = 1;
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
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
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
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
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
       if (mutexes == NULL) {
         perror("Memory allocation failed");
         exit(EXIT_FAILURE);
       }
       mutexes[0] = &mutex_clique_D;
       mutexes[1] = &mutex_clique_E;
       return mutexes;
     } else if (traffic_light.direction == RIGHT){
      *pSize = 1;
       pthread_mutex_t** mutexes = (pthread_mutex_t**)malloc(*pSize * sizeof(pthread_mutex_t*));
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
   }
 
   perror("Invalid traffic light side");
   exit(EXIT_FAILURE);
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
     if (sem_post(&car_sem[arrival.side][arrival.direction]) == -1){
       perror("Semaphore incrementing in supply arrivals failed");
       exit(EXIT_FAILURE);
     }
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
     if (sem_post(&train_sem) == -1){
       perror("Semaphore incrementing in supply train failed");
       exit(EXIT_FAILURE);
     }
     
   }
   train_supply_complete = true;
   
   return (0);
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
 
 /**
  * train_arrivals_handled()
  * 
  * A function that returns true if all arrivals have been handled and false otherwise.
  */
 static bool train_arrivals_handled() {
   if (!train_supply_complete) {
     return false;
   }
 
   bool arrivals_handled = train_supply_complete;
   int sVal;
   if (sem_getvalue(&train_sem, &sVal) == -1) {
     perror("Semaphore getvalue failed");
     exit(EXIT_FAILURE);
   }
   arrivals_handled = arrivals_handled && (sVal == 0);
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
   // fprintf(stderr, "We entered a thread %d %d\n", traffic_light.side, traffic_light.direction);
   // while not all arrivals have been handled, repeatedly:
   while (!arrivals_handled()){
     //  - wait for an arrival using the semaphore for this traffic light
     // fprintf(stderr, "Traffic Light %d %d is waiting for semaphore\n", traffic_light.side, traffic_light.direction);
     if (sem_timedwait(&car_sem[traffic_light.side][traffic_light.direction],&ts) == -1){
       if(errno == ETIMEDOUT){
         return 0;
       }
       else {
         perror("Semaphore timedwait failed");
         exit(EXIT_FAILURE);
       }
     };

     if (crosses_track[traffic_light.side][traffic_light.direction] && !track_is_safe){
      // fprintf(stderr, "Traffic Light %d %d is waiting for the track to be safe\n", traffic_light.side, traffic_light.direction);
      pthread_mutex_lock(&track_mutex);
       while (!track_is_safe) {
         pthread_cond_wait(&track_safe_cond, &track_mutex);
       }
       pthread_mutex_unlock(&track_mutex);
     }
 
     while(1){
       // to save the car even if the mutex were locked
 
       //  - lock the right mutex(es)
       int size;
       mutexes = get_mutexes(traffic_light, &size);
       bool acquire_mutex = true;
       for (int i = 0; i < size; i++) {
         // fprintf(stderr, "Traffic Light %d %d is trying to lock mutex %d\n", traffic_light.side, traffic_light.direction, i);
         int locked = pthread_mutex_trylock(mutexes[i]);
         if (locked != 0) {
           acquire_mutex = false;
           for (int j = 0; j < i; j++) {
             // fprintf(stderr, "Traffic Light %d %d had to unlock mutex %d\n", traffic_light.side, traffic_light.direction, j);
             int unlocked = pthread_mutex_unlock(mutexes[j]);
             if (unlocked != 0) {
               perror("Mutex unlock failed");
             }
           }
           // perror("Mutex lock failed");
           break;
         }
       }
 
       if (!acquire_mutex) {
         // fprintf(stderr, "Traffic Light %d %d could not acquire all mutexes\n", traffic_light.side, traffic_light.direction);
         free(mutexes);
         sleep(1);
         continue;
       }
 
       if (crosses_track[traffic_light.side][traffic_light.direction]) {
        pthread_mutex_lock(&track_mutex);
        if (!track_is_safe) {
          // Release mutexes and wait again
          for (int i = 0; i < size; i++) {
            pthread_mutex_unlock(mutexes[i]);
          }
          free(mutexes);
          while (!track_is_safe) {
            pthread_cond_wait(&track_safe_cond, &track_mutex);
          }
          pthread_mutex_unlock(&track_mutex);
          continue; // Retry locking mutexes
        }
        pthread_mutex_unlock(&track_mutex);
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
       free(mutexes);
       break;
     }
   }
   return(0);
 }
 
 /*
  * manage_railway()
  *
  * A function implementing the behavior of the barriers
  */
 static void* manage_railway()
 {
     // fprintf(stderr, "We entered a train thread\n");
   // TODO: 
   int train_index = 0;
   struct timespec ts;
   if (clock_gettime(CLOCK_REALTIME, &ts)==-1){
     perror("Clock failed");
     exit(EXIT_FAILURE);
   };
   ts.tv_sec += END_TIME;
   // while not all train arrivals have been handled, repeatedly:
   while(!train_arrivals_handled()){
     // - wait for an arrival using the train semaphore 
     if (sem_timedwait(&train_sem,&ts) == -1){
       if(errno == ETIMEDOUT){
         return 0;
       }
       else {
         perror("Semaphore timedwait failed\n");
         exit(EXIT_FAILURE);
       }
     };
     // - update relevant conditions
     pthread_mutex_lock(&track_mutex);
      track_is_safe = false;
      pthread_mutex_unlock(&track_mutex);

     // pthread_mutex_lock(&mutex_train_east);
     // pthread_mutex_lock(&mutex_train_west);
     // - sleep for CROSS_TIME seconds (to let cars leave the intersection)
     sleep(CROSS_TIME);
     // - turn the railway crossing signals on
     printf("railway signal turns on at time %d for train %d\n",
       get_time_passed(),
       input_train_arrivals[train_index].id);
     // - sleep for the train duration
     sleep(input_train_arrivals[train_index].duration);
     // - turn the railway crossing signals off
     printf("railway signal turns off at time %d\n",
     get_time_passed());
     // - update relevant conditions
     // pthread_mutex_unlock(&mutex_train_east);
     // pthread_mutex_unlock(&mutex_train_west);
     // - notify traffic lights that passage is allowed
      pthread_mutex_lock(&track_mutex);
      track_is_safe = true;
      pthread_cond_broadcast(&track_safe_cond);
      pthread_mutex_unlock(&track_mutex);

     train_index++;
 
   }
   
   return (0);
 }
 
 
 /*
 * Create the supply arrivals and manage traffic light threads.
 */
 static void create_threads(pthread_t manage_threads[4][4], pthread_t* manage_railway_thread,pthread_t* supply_cars_thread, pthread_t* supply_trains_thread){
 
   for (int side = 1; side < 4; side++){ // Ignore north as there are no traffic lights there
     for (int direction = 0; direction <3; direction++){ //Ignore U-TURN as there is only one of them and we will treat it individually.
       TrafficLight traffic_light = {side, direction};
       lights[side][direction] = traffic_light;
       if (side == EAST && direction == LEFT){
         crosses_track[side][direction] = true;
       }
       if (side == WEST && direction == LEFT){
         crosses_track[side][direction] = true;
       }
       if (side == SOUTH && direction == STRAIGHT){
         crosses_track[side][direction] = true;
       }
       if (side == SOUTH && direction == LEFT){
         crosses_track[side][direction] = true;
       }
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
 
   if(pthread_create(supply_trains_thread, NULL, supply_trains, NULL)!=0){
     perror("Creation of supply train thread failed.");
     exit(EXIT_FAILURE);
   }
   
   if(pthread_create(manage_railway_thread, NULL, manage_railway, NULL)!=0){
     perror("Creation of manage railway thread failed.");
     exit(EXIT_FAILURE);
   }
 
 }
 
 /*
 * Destroy the supply arrivals and manage traffic light threads.
 */
 static void join_threads(pthread_t manage_threads[4][4],pthread_t manage_railway_thread, pthread_t supply_cars_thread, pthread_t suppl_trains_thread){
   // Join a thread that executes supply_cars
   if(pthread_join(supply_cars_thread, NULL) != 0){ 
     perror("Joining of supply arrival thread failed.");
     exit(EXIT_FAILURE);
   }
 
   // Join a thread that executes supply_trains
   if(pthread_join(suppl_trains_thread, NULL) != 0){ 
     perror("Joining of supply trains thread failed.");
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
   
    // Join a thread that executes mange_railway
   if(pthread_join(manage_railway_thread, NULL) != 0){ 
     perror("Joining of manage railway thread failed.");
     exit(EXIT_FAILURE);
   }
 
   // Destroy the mutexes
   if (pthread_mutex_destroy(&mutex_clique_A) != 0) {
     perror("Mutex_A destruction failed");
   }
   if (pthread_mutex_destroy(&mutex_clique_B) != 0) {
     perror("Mutex_B destruction failed");
   }
   if (pthread_mutex_destroy(&mutex_clique_C) != 0) {
     perror("Mutex_C destruction failed");
   }
   if (pthread_mutex_destroy(&mutex_clique_D) != 0) {
     perror("Mutex_D destruction failed");
   }
   if (pthread_mutex_destroy(&mutex_clique_E) != 0) {
     perror("Mutex_E destruction failed");
   }
   if (pthread_mutex_destroy(&mutex_clique_F)!= 0) {
     perror("Mutex_F destruction failed");
   }
   if (pthread_mutex_destroy(&mutex_clique_G) != 0) {
     perror("Mutex_G destruction failed");
   }
   // if (pthread_mutex_destroy(&mutex_train_east) != 0){
   //   perror("Mutex_train destruction failed");
   // }
   // if (pthread_mutex_destroy(&mutex_train_west) != 0){
   //   perror("Mutex_train destruction failed");
   // }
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
 
   if(sem_init(&train_sem,0,0) == -1){
     perror("Failed to initialise train semaphore");
     exit(EXIT_FAILURE);
   }
   pthread_t manage_threads[4][4];
   pthread_t manage_railway_thread;
   // start the timer
   start_time();
   pthread_t supply_cars_thread;
   pthread_t supply_trains_thread;
   create_threads(manage_threads, &manage_railway_thread, &supply_cars_thread, &supply_trains_thread);
 
   join_threads(manage_threads, manage_railway_thread, supply_cars_thread, supply_trains_thread);
 
 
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
   if(sem_destroy(&train_sem)==-1){
     perror("Train semaphore destruction failed");
     exit(EXIT_FAILURE);
   }
 
   return 0;
 }
 

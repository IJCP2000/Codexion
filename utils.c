#include "codexion.h"


// get's the current time in millisecons;
long get_current_time(void)
{
    struct  timeval time;

    if(gettimeofday(&time, NULL) != 0)
        printf("Error: gettimeofday() error.");
    return ((time.tv_sec * 1000) + (time.tv_usec / 1000));
}
// don't forget to do the calculation
// get_current_time() - thread starting time
// to get the correct time as asked in subjct

// create printing message helper function

// checking threads helper functions
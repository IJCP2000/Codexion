#include <codexion.h>

// first in, first out
// prioritize the coder whos request arrived first 
void fifo()
{
    //are 2 dongles available?
    // if yes give to the coder who requested
    // if not refuse
}

// earliest deadline first
// grabs the information of multiple threads/coders
// and checks their last compiled time
// whichever as the deadline nearest
// gets the 2 doongles available
void edf()
{
    // checks if 2 doongles are available
    // if yes
    // does the calculation for all the threads/coders
    // who have already done refracturing and currently waithing
    // deadline = last_compile_start + time_to_burnout
    //check all the threads/coders deadlines are
    // the lowest one will define which coder will rceive the
    //dongles
}
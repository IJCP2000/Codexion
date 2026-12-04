#include "codexion.h"


// function which creates and alocates the priority queue/array
// it's only called once during initial setup for each dongle
t_priority *init_priority_queue(int number_of_coders)
{
    // to initialize the variables of the struct
    // never forget a struct is like a blueprint, they need to be initialized
    // and given data :)
    t_priority *queue;

    // aloccate enought space for the t_priority variables
    queue = malloc(sizeof(t_priority));
    if(!queue)
        return (NULL);

    // by allocating to the priority array a sufecient amount for the
    // the t_request(coders id & priority key variables) * number_of_coders
    // we are making certain the program is allocathing enought memmory
    // for all the varibales/data
    queue->coders_priority_queue = malloc(sizeof(t_request) * number_of_coders);
    if(!queue->coders_priority_queue)
    {
        free(queue);
        return (NULL);
    }

    queue->capacity = number_of_coders;
    // size = number of coders currently in the coder_priority_queue
    // array, since this is the initialization of the struct, size = 0
    queue->size = 0;
    return (queue);
}

// helper functio to swap coders priority position in priority array
// why a pointer you may ask ? well it needs to contain
// the variables of the struct, so we4 may compare
// priority keys and know to which code it coresponds to
void swap_coders(t_request *a, t_request *b)
{
    t_request temp;

    temp = *a;
    *a = *b;
    *b = temp;
}
/*
If both have diferent keys,
if b_coder > a_coder = false -> will swap positions;
If both have same key, the 1st coder to be "made" has priority;
*/
static bool is_highter_priority(t_request a, t_request b)
{
    if(a.priority_key != b.priority_key)
        return(a.priority_key < b.priority_key);
    return(a.coder_id < b.coder_id);
}

// adds the coder reuqesting the dongle struct to
// the min-heap priority queue
// It's called every time a coder thread requests acess
// to dongles
void add_request(t_priority *queue, int id, long coder_priority_key)
{
    int current_idx;
    int parent_idx;

    // to prevent seg fault if queue is not initialized
    // or is full
    if (!queue || queue->size >= queue->capacity)
    {
        printf("OI! Either queue was not init or is full.");
        return;
    }

    // current_idx will basically always be the last position in the array/queue
    // never forget last position it's empty and free to be filled 
    current_idx = queue->size;
    // t_request struct variables are filled
    queue->coders_priority_queue[current_idx].coder_id = id;
    queue->coders_priority_queue[current_idx].priority_key = coder_priority_key;

    // size value is updated to include new coder addition/
    // struct variables
    queue->size++;

    while (current_idx > 0)
    {
        parent_idx = (current_idx - 1) / 2;
        if (is_highter_priority(queue->coders_priority_queue[current_idx],
            queue->coders_priority_queue[parent_idx]))
        {
            swap_coders(&queue->coders_priority_queue[current_idx], 
                        &queue->coders_priority_queue[parent_idx]);
            current_idx = parent_idx;
        }
        else
            break;
    }
}

void pop_request(t_priority *queue)
{
    int	i;
	int	coder;

	if (!queue || queue->size <= 0)
		return ;
	queue->coders_priority_queue[0] = queue->coders_priority_queue[--queue->size];
	i = 0;
	while ((2 * i + 1) < queue->size)
    {
        coder = 2 * i + 1;
        if (coder + 1 < queue->size
            && is_highter_priority(queue->coders_priority_queue[coder + 1],
                queue->coders_priority_queue[coder]))
            coder++;
        if (is_highter_priority(queue->coders_priority_queue[i],
                queue->coders_priority_queue[coder]))
            break ;
        swap_coders(&queue->coders_priority_queue[i],
            &queue->coders_priority_queue[coder]);
        i = coder;
    }
}
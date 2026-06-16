
#define MEM_SIZE 1000
void mem_init();
#define bool int
#define true 1
#define false 0

/**
 * Response struct for mem_get_value, indicate if variable exists and its value
 */
struct response_struct{
    bool exists;
    char *value;
};

struct response_struct mem_get_value(char *var);
void mem_set_value(char *var, char *value);

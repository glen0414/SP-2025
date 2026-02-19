#include "Client.h"
extern const unsigned char IAC_IP[3];
int handle_client_read(Client *c);
int pop_one_line(request* req , char* line_out , size_t cap);

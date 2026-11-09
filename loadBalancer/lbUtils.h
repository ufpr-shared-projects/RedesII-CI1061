#ifndef LBUTILS_H
#define LBUTILS_H

#include "lbUtils.h"

#include "../sharedLibs/table.h"

int read_cli_input(int argc, char **argv, server_info (**policy)(int *, int), int *n_servers, char **port);

#endif //LBUTILS_H

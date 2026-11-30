#include <netdb.h>
#include <netinet/in.h>
#include <server.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>

#define MAX_BACKLOG 10

static ServerConfiguration server_config = {0};
static int active_listeners = 0;
static int active_connections = 0;

void server_init_config(ServerConfiguration *config)
{
    server_config.max_connections = config->max_connections;
    server_config.max_listeners = config->max_listeners;
    server_config.max_workers = config->max_workers;
}

static void max_listeners_reached()
{

    fprintf(
        stderr,
        "Whoopsy! The server has reached the maximum number of active listeners(Current Max "
        "Listners - %d). To add more, restart the server program passing in a larger number "
        "for maximum listeners.\n",
        server_config.max_listeners
    );
}

int server_start_listeners(char *run_port, int *file_descriptors)
{
    struct addrinfo hints = {0};
    struct addrinfo *server_info;

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    printf("Gathering server information...\n");
    int status = getaddrinfo(NULL, run_port, &hints, &server_info);

    if (status != 0) {
        fprintf(
            stderr, "Failed while calling server_init. gai error: %s\n", gai_strerror(status)
        );
        exit(EXIT_FAILURE);
    }

    int count = 0;

    for (struct addrinfo *current = server_info; current != NULL; current = current->ai_next) {
        char host[NI_MAXHOST];
        char service[NI_MAXSERV];

        getnameinfo(
            current->ai_addr, current->ai_addrlen, host, sizeof(host), service,
            sizeof(service), NI_NUMERICHOST | NI_NUMERICSERV
        );

        printf("$Found Address Information %d\n", ++count);
        printf(" Family:    %d\n", current->ai_family);
        printf(" Socket:    %d\n", current->ai_socktype);
        printf(" Protocol:    %d\n", current->ai_protocol);
        printf(" Address:    %s\n", host);
        printf(" Port:    %s\n\n", service);
        printf("\n\n\n");
        printf("Binding socket...\n");
        if (active_listeners >= server_config.max_listeners) {
            max_listeners_reached();
            break;
        }
        // do bind work or make a private function to do it.
        // ARE WE FINALLY READY TO BIND A SOCKET?
        // depending how much work this is, probably pull it out into a separate function
        // so the user via programs CLI can listen on a new/different socket

        //                      IPV4 / IPV6           STREAM / DATAGRAM       TCP / UDP
        int sock_res = socket(current->ai_family, current->ai_socktype, current->ai_protocol);

        if (sock_res == -1) {
            perror("socket");
            continue;
        }

        int enable_reuse = 1;

        setsockopt(sock_res, SOL_SOCKET, SO_REUSEADDR, &enable_reuse, sizeof enable_reuse);

        int bind_res = bind(sock_res, current->ai_addr, current->ai_addrlen);

        if (bind_res == -1) {
            perror("bind");
            continue;
        }

        int listen_res = listen(sock_res, MAX_BACKLOG);

        if (listen_res == -1) {
            p(error("listen"));
            continue;
        }

        file_descriptors[active_listeners] = sock_res;

        printf("Address Information %d socket bound.\n\n\n", count);
        active_listeners++;
    }

    freeaddrinfo(server_info);

    return 0;
}

int server_listen(int *file_descriptors, int max_listeners)
{

    for (int i = 0; i < max_listeners; i++) {
        file_descriptors[i] = -1;
    }

    int running = 1;

    while (running) {
        running = 0;
    }

    return 2;
}

int server_accept_conn()
{
    return 0;
}

int server_shutdown(void)
{
    return 0;
}
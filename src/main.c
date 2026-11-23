#include "commands.h"
#include "server.h"
#include <ccutils/cc_parser.h>
#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <netdb.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define DEFAULT_MAX_LISTENERS 2
#define DEFAULT_MAX_WORKERS 10
#define DEFAULT_MAX_CONNECTIONS 100
#define DEFAULT_PORT "80"
#define MIN_PORT_NUM 1
#define MAX_PORT_NUM 65535

static void print_usage(const char *program_name)
{
    fprintf(
        stderr,
        "Usage: %s [--port N] [--maximum-listeners N]\n"
        "  -p, --port                   port to listen on (1-65535, default %d)\n"
        "  -l, --maximum-listeners      listener limit (default %d)\n"
        "  -c, --maximum-connections    active client connection limit (default %d)\n"
        "  -w, --maximum-workers        main process worker limit (default %d)\n"
        "  -h, --help                   show this message\n",
        program_name, DEFAULT_PORT, DEFAULT_MAX_LISTENERS, DEFAULT_MAX_CONNECTIONS, DEFAULT_MAX_WORKERS
    );
}

int main(int argc, char *argv[])
{
    char *default_start_port = DEFAULT_PORT;

    ServerConfiguration config = {
        .max_listeners = DEFAULT_MAX_LISTENERS,
        .max_connections = DEFAULT_MAX_CONNECTIONS,
        .max_workers = DEFAULT_MAX_WORKERS
    };

    static const struct option long_options[] = {
        {"port", required_argument, NULL, 'p'},
        {"maximum-listeners", required_argument, NULL, 'l'},
        {"maximum-connections", required_argument, NULL, 'c'},
        {"maximum-workers", required_argument, NULL, 'w'},
        {"help", no_argument, NULL, 'h'},
        {NULL, 0, NULL, 0},
    };

    int option_character;
    while ((option_character = getopt_long(argc, argv, "p:l:c:w:h", long_options, NULL)) != -1) {
        switch (option_character) {
            case 'p':
                if (!(ccp_parse_int_range(optarg, MIN_PORT_NUM, MAX_PORT_NUM, NULL))) {
                    fprintf(stderr, "Invalid port '%s'\n", optarg);
                    exit(EXIT_FAILURE);
                }
                default_start_port = optarg;
                break;
            case 'l':
                if (!ccp_parse_int_range(optarg, 1, INT_MAX, &config.max_listeners)) {
                    fprintf(stderr, "Invalid maximum listeners '%s'\n", optarg);
                    exit(EXIT_FAILURE);
                }
                break;
            case 'c':
                if (!ccp_parse_int_range(optarg, 1, INT_MAX, &config.max_connections)) {
                    fprintf(stderr, "Invalid maximum connections '%s'\n", optarg);
                    exit(EXIT_FAILURE);
                }
                break;
            case 'w':
                if (!ccp_parse_int_range(optarg, 1, INT_MAX, &config.max_workers)) {
                    fprintf(stderr, "Invalid maximum workers '%s'\n", optarg);
                    exit(EXIT_FAILURE);
                }
                break;
            case 'h':
                print_usage(argv[0]);
                exit(EXIT_FAILURE);
            default:
                print_usage(argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    if (optind < argc) {
        fprintf(stderr, "Unexpected argument '%s'\n", argv[optind]);
        print_usage(argv[0]);
        exit(EXIT_FAILURE);
    }

    // Ignore SIGPIPE: failed writes return EPIPE
    struct sigaction ignore_signal_action = {.sa_handler = SIG_IGN};
    sigemptyset(&ignore_signal_action.sa_mask);
    if (sigaction(SIGPIPE, &ignore_signal_action, NULL) < 0) {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    server_init_config(&config);

    int listener_socket_fds[config.max_listeners];
    int listener_count = server_listen(listener_socket_fds, config.max_listeners);

    if (listener_count <= 0) {
        fprintf(
            stderr,
            "Oh deary me, something happened and no listeners were started on "
            "port %s.\n",
            default_start_port
        );
        exit(EXIT_FAILURE);
    }

    printf(
        "Now listening on port %s (%d listener%s)\n", default_start_port, listener_count,
        listener_count == 1 ? "" : "s"
    );

    struct pollfd watched_descriptors[config.max_listeners + 1];
    watched_descriptors[0] = (struct pollfd){.fd = STDIN_FILENO, .events = POLLIN};
    for (int listener_index = 0; listener_index < listener_count; listener_index++)
        watched_descriptors[listener_index + 1] =
            (struct pollfd){.fd = listener_socket_fds[listener_index], .events = POLLIN};

    int should_quit = 0;
    fputs("> ", stdout);
    fflush(stdout);

    while (!should_quit) {
        if (poll(watched_descriptors, listener_count + 1, -1) < 0) {
            if (errno == EINTR)
                continue;
            perror("poll");
            break;
        }

        if (watched_descriptors[0].revents & (POLLIN | POLLHUP)) {
            char command_input[256];
            if (fgets(command_input, sizeof command_input, stdin) == NULL)
                should_quit = 1; // EOF Ctrl + D
            else
                should_quit = handle_user_command(command_input);

            if (!should_quit) {
                fputs("> ", stdout);
                fflush(stdout);
            }
        }

        for (int descriptor_index = 1; descriptor_index <= listener_count; descriptor_index++)
            if (watched_descriptors[descriptor_index].revents & POLLIN)
                server_accept_conn();
    }

    if (server_shutdown() != 0) {
        fprintf(stderr, "Failed while calling server_shutdown.\n");
        exit(EXIT_FAILURE);
    }
    exit(EXIT_SUCCESS);
}
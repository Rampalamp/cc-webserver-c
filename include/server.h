#ifndef SERVER_H
#define SERVER_H

typedef struct ServerConfiguration {
	int max_listeners;
	int max_connections;
	int max_workers;
} ServerConfiguration;

void server_init_config(ServerConfiguration *config);
int server_start_listeners(char *run_port, int *file_descriptors);
int server_listen(int *file_descriptors, int max_listeners);
int server_accept_conn();
int server_shutdown(void);
#endif

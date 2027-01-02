/*
This GrowlHackServer, expecting
REGISTER. Always reply ok. 
NOTIFY. reply ok and send message to dbus.
*/
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#ifndef _NO_FORK
#include <sys/wait.h>
#endif
#ifdef _LIBNOTIFY
#include <libnotify/notify.h>
#endif
#include "libgrowl.h"
#include "mygntp.h"
#include "param.h"

/* from libgrowl.c */
// char *gntp_get_header_value(char *value, int size, char *header_code, char *message) 
char *gntp_get_header_value(char *, int, char *, char *);

char *serverhack_format_message_ok(char *, char *);
char *serverhack_format_message_fail(char *, char *, char *);
void output_message_console(char *title, char *message, unsigned long line_number);

static int handle_connection(int new_socket, unsigned long line_number);

int get_param_mode(char *args[], int argc, char *mode);

#ifndef FALSE
#define FALSE 0
#define TRUE !FALSE
#endif
#define PORT 23053
#define MAX_BUFFER_SIZE 1024
#define NOTIFICATION_PRINTED 2

#ifdef _LIBNOTIFY
int console_mode= FALSE;
#else
/* no libnotify, console_mode= TRUE */
int console_mode= TRUE;
#endif
int show_line_number= FALSE;

/* This program looks a bit complicated and confusing, please
   refer to the documentation of the program flow at the end of this file
*/
int main(int argc, char *argv[]) {
	int server_fd, new_socket;
	struct sockaddr_in address;
	int opt = 1;
	socklen_t addrlen = sizeof(address);
	unsigned long next_line= 1;
#ifndef _NO_FORK
	pid_t pid;
#endif

	// This is for testing
	if (argc>=2) {
		if (strcmp(argv[1],"--test")==0)
			return 0;
	}

	if (console_mode==FALSE)
		console_mode= get_param_mode(argv, argc, "--console");
	if (show_line_number==FALSE)
		show_line_number= get_param_mode(argv, argc, "--set-nu");

	// Creating socket file descriptor
	if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
		perror("socket failed");
		exit(EXIT_FAILURE);
	}

	/* Allow a restart without sharing the port with another server. */
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
		perror("setsockopt");
		exit(EXIT_FAILURE);
	}
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons(PORT);

	// Binding the socket to the address
	if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
		perror("bind failed");
		exit(EXIT_FAILURE);
	}

	// Listening for incoming connections
	if (listen(server_fd, 3) < 0) {
		perror("listen");
		exit(EXIT_FAILURE);
	}

#ifdef _LIBNOTIFY
	printf("Enable _LIBNOTIFY\n");
#endif
	printf("Server listening on port %d\n", PORT);
#ifndef _NO_FORK
	fflush(stdout); /* Do not let each child flush the startup messages. */
#endif
	while (1) {
		// Accepting a connection
		if ((new_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen)) < 0) {
			perror("accept");
			continue; // Continue to accept other connections even if one fails
		}

#ifndef _NO_FORK
		// Forking a new process to handle the connection
		pid = fork();
		if (pid < 0) {
			perror("fork failed");
			close(new_socket); // Close socket in parent on fork failure
			continue; // Continue accepting connections
		}

		if (pid == 0) { /* child process */
			int result;
			close(server_fd); // Close the listening socket in the child
			result= handle_connection(new_socket, next_line);
#ifdef _DEBUG
			printf("child process to be terminated\n");
#endif
			exit(result ? NOTIFICATION_PRINTED : EXIT_SUCCESS); // Terminate child process
		} else {  /* end of child process */
			int status;
			pid_t waited;

			// Parent process
			close(new_socket); // Close the client socket in the parent
			/* Only the parent keeps the count across connections. */
			do {
				waited= waitpid(pid, &status, 0);
			} while (waited < 0 && errno == EINTR);
			if (waited < 0)
				perror("waitpid");
			else if (WIFEXITED(status) && WEXITSTATUS(status)==NOTIFICATION_PRINTED)
				++next_line;
		} /* end of child and parent process */
#else
		/* -D_NO_FORK: no fork(), handle the connection in this process so line
		   numbering keeps counting across requests */
		next_line+= (unsigned long)handle_connection(new_socket, next_line); // _NO_FORK
#endif
	} /* end of while loop */

	close(server_fd); // This line is unreachable in the current loop structure
	return 0;
}

/*
* handle one client connection: read the request, process the GNTP message,
* reply, and close the client socket. Called from the child process (fork mode)
* or directly from the main loop (-D_NO_FORK).
* Returns 1 when a numbered notification line was printed, 0 otherwise.
*/
static int handle_connection(int new_socket, unsigned long line_number)
{
	char *response;
	char tmp_message[2000];
	struct gntp_message gntp_message;
	char value[160];
	char buffer[MAX_BUFFER_SIZE]= {0};
	int valread;
	int printed= 0;
#ifdef _LIBNOTIFY
	NotifyNotification *growl_notification; /* just forward the message to dbus */
#endif

#ifdef _DEBUG
	printf("===== handle_connection: start to read =====\n");
#endif
	valread= read(new_socket, buffer, MAX_BUFFER_SIZE);
#ifdef _DEBUG
	printf("handle_connection: read %d bytes\n", valread);
#endif

	/* process REGISTER */
	strcpy(tmp_message, buffer);  /* decode_message will changed the buffer value */
	gntp_decode_message(tmp_message,&gntp_message);
#ifdef _DEBUG
	printf("GNTP message type=%d\n", gntp_message.type);
	if (gntp_message.type==GNTP_REGISTER)
		printf("The GNTP message request is REGISTER\n");
#endif
	// get Application-Name
	if (gntp_message.type==GNTP_REGISTER) {
		strcpy(tmp_message, buffer); /* get_header_value will change the buffer value */
		value[0]= '\0';
		gntp_get_header_value(value, sizeof(value), "Application-Name", tmp_message);
#ifdef _DEBUG
		printf("application name=%s\n", value);
#endif
	}

	/* process gntp messages from here */
	if (gntp_message.type==GNTP_REGISTER) {
		// reply register ok
		serverhack_format_message_ok(tmp_message, "REGISTER");
		response= tmp_message;
		send(new_socket, response, strlen(response), 0);
	} 
	else if (gntp_message.type==GNTP_NOTIFY) {
		/* process NOTIFY */
		char message_title[80], message_text[80]; 

		// reply notify ok
		serverhack_format_message_ok(tmp_message, "NOTIFY");
		response= tmp_message;
		send(new_socket, response, strlen(response), 0);

		// get msg_title and msg_text, whic is the notify title and text
		strcpy(tmp_message, buffer);  /* decode_message will changed the buffer value */
		gntp_get_header_value(message_title, sizeof(message_title), "Notification-Title", tmp_message);
		strcpy(tmp_message, buffer);
		gntp_get_header_value(message_text, sizeof(message_text), "Notification-Text", tmp_message);

		if (strcmp(message_title,"")==0)
			strcpy(message_title,"Growl Server Hack");
		if (console_mode) {
			output_message_console(message_title, message_text, line_number);
			if (show_line_number)
				printed= 1;
		}
#ifdef _LIBNOTIFY
		else {
			/* send notification to dbus */
			notify_init("growlserverhack"); /* create libnotify init */
			growl_notification= notify_notification_new( /* send notification message */
				message_title, message_text, "dialog-information");
			notify_notification_show(growl_notification, NULL);
		}
#endif
	}
	else {
		// reply fail
		serverhack_format_message_fail(tmp_message, "405", "unknown message");
		response= tmp_message;
		send(new_socket, response, strlen(response), 0);
	} /* end of processing gntp messages */

	close(new_socket); // Close the client socket
	return printed;
}

/*
*  quick hack. from reply message ok
*/
char *serverhack_format_message_ok(char *message, char *action)
{
	char text[800]; /* tmp buffer, use for return status as well */

	message[0]= '\0';
	sprintf(text, "%s %s %s%s", GNTP_VERSION, "-OK", ENCRYPTION_NONE, LINE_BREAK);
	strcat(message, text);

	sprintf(text, "%s: %s%s", "Response-Action", action, LINE_BREAK);
	strcat(message, text);

	sprintf(text, "%s: %s%s", "Origin-Software-Name", "GrowlHackServer", LINE_BREAK);
	strcat(message, text);

	return message;
}

/*
*  quick hack. from reply message fail
*/
char *serverhack_format_message_fail(char *message, char *code, char *description)
{
	char text[800]; /* tmp buffer, use for return status as well */

	message[0]= '\0';
	sprintf(text, "%s %s %s%s", GNTP_VERSION, "-ERROR", ENCRYPTION_NONE, LINE_BREAK);
	strcat(message, text);

	sprintf(text, "%s: %s%s", "Error-Code", code, LINE_BREAK);
	strcat(message, text);

	sprintf(text, "%s: %s%s", "Error-Description", description, LINE_BREAK);
	strcat(message, text);

	return message;
}

/* output to console */
void output_message_console(char *title, char *message, unsigned long line_number) {
	if (show_line_number)
		printf("%lu:<%s>[%s]\n", line_number, title, message);
	else
		printf("<%s>[%s]\n", title, message);
}

/* explanation of the program flow

-D_SERVERHACK is always enable, so remove the code, make the logic simpler

// if -D_SERVERHACK
while(1) {
	// socket server listing to a client connection.

	// fork out a child

	// child process client request 1. init 2. notify message

	// parent socket continue listing 
}

// if -D_NO_FORK, no fork(), handle_connection() is called in the server process,
// the line_count in output_message_console() keeps counting: 1, 2, 3...
// result of --console --set-nu, one request per connection:
//   1:<libgrowl>[Hello, libgrowl]
//   2:<libgrowl>[Hello, libgrowl]
//   3:<libgrowl>[Hello, libgrowl]

// if -D_LIBNOTIFY, child forward notify message to dbus
// if -D_LIBNOTIFY + console_mode=1, output message to console display

// if no libnotify, just console_mode=1, output message to console display

// for testing [--disable-serverhack] (default)
// for production --enable-serverhack, --disable-libnotify output message to console
*/
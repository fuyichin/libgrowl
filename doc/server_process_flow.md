growlnotify
=====
There are 2 calls:
1. register app name (close socket)
2. send notification (close socket)

serverhack (GrowlServerHack)
=====

server with fork
-----
The parent keeps the next console line number. It waits for the child and
advances the counter only when the child reports a numbered notification.

```
  /* with fork() */
  socket()
  listen()
  while(1) {
    new_socket= accept();
    pid= fork();

    if (pid==0) { // child
      read socket
      process message
    }
    else { // parent 
      close(new_socket);
      wait for the child and check its exit status
    }
  } // end of while, wait for new socket again

```

server without fork
-----
With `-D_NO_FORK` (`examples/GrowlServerHackNoFork`), the server calls
`handle_connection()` directly and uses its return value to update the
same counter.

```
  socket()
  listen()
  while(1) {
  ...
    new_socket= accept(); // wait for socket connection

    while(valread= read(new_socket, buffer, 1024-1)>0) { 
    	// since growlnotify only send 1 message/session, can skip this while loop

    } // end of read
    close(new_socket);  
  } // end of socket
  close(server_fd); // This line is unreachable in the current loop structure

```

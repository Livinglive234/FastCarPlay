#ifndef SRC_CONTROL_SOCKET
#define SRC_CONTROL_SOCKET

#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class Connection;

// Local control socket for phone management.
//
// A Unix stream socket that takes one command per line and answers with one
// JSON object per line. Events from the dongle (paired list, phones in range,
// connection progress, phone connected or disconnected) go to every client.
//
// Commands, as plain text or JSON ({"cmd":"connect","address":"..."}):
//   status                show dongle and phone state
//   list                  show the dongle's paired phones
//   inrange               ask which paired phones are in range
//   connect <address>     connect to that phone
//   disconnect            drop the current phone
//   forget <address>      remove that phone from the dongle's paired list
//   pair                  put the dongle in Bluetooth pairing mode
//   scan                  start connecting (same as the autoconnect setting)
//   gain main|aux <0..1>  extra gain on a stream (aux: nav prompts)
class ControlSocket
{
public:
    ControlSocket(const char *path, Connection &connection);
    ~ControlSocket();

private:
    void loop();
    void handleLine(int fd, const std::string &line);
    void broadcast(const std::string &line);
    void sendTo(int fd, const std::string &line);
    void closeClient(int fd);

    std::string _path;
    Connection &_connection;
    int _listenFd;
    int _wake[2];
    std::atomic<bool> _active;
    std::thread _thread;

    std::mutex _clientsMutex;     // guards _clients and writes to client sockets
    std::vector<int> _clients;
    std::map<int, std::string> _buffers; // loop thread only
};

#endif /* SRC_CONTROL_SOCKET */

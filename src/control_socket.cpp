#include "control_socket.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <stdexcept>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include "audio_gain.h"
#include "common/functions.h"
#include "common/json_text.h"
#include "common/logger.h"
#include "common/threading.h"
#include "protocol/connection.h"

#define CONTROL_MAX_CLIENTS 8
#define CONTROL_MAX_LINE 1024

ControlSocket::ControlSocket(const char *path, Connection &connection)
    : _path(path ? path : ""), _connection(connection), _listenFd(-1), _wake{-1, -1}, _active(false)
{
    if (_path.empty())
        return;

    sockaddr_un addr{};
    if (_path.size() >= sizeof(addr.sun_path))
        throw std::runtime_error("[Control] Socket path too long: " + _path);

    _listenFd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (_listenFd < 0)
        throw std::runtime_error(std::string("[Control] Can't create socket: ") + std::strerror(errno));

    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, _path.c_str(), sizeof(addr.sun_path) - 1);
    unlink(_path.c_str());
    // Mode 0660 from the start: a chmod after bind would leave a moment with wider access
    mode_t oldMask = umask(0117);
    int bound = ::bind(_listenFd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr));
    int bindErrno = errno;
    umask(oldMask);
    errno = bindErrno;
    if (bound != 0 || listen(_listenFd, 4) != 0)
    {
        std::string err = std::strerror(errno);
        close(_listenFd);
        throw std::runtime_error("[Control] Can't listen on " + _path + ": " + err);
    }

    if (pipe2(_wake, O_CLOEXEC | O_NONBLOCK) != 0)
    {
        std::string err = std::strerror(errno);
        close(_listenFd);
        unlink(_path.c_str());
        throw std::runtime_error("[Control] Can't create wake pipe: " + err);
    }

    _active = true;
    _connection.setEventHandler([this](const std::string &line)
                                { broadcast(line); });
    _thread = std::thread(&ControlSocket::loop, this);
    log_i("Control socket on %s", _path.c_str());
}

ControlSocket::~ControlSocket()
{
    if (!_active)
        return;

    _connection.setEventHandler(nullptr);
    _active = false;
    if (write(_wake[1], "x", 1) < 0)
        log_w("Can't wake control socket thread");
    if (_thread.joinable())
        _thread.join();

    {
        std::lock_guard<std::mutex> lock(_clientsMutex);
        for (int fd : _clients)
            close(fd);
        _clients.clear();
    }
    close(_listenFd);
    close(_wake[0]);
    close(_wake[1]);
    unlink(_path.c_str());
}

void ControlSocket::loop()
{
    setThreadName("control");

    while (_active)
    {
        std::vector<pollfd> fds;
        fds.push_back({_wake[0], POLLIN, 0});
        fds.push_back({_listenFd, POLLIN, 0});
        {
            std::lock_guard<std::mutex> lock(_clientsMutex);
            for (int fd : _clients)
                fds.push_back({fd, POLLIN, 0});
        }

        if (poll(fds.data(), fds.size(), -1) < 0)
        {
            if (errno == EINTR)
                continue;
            log_e("Control socket poll failed: %s", std::strerror(errno));
            return;
        }
        if (!_active || fds[0].revents)
            break;

        if (fds[1].revents & POLLIN)
        {
            int fd = accept4(_listenFd, nullptr, nullptr, SOCK_CLOEXEC);
            if (fd >= 0)
            {
                bool full;
                {
                    std::lock_guard<std::mutex> lock(_clientsMutex);
                    full = _clients.size() >= CONTROL_MAX_CLIENTS;
                    if (!full)
                        _clients.push_back(fd);
                }
                if (full)
                {
                    close(fd);
                    log_w("Control socket client refused, too many clients");
                }
                else
                {
                    _buffers[fd].clear();
                    log_d("Control client connected");
                    sendTo(fd, _connection.statusJson());
                    sendTo(fd, _connection.pairedListJson());
                }
            }
        }

        for (size_t i = 2; i < fds.size(); i++)
        {
            if (!fds[i].revents)
                continue;
            int fd = fds[i].fd;
            char buf[256];
            ssize_t n = read(fd, buf, sizeof(buf));
            if (n <= 0)
            {
                closeClient(fd);
                continue;
            }

            std::string &pending = _buffers[fd];
            pending.append(buf, n);
            size_t pos;
            while ((pos = pending.find('\n')) != std::string::npos)
            {
                std::string line = pending.substr(0, pos);
                pending.erase(0, pos + 1);
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                if (!line.empty())
                    handleLine(fd, line);
            }
            if (pending.size() > CONTROL_MAX_LINE)
            {
                sendTo(fd, "{\"ok\":false,\"error\":\"line too long\"}");
                closeClient(fd);
            }
        }
    }
}

void ControlSocket::handleLine(int fd, const std::string &line)
{
    std::string cmd;
    std::string address;

    if (line[0] == '{')
    {
        char buf[64];
        const uint8_t *data = reinterpret_cast<const uint8_t *>(line.data());
        if (jsonFindString(data, line.size(), "cmd", buf, sizeof(buf)))
            cmd = buf;
        if (jsonFindString(data, line.size(), "address", buf, sizeof(buf)))
            address = buf;
    }
    else
    {
        size_t space = line.find(' ');
        cmd = line.substr(0, space);
        if (space != std::string::npos)
        {
            address = line.substr(space + 1);
            address.erase(0, address.find_first_not_of(' '));
            address.erase(address.find_last_not_of(' ') + 1);
        }
    }

    log_d("Control command %s %s", cmd.c_str(), address.c_str());

    std::string err;
    bool ok = true;
    if (cmd == "status")
    {
        sendTo(fd, _connection.statusJson());
        return;
    }
    else if (cmd == "list")
    {
        sendTo(fd, _connection.pairedListJson());
        return;
    }
    else if (cmd == "inrange")
        ok = _connection.requestInRange(err);
    else if (cmd == "connect")
        ok = _connection.connectPhone(address, err);
    else if (cmd == "disconnect")
        ok = _connection.disconnectPhone(err);
    else if (cmd == "forget")
        ok = _connection.forgetPhone(address, err);
    else if (cmd == "pair")
        ok = _connection.startPairing(err);
    else if (cmd == "scan")
        ok = _connection.startConnect(err);
    else if (cmd == "gain")
    {
        // JSON: {"cmd":"gain","stream":"aux","value":0.5}; text: gain aux 0.5
        std::string stream;
        float value = -1;
        if (line[0] == '{')
        {
            char buf[16];
            const uint8_t *data = reinterpret_cast<const uint8_t *>(line.data());
            if (jsonFindString(data, line.size(), "stream", buf, sizeof(buf)))
                stream = buf;
            size_t v = line.find("\"value\":");
            if (v != std::string::npos)
                value = std::strtof(line.c_str() + v + 8, nullptr);
        }
        else
        {
            size_t space = address.find(' ');
            stream = address.substr(0, space);
            if (space != std::string::npos)
                value = std::strtof(address.c_str() + space + 1, nullptr);
        }
        // Written so NaN fails too (every comparison with NaN is false).
        if (!(value >= 0 && value <= 1) || (stream != "main" && stream != "aux"))
        {
            ok = false;
            err = "gain main|aux 0..1";
        }
        else
        {
            (stream == "main" ? AudioGain::main : AudioGain::aux).store(value);
        }
    }
    else
    {
        ok = false;
        err = "unknown command";
    }

    std::string reply = "{\"ok\":" + std::string(ok ? "true" : "false") + ",\"cmd\":" + jsonQuote(cmd);
    if (!ok)
        reply += ",\"error\":" + jsonQuote(err);
    sendTo(fd, reply + "}");
}

void ControlSocket::broadcast(const std::string &line)
{
    std::vector<int> clients;
    {
        std::lock_guard<std::mutex> lock(_clientsMutex);
        clients = _clients;
    }
    for (int fd : clients)
        sendTo(fd, line);
}

void ControlSocket::sendTo(int fd, const std::string &line)
{
    std::string out = line + "\n";
    std::lock_guard<std::mutex> lock(_clientsMutex);
    if (std::find(_clients.begin(), _clients.end(), fd) == _clients.end())
        return;
    ssize_t n = send(fd, out.data(), out.size(), MSG_DONTWAIT | MSG_NOSIGNAL);
    if (n != static_cast<ssize_t>(out.size()))
    {
        // Slow or gone: drop it. The loop sees the shutdown and closes the socket.
        log_w("Control client dropped (write failed)");
        shutdown(fd, SHUT_RDWR);
    }
}

void ControlSocket::closeClient(int fd)
{
    {
        std::lock_guard<std::mutex> lock(_clientsMutex);
        _clients.erase(std::remove(_clients.begin(), _clients.end(), fd), _clients.end());
    }
    _buffers.erase(fd);
    close(fd);
    log_d("Control client disconnected");
}

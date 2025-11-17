#include "network/tcp_server.h"
#include "network/eventloop.h"

int main()
{
    EventLoop event_loop;
    if (!event_loop.init()) {
        return 0;
    }

    TcpServer server(&event_loop);
    if (!server.init()) {
        return 0;
    }
    server.start();

    return 0;
}

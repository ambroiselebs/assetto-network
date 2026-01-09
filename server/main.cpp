#include "LanServer.hpp"
#include <iostream>
#include <signal.h>

LanServer* g_server = NULL;

void signalHandler(int signum)
{
	(void)signum;
	std::cout << "\nShutting down server..." << std::endl;
	if (g_server)
		g_server->stop();
}

int main(int argc, char** argv)
{
	if (argc != 2) {
		std::cerr << "Usage: " << argv[0] << " <port>" << std::endl;
		std::cerr << "Example: " << argv[0] << " 8888" << std::endl;
		return (1);
	}

	int port = std::atoi(argv[1]);

	if (port < 1024 || port > 65535) {
		std::cerr << "Port must be between 1024 and 65535" << std::endl;
		return (1);
	}

	LanServer server(port);
	g_server = &server;

	signal(SIGINT, signalHandler);
	signal(SIGTERM, signalHandler);

	if (!server.start()) {
		std::cerr << "Failed to start server" << std::endl;
		return (1);
	}

	std::cout << "\nVLAN Server is running!" << std::endl;
	std::cout << "Clients can connect with:" << std::endl;
	std::cout << "  sudo ./vlan-client <server_ip> " << port << std::endl;
	std::cout << "\nPress Ctrl+C to stop\n" << std::endl;

	server.run();

	std::cout << "Server stopped." << std::endl;
	return (0);
}

#include "LanClient.hpp"
#include <iostream>
#include <signal.h>

LanClient* g_client = NULL;

void signalHandler(int signum)
{
	(void) signum;
	std::cout << "\nShutting down..." << std::endl;
	if (g_client)
		g_client->stop();
}

int main(int argc, char** argv)
{
	if (argc != 3)
	{
		std::cerr << "Usage: " << argv[0]
				  << " <server_ip> <port>" << std::endl;
		std::cerr << "Example: " << argv[0]
				  << " 123.45.67.89 8888" << std::endl;
		return 1;
	}

	if (geteuid() != 0)
	{
		std::cerr << "This program must be run as root"
				  << std::endl;
		std::cerr << "Try: sudo " << argv[0]
				  << " " << argv[1] << " " << argv[2]
				  << std::endl;
		return 1;
	}

	std::string server_ip = argv[1];
	int port = std::atoi(argv[2]);

	LanClient client(server_ip, port);
	g_client = &client;

	signal(SIGINT, signalHandler);
	signal(SIGTERM, signalHandler);

	if (!client.connectToServer())
	{
		std::cerr << "Failed to connect to server"
				  << std::endl;
		return 1;
	}

	client.run();

	return 0;
}

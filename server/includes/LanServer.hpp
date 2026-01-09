#pragma once

# include <string>
# include <vector>
# include <map>
# include <sys/socket.h>
# include <netinet/in.h>

struct Client
{
	int socket_fd;
	std::string virtual_ip;
	std::string username;
	sockaddr_in addr;
};

class LanServer
{
	private:
		int							_server_fd;
		int							_port;
		std::vector<Client>			_clients;
		std::map<std::string, int>	_ip_to_client;
		int 						_next_ip;
		bool 						_running;

		std::string	generateVirtualIP();
		void		handleNewConnection();
		void		handleClientData(int client_idx);
		void		broadcastPacket(const char* data, size_t len, int sender_idx);
		void		removeClient(int client_idx);
	public:
		LanServer(int port);
		~LanServer();

		bool start();
		void run();
		void stop();
};


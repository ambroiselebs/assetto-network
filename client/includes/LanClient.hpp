#pragma once

# include <string>
# include <sys/socket.h>
# include <netinet/in.h>
# include "TunInterface.hpp"

class LanClient
{
	private:
		int			_server_socket;
		int			_tun_fd;
		std::string	_server_ip;
		int			_server_port;
		std::string	_virtual_ip;
		bool		_connected;
		bool		_running;
		TunInterface	_tun;

		bool	createTunInterface();
		bool	configureInterface();
		void	handleServerData();
		void	handleTunData();
	public:
		LanClient(const std::string& server_ip, int port);
		~LanClient();

		bool	connectToServer();
		void	disconnect();
		void	run();
		void	stop();
};


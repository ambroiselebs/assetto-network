#include "LanClient.hpp"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>

LanClient::LanClient(const std::string& server_ip, int port) : _server_socket(-1), _tun_fd(-1),
	  															_server_ip(server_ip), _server_port(port),
	  															_connected(false), _running(false)
{
}

LanClient::~LanClient() {
	disconnect();
}

bool LanClient::connectToServer() {
	_server_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (_server_socket < 0)
	{
		std::cerr << "Socket creation failed" << std::endl;
		return false;
	}

	struct sockaddr_in server_addr;
	std::memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(_server_port);

	if (inet_pton(AF_INET, _server_ip.c_str(), &server_addr.sin_addr) <= 0) {
		std::cerr << "Invalid address" << std::endl;
		return false;
	}

	if (connect(_server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
		std::cerr << "Connection to server failed"
				  << std::endl;
		return false;
	}

	char ip_buffer[32];
	int received = recv(_server_socket, ip_buffer, sizeof(ip_buffer) - 1, 0);
	if (received > 0) {
		ip_buffer[received] = '\0';
		_virtual_ip = ip_buffer;
		std::cout << "Assigned virtual IP: "
				  << _virtual_ip << std::endl;
	}

	_connected = true;
	return true;
}

bool LanClient::createTunInterface()
{
	_tun_fd = _tun.createInterface();

	if (_tun_fd < 0)
		return false;
	if (!_tun.setIP(_virtual_ip, "255.255.255.0"))
		return false;
	if (!_tun.bringUp())
		return false;
	return true;
}

void LanClient::handleServerData() {
	char buffer[2048];
	int received = recv(_server_socket, buffer, sizeof(buffer), 0);

	if (received <= 0) {
		std::cerr << "Server disconnected" << std::endl;
		_running = false;
		return;
	}
	write(_tun_fd, buffer, received);
}

void LanClient::handleTunData() {
	char buffer[2048];
	int received = read(_tun_fd, buffer, sizeof(buffer));

	if (received <= 0)
		return;
	send(_server_socket, buffer, received, 0);
}

void LanClient::run() {
	if (!_connected) {
		std::cerr << "Not connected to server" << std::endl;
		return;
	}

	if (!createTunInterface()) {
		std::cerr << "Failed to create TUN interface"
				  << std::endl;
		return;
	}

	_running = true;
	std::cout << "VLAN client running..." << std::endl;
	std::cout << "You are now in the virtual LAN!"
			  << std::endl;

	fd_set read_fds;

	while (_running)
	{
		FD_ZERO(&read_fds);
		FD_SET(_server_socket, &read_fds);
		FD_SET(_tun_fd, &read_fds);

		int max_fd = (_server_socket > _tun_fd) ? _server_socket : _tun_fd;
		int activity = select(max_fd + 1, &read_fds, NULL, NULL, NULL);

		if (activity < 0) {
			std::cerr << "Select error" << std::endl;
			break;
		}
		if (FD_ISSET(_server_socket, &read_fds))
			handleServerData();
		if (FD_ISSET(_tun_fd, &read_fds))
			handleTunData();
	}
}

void LanClient::stop() {
	_running = false;
}

void LanClient::disconnect() {
	if (_server_socket >= 0) {
		close(_server_socket);
		_server_socket = -1;
	}
	if (_tun_fd >= 0) {
		close(_tun_fd);
		_tun_fd = -1;
	}

	_connected = false;
}

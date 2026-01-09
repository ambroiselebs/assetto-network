#include "LanServer.hpp"
#include <iostream>
#include <unistd.h>
#include <cstring>
#include <arpa/inet.h>
#include <sys/select.h>
#include <sstream>

LanServer::LanServer(int port) : _server_fd(-1), _port(port), _next_ip(2), _running(false)
{}

LanServer::~LanServer() {
	if (this->_server_fd >= 0)
		close(this->_server_fd);

	for (size_t i = 0; i < this->_clients.size(); i++)
		close(this->_clients[i].socket_fd);
}

std::string LanServer::generateVirtualIP() {
	std::ostringstream oss;
	oss << "10.0.0." << this->_next_ip++;
	return (oss.str());
}

bool LanServer::start() {
	this->_server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (this->_server_fd < 0) {
		std::cerr << "Socket creation failed" << std::endl;
		return (false);
	}

	int opt = 1;
	setsockopt(this->_server_fd, SOL_SOCKET, SO_REUSEADDR,
			   &opt, sizeof(opt));

	struct sockaddr_in addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = INADDR_ANY;
	addr.sin_port = htons(this->_port);

	if (bind(this->_server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
		std::cerr << "Bind failed" << std::endl;
		return (false);
	}

	if (listen(this->_server_fd, 10) < 0) {
		std::cerr << "Listen failed" << std::endl;
		return (false);
	}

	std::cout << "VLAN Server started on port "
			  << this->_port << std::endl;
	std::cout << "Waiting for clients..." << std::endl;
	return (true);
}

void LanServer::handleNewConnection() {
	struct sockaddr_in client_addr;
	socklen_t addr_len = sizeof(client_addr);

	int client_fd = accept(this->_server_fd, (struct sockaddr*)&client_addr, &addr_len);

	if (client_fd < 0) {
		std::cerr << "Accept failed" << std::endl;
		return;
	}

	Client new_client;
	new_client.socket_fd = client_fd;
	new_client.virtual_ip = generateVirtualIP();
	new_client.addr = client_addr;
	new_client.username = "";

	char real_ip[INET_ADDRSTRLEN];
	inet_ntop(AF_INET, &client_addr.sin_addr,
			  real_ip, INET_ADDRSTRLEN);

	std::cout << "\n=== New Client Connected ===" << std::endl;
	std::cout << "Real IP: " << real_ip << std::endl;
	std::cout << "Assigned Virtual IP: " << new_client.virtual_ip << std::endl;
	std::cout << "Total clients: " << (this->_clients.size() + 1) << std::endl;

	send(client_fd, new_client.virtual_ip.c_str(),
		 new_client.virtual_ip.length(), 0);

	this->_clients.push_back(new_client);
	this->_ip_to_client[new_client.virtual_ip] = this->_clients.size() - 1;
}

void LanServer::handleClientData(int client_idx) {
	char buffer[2048];
	int received = recv(this->_clients[client_idx].socket_fd,
					   buffer, sizeof(buffer), 0);

	if (received <= 0) {
		std::cout << "\n=== Client Disconnected ===" << std::endl;
		std::cout << "Virtual IP: " << this->_clients[client_idx].virtual_ip << std::endl;
		std::cout << "Remaining clients: " << (this->_clients.size() - 1) << std::endl;
		removeClient(client_idx);
		return;
	}

	/* std::cout << "Packet from " << this->_clients[client_idx].virtual_ip
			  << " (" << received << " bytes) -> Broadcasting"
			  << std::endl; */

	broadcastPacket(buffer, received, client_idx);
}

void LanServer::broadcastPacket(const char* data, size_t len, int sender_idx) {
	int sent_count = 0;

	for (size_t i = 0; i < this->_clients.size(); i++) {
		if ((int)i != sender_idx) {
			ssize_t sent = send(this->_clients[i].socket_fd,
							   data, len, 0);
			if (sent > 0)
				sent_count++;
		}
	}

	if (sent_count > 0) {
		std::cout << "  -> Broadcasted to " << sent_count
				  << " client(s)" << std::endl;
	}
}

void LanServer::removeClient(int client_idx)
{
	std::string ip = this->_clients[client_idx].virtual_ip;

	close(this->_clients[client_idx].socket_fd);
	this->_clients.erase(this->_clients.begin() + client_idx);
	this->_ip_to_client.erase(ip);

	this->_ip_to_client.clear();
	for (size_t i = 0; i < this->_clients.size(); i++) {
		this->_ip_to_client[this->_clients[i].virtual_ip] = i;
	}
}

void LanServer::run() {
	this->_running = true;
	fd_set read_fds;

	while (this->_running) {
		FD_ZERO(&read_fds);
		FD_SET(this->_server_fd, &read_fds);
		int max_fd = this->_server_fd;

		for (size_t i = 0; i < this->_clients.size(); i++) {
			FD_SET(this->_clients[i].socket_fd, &read_fds);
			if (this->_clients[i].socket_fd > max_fd)
				max_fd = this->_clients[i].socket_fd;
		}

		int activity = select(max_fd + 1, &read_fds,
							NULL, NULL, NULL);

		if (activity < 0) {
			if (this->_running)
				std::cerr << "Select error" << std::endl;
			break;
		}

		if (FD_ISSET(this->_server_fd, &read_fds))
			handleNewConnection();

		for (int i = this->_clients.size() - 1; i >= 0; i--) {
			if (FD_ISSET(this->_clients[i].socket_fd, &read_fds))
				handleClientData(i);
		}
	}
}

void LanServer::stop() {
	this->_running = false;
}

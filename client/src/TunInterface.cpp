#include "TunInterface.hpp"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <net/if.h>
#include <linux/if_tun.h>
#include <arpa/inet.h>
#include <sstream>

TunInterface::TunInterface() : _fd(-1), _dev_name("") {}

TunInterface::~TunInterface() {
	if (this->_fd >= 0)
		close(this->_fd);
}

int	TunInterface::createInterface() {
	this->_fd = open("/dev/net/tun", O_RDWR);
	if (this->_fd < 0) {
		std::cerr << "Cannot open /dev/net/tun" << std::endl;
		std::cerr << "Run: sudo mkdir -p /dev/net && "
				  << "sudo mknod /dev/net/tun c 10 200"
				  << std::endl;
		return (-1);
	}

	struct ifreq ifr;
	std::memset(&ifr, 0, sizeof(ifr));

	ifr.ifr_flags = IFF_TUN | IFF_NO_PI;
	strncpy(ifr.ifr_name, "vlan%d", IFNAMSIZ);

	if (ioctl(this->_fd, TUNSETIFF, (void*)&ifr) < 0) {
		std::cerr << "ioctl TUNSETIFF failed" << std::endl;
		close(this->_fd);
		this->_fd = -1;
		return (-1);
	}

	this->_dev_name = ifr.ifr_name;
	std::cout << "TUN interface created: "
			  << this->_dev_name << std::endl;

	return (this->_fd);
}

bool TunInterface::setIP(const std::string& ip, const std::string& netmask) {
	int sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock < 0)
		return (false);

	struct ifreq ifr;
	std::memset(&ifr, 0, sizeof(ifr));
	strncpy(ifr.ifr_name, this->_dev_name.c_str(), IFNAMSIZ);

	struct sockaddr_in* addr = (struct sockaddr_in*)&ifr.ifr_addr;
	addr->sin_family = AF_INET;
	inet_pton(AF_INET, ip.c_str(), &addr->sin_addr);

	if (ioctl(sock, SIOCSIFADDR, &ifr) < 0) {
		std::cerr << "Failed to set IP address" << std::endl;
		close(sock);
		return (false);
	}

	inet_pton(AF_INET, netmask.c_str(), &addr->sin_addr);
	if (ioctl(sock, SIOCSIFNETMASK, &ifr) < 0) {
		std::cerr << "Failed to set netmask" << std::endl;
		close(sock);
		return (false);
	}

	close(sock);
	std::cout << "IP configured: " << ip
			  << " netmask " << netmask << std::endl;
	return (true);
}

bool TunInterface::bringUp() {
	int sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock < 0)
		return (false);

	struct ifreq ifr;
	std::memset(&ifr, 0, sizeof(ifr));
	strncpy(ifr.ifr_name, this->_dev_name.c_str(), IFNAMSIZ);

	if (ioctl(sock, SIOCGIFFLAGS, &ifr) < 0) {
		close(sock);
		return (false);
	}

	ifr.ifr_flags |= IFF_UP | IFF_RUNNING;

	if (ioctl(sock, SIOCSIFFLAGS, &ifr) < 0) {
		std::cerr << "Failed to bring interface up" << std::endl;
		close(sock);
		return (false);
	}

	close(sock);
	std::cout << "Interface " << this->_dev_name
			  << " is UP" << std::endl;
	return (true);
}

int TunInterface::getFd() const {
	return (this->_fd);
}

std::string TunInterface::getDevName() const {
	return (this->_dev_name);
}

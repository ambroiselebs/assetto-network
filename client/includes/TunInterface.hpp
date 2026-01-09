#pragma once

# include <string>

class TunInterface
{
	private:
		int			_fd;
		std::string	_dev_name;
	public:
		TunInterface();
		~TunInterface();

		int			createInterface();
		bool		setIP(const std::string& ip, const std::string& netmask);
		bool		bringUp();
		int			getFd() const;
		std::string	getDevName() const;
};

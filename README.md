# Assetto Network

## Description

Assetto Network is a C++ Virtual LAN (VLAN) system that creates a virtual local area network between multiple remote machines. The project uses TUN interfaces to create virtual network interfaces and allows connected clients to communicate as if they were on the same local network.

**Project Origin**: This project was initially created to play Assetto Corsa with friends over LAN without being on the same physical network (hence the name "Assetto" Network). However, it works with any game or application that supports LAN multiplayer.

## Author

**ambroiselebs**

## Purpose

This project allows you to:
- Play LAN games with friends without being on the same physical network
- Originally created for Assetto Corsa, but works with all games supporting LAN (Minecraft, Counter-Strike, Age of Empires, etc.)
- Create a virtual private network between multiple remote machines
- Simulate a local network over the Internet
- Establish private network communication between multiple clients via a central server
- Learn how TUN/TAP interfaces and virtual networks work

## Architecture

The project consists of two parts:

### Server (LanServer)
- Listens for client connections on a specified port
- Automatically assigns a virtual IP address to each client (10.0.0.x)
- Broadcasts network packets between all connected clients
- Handles client connections and disconnections

### Client (LanClient)
- Connects to the remote server
- Creates a virtual network interface (tun0)
- Receives a virtual IP address from the server
- Routes network traffic through the server to communicate with other clients

## Prerequisites

- **Operating System**: Linux (tested on Ubuntu/Debian/WSL2)
- **Compiler**: g++ with C++11 support or higher
- **Privileges**: Root access (sudo) required to create TUN interfaces
- **Libraries**: Standard Linux system libraries

## Compilation

### Compile the server
```bash
cd server
make
```

### Compile the client
```bash
cd client
make
```

## Usage

### 1. Start the server

On the machine that will act as the server:

```bash
cd server
./vlan-server <port>
```

**Example**:
```bash
./vlan-server 8888
```

The server will display connection information and wait for clients.

### 2. Connect clients

On each client machine (requires root privileges):

```bash
cd client
sudo ./vlan-client <server_ip_address> <port>
```

**Example**:
```bash
sudo ./vlan-client 123.45.67.89 8888
```

### 3. Verify the connection

Once connected, the client should receive a virtual IP address (10.0.0.x).

You can verify the created interface with:
```bash
ip addr show tun0
```

To test connectivity with another client:
```bash
ping 10.0.0.2
```

## Complete Usage Example

### Scenario: 3 machines want to play over LAN

**Machine 1 (Server)**:
```bash
cd server
./vlan-server 8888
```

**Machine 2 (Client 1)**:
```bash
cd client
sudo ./vlan-client <machine_1_ip> 8888
# Receives IP 10.0.0.1
```

**Machine 3 (Client 2)**:
```bash
cd client
sudo ./vlan-client <machine_1_ip> 8888
# Receives IP 10.0.0.2
```

All three machines can now communicate via 10.0.0.x IPs as if they were on the same local network.

## Stopping the server/client

Use `Ctrl+C` to properly stop the server or client.

## Network Configuration

- **Virtual network**: 10.0.0.0/24
- **First IP assigned**: 10.0.0.1
- **Netmask**: 255.255.255.0
- **Created interface**: tun0 (on clients)

## Ports

The server listens on the port you specify (recommended: between 1024 and 65535).

**Note**: Make sure this port is open in your firewall if you're connecting remote clients.

## Known Limitations

- Works only on Linux
- Requires root privileges on client machines
- Server does not require root privileges
- No encryption of communications (use on trusted networks)

## Troubleshooting

### "This program must be run as root"
The client must be run with sudo to create the TUN interface.

### "Failed to connect to server"
- Verify that the server is running
- Check the IP address and port
- Check that the port is not blocked by a firewall

### "Failed to create TUN interface"
- Check that the TUN module is loaded: `lsmod | grep tun`
- If needed, load it: `sudo modprobe tun`

## License

Project developed for educational purposes.

## Contribution

To report bugs or suggest improvements, contact the author.

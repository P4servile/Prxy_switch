#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <cstddef>
#include <netinet/in.h>
#include <ratio>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

#include <chrono>
#include <cstring>
#include <mutex>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

constexpr int MAX_ms = 200;

struct Proxyrez{
	std::string type;
	std::string ip;
	int port;
	double ms;
};

struct Proxenty{
	std::string ip;
	int port;
};

std::mutex rez_mutex;
std::vector<Proxyrez> results;

int connect_with_timeout(const std::string& ip, int port){
	int sock = socket(AF_INET, SOCK_STREAM, 0);
if(sock < 0){return -1;}
	
	timeval tv{};
	tv.tv_sec = MAX_ms / 1000;
	tv.tv_usec = (MAX_ms % 1000) * 1000;
setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);

if(inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1){
	close(sock);
	return -1;
	}

if(connect(sock, (sockaddr*)&addr, sizeof(addr)) < 0){
	close(sock);
	return -1;
	}

	return sock;
}

bool testsocks_5(const std::string& ip, int port, double& ms){
	auto start = std::chrono::high_resolution_clock::now();

	int sock = connect_with_timeout(ip, port);
if(sock < 0){return false;}

	unsigned char gresp[2];
	unsigned char rep[10];
	unsigned char greet[] = {0x05, 0x01, 0x00};
	unsigned char req[] = { 0x05, 0x01, 0x00, 0x01, 1, 1, 1, 1, 0x01, 0xBB};

if(send(sock, greet, sizeof(greet), 0) != sizeof(greet)){
		goto fail;
	}

if (recv(sock, gresp, 2, 0) != 2 || gresp[1] != 0x00){
		goto fail;
	}


if(send(sock, req, sizeof(req), 0) != sizeof(req)){
		goto fail;
	}

if(recv(sock, rep, sizeof(rep), 0) < 2 || rep[1] != 0x00){
		goto fail;
	}


	{
	auto end = std::chrono::high_resolution_clock::now();
	ms = std::chrono::duration<double, std::milli>(end - start).count();
	}

if(ms > MAX_ms){
	close(sock);
return false;
	}

close(sock);
	return true;

fail: 
	close(sock);
	return false;
}


bool testsocks_4(const std::string& ip, int port, double& ms){
	auto start = std::chrono::high_resolution_clock::now();
	int sock = connect_with_timeout(ip, port);

if(sock < 0){return false;}
	unsigned char req[] = { 0x04, 0x01, 0x01, 0xBB, 1, 1, 1, 1, 0x00};

if(send(sock, req, sizeof(req), 0) != sizeof(req)){goto fail;}

	unsigned char rep[8];
if(recv(sock, rep, sizeof(rep), 0) != 8 || rep[1] != 0x5A){goto fail;}

	{
	auto end = std::chrono::high_resolution_clock::now();
	ms = std::chrono::duration<double, std::milli>(end - start).count();
		}

if(ms > MAX_ms){
	close(sock);
return false;
	}
	close(sock);
	return true;

fail: 
	close(sock);
	return false;
}

void multi_test(const std::string& ip, int port){
	double ms;
if(testsocks_5(ip, port, ms)){
	std::lock_guard<std::mutex> lock(rez_mutex);
	results.push_back({"socks5", ip, port, ms});
}
/*
if(testsocks_4(ip, port, ms)){
	std::lock_guard<std::mutex> lock(rez_mutex);
	results.push_back({"socks4", ip, port, ms});
	}
*/
}

std::vector<Proxenty> load(const std::string& file){
	std::vector<Proxenty> out;
	std::ifstream in(file);
	std::string line;

while(std::getline(in, line)){
	auto pos = line.find(':');
if(pos == std::string::npos){continue;}
	
	Proxenty p;
	p.ip = line.substr(0, pos);
	p.port = std::stoi(line.substr(pos +1));
	out.push_back(p);
		}
return out;
}

int main(){
	constexpr size_t MAX_Thread = 8;
	std::vector<std::thread> pxy_thr;
	auto socks5 = load("socks5.txt");

for(const auto& entry : socks5){
	pxy_thr.emplace_back(multi_test, entry.ip, entry.port);

if(pxy_thr.size() >= MAX_Thread){
    for(auto& t : pxy_thr){
	t.join();
	}
	pxy_thr.clear();
    
		}
	}

for(auto& t : pxy_thr){
	t.join();
	}
	pxy_thr.clear();

std::sort(results.begin(), results.end(), [](const Proxyrez& a, const Proxyrez& b){
	  return a.ms > b.ms;
	});

/*	
auto socks4 = load("socks4.txt");
if(results.empty()){

for(const auto& entry : socks4){
	pxy_thr.emplace_back(multi_test, entry.ip, entry.port);

if(pxy_thr.size() >= MAX_Thread){
for(auto& t : pxy_thr){
    t.join();
	}
   pxy_thr.clear();
	}
		}
for(auto& t : pxy_thr){
	t.join();
		}
	}
*/
for(auto& r : results){
	std::cout << r.type << " " << r.ip << " " << r.port << " " << r.ms << "\n";
	}

	return 0;
}

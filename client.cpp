// ******************* 2026-06-26 ************************* //          /
//                                                          //  ---     |
// Author: Guilherme Rissi /  https://github.com/glrmrissi  //          |
//                                                          //          |
// Client                                                   //  ---     |
//                                                          //          |
// ******************************************************** //          |

#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <unistd.h>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

#include "dotenv.h"
#include "logger/logger.h"

std::vector<char> load_image(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        Logger::getInstance().log(LogLevel::ERR, "Failed to open image file: " + filename);
        return {};
    }
    
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<char> buffer(size);
    if (file.read(buffer.data(), size)) {
        return buffer;
    }
    return {};
}

int main() {
    dotenv::init();

    std::string server_ip = [] {
        const char* v = std::getenv("SERVER_IP");
        return v ? v : "127.0.0.1";
    }();
    std::string port = [] {
        const char* v = std::getenv("CLIENT_PORT");
        return v ? v : "33423";
    }();

    int sockfd;
    struct addrinfo hints, *servinfo, *p;
    int rv;
    char s[INET6_ADDRSTRLEN];

    std::vector<char> image_data = load_image("assets/test.png");
    if (image_data.empty()) {
        Logger::getInstance().log(LogLevel::ERR, "Could not load image data. Aborting client execution.");
        return 1;
    }

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;     // IPv4 and IPv6
    hints.ai_socktype = SOCK_STREAM; // TCP

    if ((rv = getaddrinfo(server_ip.c_str(), port.c_str(), &hints, &servinfo)) != 0) {
        std::string err_msg = "getaddrinfo error: " + std::string(gai_strerror(rv));
        Logger::getInstance().log(LogLevel::ERR, err_msg);
        return 1;
    }

    for(p = servinfo; p != NULL; p = p->ai_next) {
        if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1) {
            continue;
        }

        if (connect(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
            close(sockfd);
            continue;
        }
        break;
    }

    if (p == NULL) {
        Logger::getInstance().log(LogLevel::ERR, "Client failed to connect to the server.");
        freeaddrinfo(servinfo);
        return 2;
    }

    inet_ntop(p->ai_family, p->ai_family == AF_INET ? 
              (void*)&(((struct sockaddr_in*)p->ai_addr)->sin_addr) : 
              (void*)&(((struct sockaddr_in6*)p->ai_addr)->sin6_addr), 
              s, sizeof s);
    
    Logger::getInstance().log(LogLevel::INFO, "Connected to server at " + std::string(s));
    freeaddrinfo(servinfo); // struct no longer needed

    Logger::getInstance().log(LogLevel::INFO, "Sending image payload (" + std::to_string(image_data.size()) + " bytes)...");

    // STEP 1: stream image bytes
    size_t total_sent = 0;
    while (total_sent < image_data.size()) {
        ssize_t bytes_sent = send(sockfd, image_data.data() + total_sent, image_data.size() - total_sent, 0);
        if (bytes_sent == -1) {
            Logger::getInstance().log(LogLevel::ERR, "Error occurred while transmitting payload data.");
            close(sockfd);
            return 1;
        }
        total_sent += bytes_sent;
    }

    // STEP 2: partial half-close (shutdown write channel)
    // signal EOF to server. This breaks the server's recv loop, allowing it to start encryption
    shutdown(sockfd, SHUT_WR); 
    Logger::getInstance().log(LogLevel::INFO, "Payload sent. Awaiting encrypted Base64 string response...");

    // STEP 3: receive response stream
    char buf[1024];
    std::string response_data = "";
    ssize_t numbytes;

    while ((numbytes = recv(sockfd, buf, sizeof(buf) - 1, 0)) > 0) {
        buf[numbytes] = '\0';
        response_data += buf;
    }

    if (numbytes == -1) {
        Logger::getInstance().log(LogLevel::ERR, "Error occurred while receiving server response.");
    } else {
        Logger::getInstance().log(LogLevel::INFO, "Response successfully received from server.");
        std::cout << "\n[Encrypted Base64 Output From Server]:\n" << response_data << std::endl;
    }

    close(sockfd);
    return 0;
}
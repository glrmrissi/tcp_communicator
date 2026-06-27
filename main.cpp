// ******************* 2026-06-25 ************************* //          P
//                                                          //  ---     |
// Author: Guilherme Rissi /  https://github.com/glrmrissi  //          |
//                                                          //          |
// Server                                                   //  ---     |
//                                                          //          |
// ******************************************************** //          /

#include <iostream>
#include <vector>
#include <stdlib.h>
#include <memory>
#include <string>
#include <unistd.h>
#include <errno.h>
#include <cstring>

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <signal.h>

#include "dotenv.h" 
#include "logger/logger.h"
#include "crypto/crypto.h"

void sigchld_handler(int s) {
    (void)s; 
    int saved_errno = errno;
    while(waitpid(-1, NULL, WNOHANG) > 0);
    errno = saved_errno;
}

inline std::string get_port() {
    const char* port = std::getenv("PORT");
    return port ? port : "33423";
}

inline std::string get_secret_key() {
    const char* secret_key = std::getenv("SECRET_KEY");
    return secret_key ? secret_key : "DEFAULT_SECRET_PLS_CHANGE_ME";
}

// IPV4 and IPV6 address parser
void *get_in_addr(struct sockaddr *sa) {
    if (sa->sa_family == AF_INET) {
        return &(((struct sockaddr_in*)sa)->sin_addr);
    }
    return &(((struct sockaddr_in6*)sa)->sin6_addr);
}

int main() {
    dotenv::init(); 

    int sockfd = -1, new_fd;
    
    struct addrinfo hints, *servinfo = nullptr, *p = nullptr; 
    struct sockaddr_storage their_sock; 

    struct sigaction sa;

    int yeah = 1;
    char s[INET6_ADDRSTRLEN];
    int rv;
    
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if ((rv = getaddrinfo(NULL, get_port().c_str(), &hints, &servinfo)) != 0) {
        std::string err_msg = "getaddrinfo error: " + std::string(gai_strerror(rv));
        Logger::getInstance().log(LogLevel::ERR, err_msg);
        return 1;
    }

    // loop through all the results and bind to the first we can
    for (p = servinfo; p != NULL; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == -1) {
            continue;
        }

        if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yeah, sizeof(int)) == -1) {
            Logger::getInstance().log(LogLevel::ERR, "Error on setsockopt");
            close(sockfd);
            freeaddrinfo(servinfo);
            return 1;
        }

        if (bind(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
            close(sockfd);
            continue;
        }

        break; 
    }

    if (p == NULL) {
        Logger::getInstance().log(LogLevel::ERR, "Server failed to bind to any address");
        if (servinfo) freeaddrinfo(servinfo);
        return 1;
    }

    freeaddrinfo(servinfo); 

    if (listen(sockfd, 10) == -1) {
        Logger::getInstance().log(LogLevel::ERR, "Error on listen");
        return 1;
    }

    // reap all dead processes safely
    sa.sa_handler = sigchld_handler; 
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        Logger::getInstance().log(LogLevel::ERR, "Error on sigaction");
        return 1;
    }

    Logger::getInstance().log(LogLevel::INFO, std::string("Server running and waiting connections on port ") + get_port() + "...");

    while(1) {
        socklen_t sin_size = sizeof their_sock;
        new_fd = accept(sockfd, (struct sockaddr *)&their_sock, &sin_size);
        if (new_fd == -1) {
            continue;
        }

        inet_ntop(their_sock.ss_family, get_in_addr((struct sockaddr *)&their_sock), s, sizeof s);
        Logger::getInstance().log(LogLevel::INFO, "Connection accepted from " + std::string(s));

        if (!fork()) { 
            close(sockfd); 

            std::vector<char> received_buffer;
            char rx_buf[1024];
            ssize_t numbytes;

            Logger::getInstance().log(LogLevel::INFO, "Receiving image stream data from client...");

            // read incoming stream chunks until client signals shutdown
            while ((numbytes = recv(new_fd, rx_buf, sizeof(rx_buf), 0)) > 0) {
                received_buffer.insert(received_buffer.end(), rx_buf, rx_buf + numbytes);
            }

            if (numbytes == -1) {
                Logger::getInstance().log(LogLevel::ERR, "Error reading payload data from socket.");
                close(new_fd);
                exit(1);
            }

            Logger::getInstance().log(LogLevel::INFO, "Payload completely received. bytes: " + std::to_string(received_buffer.size()));

            if (!received_buffer.empty()) {
                // handle cryptographic transformation via module interface
                std::string secret_key = get_secret_key().c_str();
                std::string base64_result = encrypt_base64(received_buffer, secret_key);

                if (!base64_result.empty()) {
                    // stream cipher text back to the client
                    size_t total_sent = 0;
                    size_t msg_len = base64_result.length();
                    
                    while (total_sent < msg_len) {
                        ssize_t bytes_sent = send(new_fd, base64_result.c_str() + total_sent, msg_len - total_sent, 0);
                        if (bytes_sent == -1) {
                            Logger::getInstance().log(LogLevel::ERR, "Failed to transmit payload back to client.");
                            break;
                        }
                        total_sent += bytes_sent;
                    }
                    Logger::getInstance().log(LogLevel::INFO, "Ciphertext returned successfully.");
                } else {
                    Logger::getInstance().log(LogLevel::ERR, "Encryption routine returned an empty buffer.");
                }
            } else {
                Logger::getInstance().log(LogLevel::WARNING, "Received empty buffer block from client.");
            }

            close(new_fd);
            exit(0);       
        }
        
        close(new_fd); 
    }

    return 0;
}
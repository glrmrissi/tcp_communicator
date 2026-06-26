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

#include <openssl/evp.h>
#include <openssl/buffer.h>
#include <openssl/rand.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <signal.h>

#include "logger/logger.h"

#define PORT = "33423"
#define BACKLOG = 10

std::string encrypt_base64(const std::vector<char>& image_data, const std::string& key) {
    Logger::getInstance().log(LogLevel::DEBUG, "Encrypting...");

    unsigned char aes_key[32];
    std::memset(aes_key, 0, sizeof(aes_key));
    std::memcpy(aes_key, key.data(), std::min(key.size(), sizeof(aes_key)));

    unsigned char iv[16];
    if(RAND_bytes(iv, sizeof(iv)) != 1) {
        Logger::getInstance().log(LogLevel::ERR, "Error generating iv encryptation");
        return "";
    }

    std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
    if (!ctx) return "";

    if (EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_cbc(), nullptr, aes_key, iv) != 1) {
        Logger::getInstance().log(LogLevel::ERR, "Error when initialing cipherer AES.");
        return "";
    }

    std::vector<unsigned char> ciphertext(image_data.size() + EVP_MAX_BLOCK_LENGTH);
    int len = 0;
    int ciphertext_len = 0;

    if (EVP_EncryptUpdate(ctx.get(), ciphertext.data(), &len, reinterpret_cast<const unsigned char*>(image_data.data()), image_data.size()) != 1) {
        return "";
    }
    ciphertext_len = len;

    if (EVP_EncryptFinal_ex(ctx.get(), ciphertext.data() + len, &len) != 1) {
        return "";
    }
    ciphertext_len += len;
    ciphertext.resize(ciphertext_len);

    std::vector<unsigned char> iv_plus_ciphertext;
    iv_plus_ciphertext.insert(iv_plus_ciphertext.end(), iv, iv + sizeof(iv));
    iv_plus_ciphertext.insert(iv_plus_ciphertext.end(), ciphertext.begin(), ciphertext.end());

    Logger::getInstance().log(LogLevel::INFO, "Criptography done. Coding to Base64...");

    std::unique_ptr<BIO, decltype(&BIO_free_all)> b64(BIO_new(BIO_f_base64()), BIO_free_all);
    BIO* bio_mem = BIO_new(BIO_s_mem());
    BIO_push(b64.get(), bio_mem);

    BIO_set_flags(b64.get(), BIO_FLAGS_BASE64_NO_NL);

    BIO_write(b64.get(), iv_plus_ciphertext.data(), iv_plus_ciphertext.size());
    BIO_flush(b64.get());

    BUF_MEM* buffer_ptr;
    BIO_get_mem_ptr(b64.get(), &buffer_ptr);

    std::string base64_result(buffer_ptr->data, buffer_ptr->length);
    return base64_result;
}

void sigchld_handler(int s) {
    int saved_errno = errno;
    while(waitpid(-1, NULL, WNOHANG) > 0);
    errno = saved_errno;
}

// IPV4 and IPV6 
void *get_in_addr(struct sockaddr *sa) {
    if (sa-> sa_family == AF_INET) {
        return &(((struct sockaddr_in*)sa)-> sin_addr);
    }

    return &(((struct sockaddr_in6*)sa)-> sin6_addr);
}

int main(int argc, char** argv) {
    int sockfd, new_fd;
    
    struct addrinfo hints, *servinfo, *p; // infos of address
    struct sockaddr_storage their_sock; // literally just storage informations

    socklen_t, sin_size;

    struct sigaction sa;

    int yeah = 1;
    char s[INET6_ADDRSTRLEN];
    int rv;
    
    memset(&hints, 0, sizeof hints);
    
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if ((rv = getaddrinfo(NULL, PORT, &hints, &servinfo)) != 0) {
        fprintf(stderr, "getaddrinfo: %s\n",
        gai_strerror(rv));
        
        return 1;
    }

    // implement................................................................ : (


    // Encryptation, later i gonna implement this to socket, for now is this.
    // std::vector<char> test_image_data = {'H', 'e', 'l', 'l', 'o', 'W', 'o', 'r', 'l', 'd', '1', '2', '3'}; // Just mock data okay? SO U NEED TO IMPLEMENT .env SUPPORT! TODO:
    // std::string secret_key = "MY_SECRET_KEY_BLA_BLE_BLU"; // Same thing, if u want this scalable do u need implement this support!!! TODO:
    
    // std::string final_result = encrypt_base64(test_image_data, secret_key);
    // std::cout << "\n[Rusult good to receive socket]:\n" << final_result << "\n" << std::endl;
    
    Logger::getInstance().log(LogLevel::INFO, "Waiting connection in port 12012...");
    
    return 0;
}

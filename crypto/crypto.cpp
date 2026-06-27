// ******************* 2026-06-26 ************************* //          |
//                                                          //  ---     |
// Author: Guilherme Rissi /  https://github.com/glrmrissi  //          |
//                                                          //          |
// Crypto                                                   //  ---     |
//                                                          //          |
// ******************************************************** //          |

#include "crypto.h"
#include "../logger/logger.h"

#include <openssl/evp.h>
#include <openssl/buffer.h>
#include <openssl/rand.h>
#include <cstring>
#include <algorithm>
#include <memory>

std::string encrypt_base64(const std::vector<char>& image_data, const std::string& key) {
    Logger::getInstance().log(LogLevel::INFO, "Encrypting...");

    unsigned char aes_key[32];
    std::memset(aes_key, 0, sizeof(aes_key));
    std::memcpy(aes_key, key.data(), std::min(key.size(), sizeof(aes_key)));

    unsigned char iv[16];
    if(RAND_bytes(iv, sizeof(iv)) != 1) {
        Logger::getInstance().log(LogLevel::ERR, "Error generating iv encryption");
        return "";
    }

    std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
    if (!ctx) return "";

    if (EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_cbc(), nullptr, aes_key, iv) != 1) {
        Logger::getInstance().log(LogLevel::ERR, "Error when initializing cipherer AES.");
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

    Logger::getInstance().log(LogLevel::INFO, "Cryptography done. Coding to Base64...");

    std::unique_ptr<BIO, decltype(&BIO_free_all)> b64(BIO_new(BIO_f_base64()), BIO_free_all);
    BIO* bio_mem = BIO_new(BIO_s_mem());
    BIO_push(b64.get(), bio_mem);

    BIO_set_flags(b64.get(), BIO_FLAGS_BASE64_NO_NL);

    BIO_write(b64.get(), iv_plus_ciphertext.data(), iv_plus_ciphertext.size());
    BIO_flush(b64.get());

    BUF_MEM* buffer_ptr;
    BIO_get_mem_ptr(b64.get(), &buffer_ptr);

    return std::string(buffer_ptr->data, buffer_ptr->length);
}
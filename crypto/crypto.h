#ifndef CRYPTO_H
#define CRYPTO_H

#include <string>
#include <vector>

std::string encrypt_base64(const std::vector<char>& image_data, const std::string& key);

#endif
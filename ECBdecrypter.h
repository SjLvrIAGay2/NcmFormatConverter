#pragma once
#include <vector>

std::vector<unsigned char> aes_ecb_decrypt(
    const std::vector<unsigned char>&,
    const std::vector<unsigned char>&);
void initKeyBox(std::vector<unsigned char>&, const std::vector<unsigned char>&);
std::vector<unsigned char> base64_decode(const std::vector<unsigned char>&);
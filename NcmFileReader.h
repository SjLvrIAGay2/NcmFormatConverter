#pragma once
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iomanip>
#include <vector>
#include <array>
#include <immintrin.h>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;
using json = nlohmann::json;
namespace NcmFile {
    constexpr size_t HEAD_SIZE = 8;

    constexpr std::array<uint8_t, 16> CORE_KEY{
    0x68, 0x7a, 0x48, 0x52, 0x41, 0x6d, 0x73, 0x6f,
    0x35, 0x6b, 0x49, 0x6e, 0x62, 0x61, 0x78, 0x57
    };

    constexpr std::array<uint8_t, 16> META_KEY{
    0x23, 0x31, 0x34, 0x6c, 0x6a, 0x6b, 0x5f, 0x21,
    0x5c, 0x5d, 0x26, 0x30, 0x55, 0x3c, 0x27, 0x28
    };

    constexpr const char* EXPECTED_HEADER = "4354454e4644414d";
}


size_t getFileSize(std::ifstream&);
std::vector<unsigned char> getFileHead(std::ifstream&);
std::vector<unsigned char> getKeyData(std::ifstream&);
nlohmann::json getMetaData(std::ifstream& file);
std::vector<unsigned char> getImageData(std::ifstream&);
std::string hexDataFormat(const std::vector<unsigned char>&);
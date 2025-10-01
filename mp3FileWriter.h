#pragma once
#include <vector>
#include <fstream>


namespace fs = std::filesystem;

constexpr auto CHUNK_SIZE = 0x8000;

void write_to_mp3(std::ifstream& ncm, std::ofstream& mp3, const std::vector<uint8_t>& key_box);
#include "NcmFileReader.h"
#include "ECBdecrypter.h"


size_t getFileSize(std::ifstream& file) {
    size_t now = file.tellg();
    file.seekg(0, std::ios::end);
    size_t FileSize = file.tellg();
    file.seekg(now);
    return FileSize;
}

std::vector<unsigned char> getFileHead(std::ifstream& file) {
    std::vector<unsigned char> filehead(NcmFile::HEAD_SIZE);
    file.read(reinterpret_cast<char*>(filehead.data()), NcmFile::HEAD_SIZE);
    return filehead;
}

static void xorBytesSIMD(uint8_t* data, size_t size, uint8_t xor_value) {
    const size_t simd_size = size / 32;

    __m256i xor_pattern = _mm256_set1_epi8(xor_value);
    for (size_t i = 0; i < simd_size * 32; i += 32) {
        __m256i chunk = _mm256_loadu_si256(reinterpret_cast<__m256i*>(data + i));
        chunk = _mm256_xor_si256(chunk, xor_pattern);
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(data + i), chunk);
    }

    for (size_t i = simd_size * 32; i < size; ++i) {
        data[i] ^= xor_value;
    }
}

static std::vector<unsigned char> unpaid(const std::vector<unsigned char>& data, uint32_t move) {
    if (data.empty()) return {};
    unsigned char last = data.back();
    size_t cut = static_cast<size_t>(last);
    return std::vector<unsigned char>(data.begin() + move, data.end() - cut);
}

//获取KeyData
std::vector<unsigned char> getKeyData(std::ifstream& file) {
    size_t key_length = 0;
    file.read(reinterpret_cast<char*>(&key_length), 4);
    std::vector<uint8_t> keyData(key_length);
    file.read(reinterpret_cast<char*>(keyData.data()), key_length);
    xorBytesSIMD(keyData.data(), keyData.size(), 0x64);
    std::vector<uint8_t> CORE_KEY(NcmFile::CORE_KEY.begin(), NcmFile::CORE_KEY.end());
    auto KeyData = aes_ecb_decrypt(keyData, CORE_KEY);
    return unpaid(KeyData, 17);
}

//获取MetaData
nlohmann::json getMetaData(std::ifstream& file) {
    size_t meta_length = 0;
    file.read(reinterpret_cast<char*>(&meta_length), 4);
    std::vector<uint8_t> metaData(meta_length);
    file.read(reinterpret_cast<char*>(metaData.data()), meta_length);
    xorBytesSIMD(metaData.data(), metaData.size(), 0x63);
    std::vector<uint8_t> META_KEY(NcmFile::META_KEY.begin(), NcmFile::META_KEY.end());
    std::vector<uint8_t> metadata_b64(metaData.begin() + 22, metaData.end());
    auto metadata = base64_decode(metadata_b64);
    auto MetaData = aes_ecb_decrypt(metadata, META_KEY);
    auto _MetaData = unpaid(MetaData, 6);
    return json::parse(_MetaData.begin(), _MetaData.end());
}

//获取ImageData
std::vector<unsigned char> getImageData(std::ifstream& file) {
    size_t image_length = 0;
    file.read(reinterpret_cast<char*>(&image_length), 4);
    std::vector<uint8_t> imageData(image_length);
    file.read(reinterpret_cast<char*>(imageData.data()), image_length);
    return imageData;
}

std::string hexDataFormat(const std::vector<unsigned char>& Str) {
    std::stringstream result;
    static const char hex_chars[] = "0123456789abcdef";
    result << std::setfill('0');
    for (unsigned char c : Str) {
        result << hex_chars[(c >> 4) & 0x0F];
        result << hex_chars[c & 0x0F];
    }
    return result.str();
}
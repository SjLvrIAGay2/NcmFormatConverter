#include "ECBdecrypter.h"
#include <cstring>
#include <openssl/evp.h>
#include <openssl/bio.h>
#include <stdexcept>
#include <vector>

std::vector<unsigned char> aes_ecb_decrypt(
    const std::vector<unsigned char>& ciphertext,
    const std::vector<unsigned char>& key)
{
    std::vector<unsigned char> plaintext(ciphertext.size());
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};

    const EVP_CIPHER* cipher = nullptr;
    cipher = EVP_aes_128_ecb();
    if (EVP_DecryptInit_ex(ctx, cipher, nullptr, key.data(), nullptr) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    EVP_CIPHER_CTX_set_padding(ctx, 0);
    int out_len = 0, total_len = 0;
    if (EVP_DecryptUpdate(ctx, plaintext.data(), &out_len,
        ciphertext.data(), (int)ciphertext.size()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    total_len += out_len;
    if (EVP_DecryptFinal_ex(ctx, plaintext.data() + total_len, &out_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    total_len += out_len;
    plaintext.resize(total_len);
    EVP_CIPHER_CTX_free(ctx);
    return plaintext;
}

void initKeyBox(std::vector<unsigned char>& key_box, const std::vector<unsigned char>& key_data) {

    size_t key_length = key_data.size();
    for (int i = 0; i < 256; i++) key_box[i] = static_cast<unsigned char>(i);

    int last_byte = 0;
    size_t key_offset = 0;

    for (int i = 0; i < 256; i++) {
        unsigned char swap = key_box[i];
        int c = (swap + last_byte + key_data[key_offset]) & 0xff;

        key_offset++;
        if (key_offset >= key_length) {
            key_offset = 0;
        }

        key_box[i] = key_box[c];
        key_box[c] = swap;

        last_byte = c;
    }
}

std::vector<unsigned char> base64_decode(const std::vector<unsigned char>& input) {
    if (input.empty()) return {};
    BIO* bio, * b64;
    int decodeLen = (int)(input.size() * 3 / 4);
    std::vector<unsigned char> buffer(decodeLen);
    bio = BIO_new_mem_buf(input.data(), (int)input.size());
    b64 = BIO_new(BIO_f_base64());
    bio = BIO_push(b64, bio);
    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);
    int len = BIO_read(bio, buffer.data(), (int)buffer.size());
    BIO_free_all(bio);
    if (len > 0) buffer.resize(len);
    else buffer.clear();
    return buffer;
}
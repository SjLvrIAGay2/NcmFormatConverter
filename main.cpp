#include "main.h"
#include "ECBdecrypter.h"
#include "mp3FileWriter.h"
#include <cxxopts.hpp>

int main(int argc, char* argv[]) {
    cxxopts::Options options("NcmFormatConverter", "NCM格式转换工具");
    options.add_options()
        ("f,file", "输入NCM文件路径", cxxopts::value<std::string>())
        ("o,out", "输出路径（文件或目录）", cxxopts::value<std::string>()->default_value(""))
        ("overwrite", "是否覆盖已存在的输出文件", cxxopts::value<bool>()->default_value("false")->implicit_value("true"))
        ("h,help", "显示帮助");

    options.positional_help("<file>");

    try {
        auto result = options.parse(argc, argv);

        if (result.count("help")) {
            std::cout << options.help() << std::endl;
            return 0;
        }

        // 获取输入文件
        std::string input_file;
        if (result.count("file")) {
            input_file = result["file"].as<std::string>();
        }
        else if (argc > 1 && fs::path(argv[1]).extension() == ".ncm") {
            input_file = argv[1];
        }
        else {
            std::cerr << "未提供有效的 .ncm 文件" << std::endl;
            return -1;
        }

        fs::path input_path = input_file;
        if (!fs::exists(input_path)) {
            std::cerr << "输入文件不存在: " << input_path << std::endl;
            return -1;
        }

        // 获取输出路径
        fs::path final_output_path = result["out"].as<std::string>();
        if (final_output_path.empty()) {
            final_output_path = input_path;
        }
        if (!final_output_path.has_extension() || final_output_path.extension() != ".mp3") {
            final_output_path.replace_extension(".mp3");
        }

        // 覆盖检查
        if (fs::exists(final_output_path) && !result["overwrite"].as<bool>()) {
            std::cerr << "输出文件已存在: " << final_output_path
                << "\n请尝试添加 --overwrite 参数来覆盖现有文件" << std::endl;
            return 0;
        }

        // 打开文件
        std::ifstream ncmFile(input_path, std::ios::binary);
        if (!ncmFile.is_open()) return 1;

        // 校验文件头
        if (hexDataFormat(getFileHead(ncmFile)) != NcmFile::EXPECTED_HEADER) {
            std::cerr << "文件头标识不正确: " << std::endl;
            return -1;
        }

        // 解密流程
        ncmFile.seekg(2, std::ios::cur);
        auto keyData = getKeyData(ncmFile);
        std::vector<uint8_t> keyBox(256);
        initKeyBox(keyBox, keyData);

        auto metaData = getMetaData(ncmFile);
        ncmFile.seekg(9, std::ios::cur);
        auto imageData = getImageData(ncmFile);

        // 输出 MP3
        std::ofstream mp3File(final_output_path, std::ios::binary);
        write_to_mp3(ncmFile, mp3File, keyBox);

        std::cout << "Success: " << final_output_path << std::endl;
    }
    catch (const cxxopts::exceptions::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return -1;
    }
    return 0;
}

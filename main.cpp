#include "main.h"
#include "ECBdecrypter.h"
#include "mp3FileWriter.h"
#include <cxxopts.hpp>


int main(int argc, char* argv[]) {

    cxxopts::Options options("NcmFormatConverter", "NCM格式转换工具");

    options.add_options()
        ("f,file", "输入NCM文件路径", cxxopts::value<std::string>())
        ("o,out", "输出路径（文件或目录）", cxxopts::value<std::string>()->default_value(""))
        ("overwrite", "是否覆盖已经存在的输出文件", cxxopts::value <bool>()->default_value("false")->implicit_value("true"))
        ("h,help", "显示帮助")
        ;

    options.positional_help("<file>");

    try {
        auto result = options.parse(argc, argv);

        std::string input_file;
        std::string output_path;
        bool overwrite = result["overwrite"].as<bool>();

        if (result.count("help")) {
            std::cout << options.help() << std::endl;
            return 0;
        }

        if (result.count("file")) {
            input_file = result["file"].as<std::string>();
            std::cout << input_file << std::endl;
        }
        else if (argc > 1) {
            fs::path dragged_file = argv[1];
            if (dragged_file.extension() == ".ncm") {
                input_file = argv[1];
            }
            else {
                std::cerr << "Error: 不支持的文件格式: " << dragged_file.extension() << std::endl;
                std::cout << options.help() << std::endl;
                return -1;
            }
        }
        else {
            std::cout << "没有合适的文件" << std::endl;
            return -1;
        }

        output_path = result["out"].as<std::string>();

        fs::path input_path = input_file;
        fs::path final_output_path;

        if (!output_path.empty()) {
            final_output_path = output_path;
            if (!final_output_path.has_extension()) {
                final_output_path /= input_path.filename().replace_extension(".mp3");
            }
            else if (final_output_path.extension() != ".mp3") {
                final_output_path.replace_extension(".mp3");
            }
        }
        else {
            final_output_path = input_path;
            final_output_path.replace_extension(".mp3");
        }

        //是否重写判断
        if (fs::exists(final_output_path) && !overwrite) {
            std::cout << "输出文件已存在: " << final_output_path << "\n请尝试添加 --overwrite 参数来覆盖现有文件" << std::endl;
            return 0;
        }

        fs::path ncmpath = input_path;
        if (!fs::exists(ncmpath)) return 1;
        //文件读取流
        std::ifstream ncmFile(ncmpath, std::ios::binary);
        if (!ncmFile.is_open()) return 1;
        //获取文件大小
        auto ncmFileSize = getFileSize(ncmFile);
        //读取头标识
        auto filehead = getFileHead(ncmFile);

        if (!(hexDataFormat(filehead) == NcmFile::EXPECTED_HEADER)) {
            std::cerr << "文件头标识不正确: " << hexDataFormat(filehead) << std::endl;
            return -1;
        }
        //位移2位
        ncmFile.seekg(2, std::ios::cur);
        //获取KeyBox
        auto keyData = getKeyData(ncmFile);
        std::vector<uint8_t> keyBox(256);
        initKeyBox(keyBox, keyData);
        //获取MetaData
        auto metaData = getMetaData(ncmFile);
        //位移9位
        ncmFile.seekg(9, std::ios::cur);
        //获取ImageData
        auto imageData = getImageData(ncmFile);
        //获取mp3文件路径
        fs::path mp3_file_path = final_output_path;
        //文件写入流
        std::ofstream mp3File(mp3_file_path, std::ios::binary);
        write_to_mp3(ncmFile, mp3File, keyBox);
        mp3File.close();
        ncmFile.close();
        std::cout << "Success: " << mp3_file_path << std::endl;
    }
    catch (const cxxopts::exceptions::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return -1;
    }
    return 0;
}
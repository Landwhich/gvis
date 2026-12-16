#pragma once

#include <fstream>

namespace GVIS{
    // TODO: smart filetype return 
    //enum class FileType{
    //    obj
    //,   png
    //};
    namespace DIRS{
        constexpr std::string Resources{"resources/"}; 
        constexpr std::string Models{Resources + "models/"}; 
        constexpr std::string Textures{Resources + "textures/"}; 
    }

    [[nodiscard]] static constexpr std::string read_model(const std::string& filename){
        return DIRS::Models + filename; 
    }

    [[nodiscard]] static constexpr std::string read_texture(const std::string& filename){
        return DIRS::Textures + filename; 
    }
    

    [[maybe_unused]] static std::vector<char> readFile(const std::string& filename) {
        std::ifstream file(filename, std::ios::ate | std::ios::binary);

        if (!file.is_open()) {
            throw std::runtime_error("failed to open file!");
        }

        std::vector<char> buffer(file.tellg());

        file.seekg(0, std::ios::beg);
        file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));

        file.close();

        return buffer;
    }

    [[maybe_unused]] static std::vector<char> readShaderFile(const std::string& filename) {
        std::string shaderFilename{"shaders/" + filename + ".spv"};  
        std::ifstream file(shaderFilename, std::ios::ate | std::ios::binary);

        if (!file.is_open()) {
            throw std::runtime_error("failed to open file: " + shaderFilename);
        }

        std::vector<char> buffer(file.tellg());

        file.seekg(0, std::ios::beg);
        file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));

        file.close();

        return buffer;
    }

}

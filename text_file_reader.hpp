/*******************************************************************************
 * Copyright (c) 2025.
 * IWIN-FINS Lab, Shanghai Jiao Tong University, Shanghai, China.
 * All rights reserved.
 ******************************************************************************/

#pragma once

#include <fins/node.hpp>

#include <std_msgs/msg/string.hpp>
#include <fstream>
#include <sstream>
#include <filesystem>

class TextFileReader : public fins::Node {
public:
    void define() override {
        set_name("TextFileReader");
        set_description("Text File Reader Node");
        set_category("Utility");

        register_output<std::string>("text_string");
        register_output<std_msgs::msg::String>("text_msg");

        register_parameter<std::string>("file_path", &TextFileReader::on_file_path_changed, "");
    }

    void initialize() override {
        logger->info("Initializing TextFileReader...");

        if (!file_path_.empty()) {
            if (read_file(file_path_)) {
                file_loaded_ = true;
            }
        } else {
            logger->warn("No file path provided during initialization.");
        }
    }

    void run() override {
        if (file_loaded_) {
            logger->info("Publishing file content once on run.");
            send("text_string", cached_content_, fins::now());

            std_msgs::msg::String msg;
            msg.data = cached_content_;
            send("text_msg", msg, fins::now());
        }
    }

private:
    void on_file_path_changed(std::string new_path) {
        if (new_path == file_path_) return;
        logger->info("File path changed to: {}. Reloading...", new_path);
        if (read_file(new_path)) {
            file_path_ = new_path;
            file_loaded_ = true;
            send("text_string", cached_content_, fins::now());

            std_msgs::msg::String msg;
            msg.data = cached_content_;
            send("text_msg", msg, fins::now());
        }
    }

    bool read_file(const std::string& path) {
        try {
            if (!std::filesystem::exists(path)) {
                logger->error("File does not exist: {}", path);
                return false;
            }

            std::ifstream file(path);
            if (!file.is_open()) {
                logger->error("Failed to open file: {}", path);
                return false;
            }

            std::stringstream buffer;
            buffer << file.rdbuf();
            cached_content_ = buffer.str();
            file.close();

            logger->info("File loaded successfully: {} ({} bytes)", path, cached_content_.size());
            return true;

        } catch (const std::exception& e) {
            logger->error("Error reading file: {}", e.what());
            return false;
        }
    }

    std::string file_path_;
    bool file_loaded_ = false;
    std::string cached_content_;
};

EXPORT_NODE(TextFileReader)
